/*******************************************************************************
* File Name   : secure_cpu_main.c
* Device(s)   : R-Car U5L4 RSIP-M30A Secure CPU (Cortex-M33)
* Description : HSM side of the Host <-> RSIP mailbox protocol v2.
*               - code   : RSIP_ROM = code flash bank opposite to CPU0
*                          (CPU0 0x0-0x17FFFF -> RSIP 0x00180000-0x001FFFFF, script/fsp_rsip_board.ld
*                          .intvect_RSIP/.RSIP_text). Must match RSIP_OPBT1/2/5.
*                          GHS : User Area0 0x00010000-0x0001FFFF
*               - RAM    : S-TCM 0x3FE00000- (host cannot access)
*                          .bss/.data of rcarmcuu5x_rsipcore objects -> RSIP_STCM_RAM
*               - dflash : Data Area 2 0x400C0000-0x400CFFFF (RSIPRAD, RSIP only)
*               RX mode  : RSIP_CFG_SECURE_RX_MODE = IRQ  -> RSIP_INTH2S0_Handler (IRQ34)
*                                                  = POLL -> main loop polling
*               Entry    : rsip_secure_entry.c __wrap_main_RSIP_app() -> secure_cpu_main()
*                          (GHS: secure_cpu_start.arm __secure_start -> secure_cpu_main)
* History     : 13.11.2026 2.00  command dispatcher, CRC, abort, events, stats
*               30.11.2026 2.10  e2 studio / FSP 1.3.0+RSIP port
*                 - lives in rcarmcuu5x_rsipcore/ so fsp_rsip.ld puts it into
*                   RSIP_ROM / RSIP_STCM_RAM (file name pattern *rcarmcuu5x_rsipcore*)
*                 - .data copy/.bss clear : startup_rsip.c SystemInit_RSIP()
*                   (GHS secure_cpu_start.arm loops)
*                 - VTOR = __RSIP_Vectors set here (GHS: secure_cpu_start.arm)
*                 - IRQ34 vector : vector_data_rsip.c g_rsip_vector_table[34]
*                   (GHS: secure_cpu_vectors.arm)
*                 - #pragma ghs interrupt removed (plain Cortex-M handler)
*               Command handling is unchanged.
*******************************************************************************/
#include <stdint.h>
#include "rsip_hsm/rsip_hsm_cmd.h"      /* shared with CPU0 : src/rsip_hsm/ */

#define RSIP_SECURE_CMDREG       ((rsip_cmdreg_t *)RSIP_CMDREG_SECURE_BASE)
#define RSIP_SECURE_IRQ_INTH2S0  (34u)
#define RSIP_SECURE_NVIC_ISER    ((volatile uint32_t *)0xE000E100u)
#define RSIP_SECURE_NVIC_ICER    ((volatile uint32_t *)0xE000E180u)
#define RSIP_SECURE_NVIC_ICPR    ((volatile uint32_t *)0xE000E280u)
#define RSIP_SECURE_NVIC_REG_INDEX(irq) ((irq) >> 5)
#define RSIP_SECURE_NVIC_BIT(irq)       (1u << ((irq) & 31u))

#define RSIP_DSB()  __asm(" dsb")
#define RSIP_ISB()  __asm(" isb")

#define RSIP_SECURE_SCB_VTOR     (*(volatile uint32_t *)0xE000ED08u)
#define RSIP_SECURE_NVIC_IPR     ((volatile uint8_t  *)0xE000E400u)
#define RSIP_SECURE_NVIC_PRIO_BITS (4u)  /* check bsp: __NVIC_PRIO_BITS of the RSIP-M30A core */

/* RSIP vector table start (fsp_rsip.ld .intvect_RSIP, startup_rsip.c __RSIP_Vectors) */
extern const uint32_t __RSIP_Vectors[];

/* statistics live in S-TCM (host can read them only with CMD_GET_STATS)
   e2 studio : Expressions on CPU1 -> s_stats / g_rsip_secure_last_* */
static rsip_secure_stats_t s_stats;

/* entry points (called from main_rsip.c / vector table) */
void secure_cpu_main(void);
void RSIP_INTH2S0_Handler(void);

/* debug helpers (S-TCM) : last request seen by the RSIP core */
volatile uint32_t g_rsip_secure_last_msg;
volatile uint32_t g_rsip_secure_last_cmd;
volatile uint32_t g_rsip_secure_last_sts;
volatile uint32_t g_rsip_secure_irq_count;

/* Defined in rsip_hsm_secure/rsip_secure_entry.c (entered through the linker
   option -Wl,--wrap=main_RSIP_app, main_rsip.c stays the FSP template).     */
extern int (* volatile const g_rsip_real_app_entry)(void);
extern volatile uint32_t g_rsip_boot_stage;

/* ---------------------------------------------------------------------------
 * Locate the shared memory.
 *   TOKEN   : fixed address, token in MSGH2S0 must match req_hdr (seq/cmd)
 *   POINTER : host pointer -> must be inside host CPU RAM window
 * ------------------------------------------------------------------------- */
static volatile rsip_hsm_shm_t *secure_get_shm(uint32_t msg)
{
#if (RSIP_CFG_MSG_MODE == RSIP_MSG_TOKEN)
    volatile rsip_hsm_shm_t *shm = (volatile rsip_hsm_shm_t *)RSIP_SHM_SECURE_ADDR;
    if (((msg & 0xFFu) != 0xA5u) ||
        (RSIP_TOKEN_SEQ(msg) != (shm->req_hdr.seq & 0xFFFFu)) ||
        (((msg >> 8) & 0xFFu) != (shm->req_hdr.cmd & 0xFFu)))
    {
        return 0;
    }
    return shm;
#else
    /* never trust a host pointer blindly : range + alignment check */
    if ((msg < RSIP_SHM_HOST_RAM_START) ||
        ((msg + sizeof(rsip_hsm_shm_t)) > RSIP_SHM_HOST_RAM_END) ||
        ((msg & 0x3u) != 0u))
    {
        return 0;
    }
    return (volatile rsip_hsm_shm_t *)msg;
#endif
}

/* ---------------------------------------------------------------------------
 * Secure -> Host asynchronous event (one slot, flow controlled by EVT_ACK)
 * ------------------------------------------------------------------------- */
static rsip_hsm_status_t secure_send_event(volatile rsip_hsm_shm_t *shm, uint32_t evt_id, uint32_t value)
{
    rsip_cmdreg_t * const cmdreg = RSIP_SECURE_CMDREG;
    uint32_t guard = RSIP_CFG_EVT_ACK_TIMEOUT_LOOPS;

    shm->evt_hdr.magic   = RSIP_HSM_MAGIC;
    shm->evt_hdr.version = RSIP_HSM_PROTO_VERSION;
    shm->evt_hdr.cmd     = evt_id;
    shm->evt_hdr.seq++;
    shm->evt_hdr.status  = RSIP_HSM_STS_OK;
    shm->evt_hdr.len     = 4u;
    shm->evt_data[0]     = value;
    RSIP_DSB();
    cmdreg->ints2hfs0 = RSIP_S2H_EVT;                 /* -> Host INTS2H0 (IRQ95) [BP-S6] */

    while ((cmdreg->inth2sf0 & RSIP_H2S_EVT_ACK) == 0u)
    {
        if (guard == 0u)
        {
            s_stats.evt_ack_timeout++;
            return RSIP_HSM_STS_TIMEOUT;
        }
        guard--;
    }
    cmdreg->inth2sfc0 = RSIP_H2S_EVT_ACK;
    s_stats.evt_sent++;
    return RSIP_HSM_STS_OK;
}

/* ---------------------------------------------------------------------------
 * Command handlers
 * ------------------------------------------------------------------------- */
static rsip_hsm_status_t cmd_led_policy(volatile rsip_hsm_shm_t *shm)
{
    const uint32_t min_duty    = shm->req_hdr.param[0];
    const uint32_t max_duty    = shm->req_hdr.param[1];
    const uint32_t step        = shm->req_hdr.param[2];
    const uint32_t frame_delay = shm->req_hdr.param[3];

    /* HSM policy decision point (replace with authentication / freshness /
       diagnostic-state checks in a real product) */
    if ((min_duty < 1u) || (max_duty > 128u) || (min_duty >= max_duty) ||
        (step == 0u) || (step > 16u) || (frame_delay < 100u) || (frame_delay > 2000u))
    {
        return RSIP_HSM_STS_DENIED;
    }
    shm->rsp_hdr.param[0] = min_duty;
    shm->rsp_hdr.param[1] = max_duty;
    shm->rsp_hdr.param[2] = step;
    shm->rsp_hdr.param[3] = frame_delay;
    return RSIP_HSM_STS_OK;
}

static rsip_hsm_status_t secure_dispatch(volatile rsip_hsm_shm_t *shm)
{
    rsip_cmdreg_t * const cmdreg = RSIP_SECURE_CMDREG;
    const uint32_t cmd = shm->req_hdr.cmd;
    const uint32_t len = shm->req_hdr.len;
    volatile const uint8_t *in  = (volatile const uint8_t *)shm->req_data;
    volatile uint8_t       *out = (volatile uint8_t *)shm->rsp_data;
    uint32_t i;

    /* ---- common header check ---- */
    if ((shm->req_hdr.magic != RSIP_HSM_MAGIC) || (shm->req_hdr.version != RSIP_HSM_PROTO_VERSION))
    {
        return RSIP_HSM_STS_PROTO_ERROR;
    }
    if (len > RSIP_SHM_DATA_BYTES)
    {
        return RSIP_HSM_STS_BAD_PARAM;
    }
    if (((shm->req_hdr.flags & RSIP_FLAG_CRC_VALID) != 0u) &&
        (rsip_crc32(shm->req_data, len) != shm->req_hdr.crc))
    {
        s_stats.crc_err_count++;
        return RSIP_HSM_STS_CRC_ERROR;
    }

    switch (cmd)
    {
    case RSIP_HSM_CMD_PING:
        shm->rsp_hdr.param[0] = RSIP_SECURE_FW_VERSION;
        shm->rsp_hdr.param[1] = s_stats.req_count;
        shm->rsp_hdr.param[2] = ~shm->req_hdr.param[0];
        return RSIP_HSM_STS_OK;

    case RSIP_HSM_CMD_ECHO:
        for (i = 0u; i < len; i++)
        {
            out[i] = in[i];
        }
        shm->rsp_hdr.len = len;
        return RSIP_HSM_STS_OK;

    case RSIP_HSM_CMD_CRC32:
        shm->rsp_hdr.param[0] = rsip_crc32(shm->req_data, len);
        return RSIP_HSM_STS_OK;

    case RSIP_HSM_CMD_TRANSFORM:
        for (i = 0u; i < len; i++)
        {
            out[i] = (uint8_t)~in[len - 1u - i];
        }
        shm->rsp_hdr.len = len;
        return RSIP_HSM_STS_OK;

    case RSIP_HSM_CMD_DELAY:
        for (i = 0u; i < shm->req_hdr.param[0]; i++)
        {
            if ((cmdreg->inth2sf0 & RSIP_H2S_ABORT) != 0u)
            {
                cmdreg->inth2sfc0 = RSIP_H2S_ABORT;
                s_stats.abort_count++;
                shm->rsp_hdr.param[0] = i;           /* loops done before abort */
                return RSIP_HSM_STS_ABORTED;
            }
        }
        shm->rsp_hdr.param[0] = i;
        return RSIP_HSM_STS_OK;

    case RSIP_HSM_CMD_EVENT_REQ:
    {
        const uint32_t n = shm->req_hdr.param[0];
        if ((n == 0u) || (n > 16u))
        {
            return RSIP_HSM_STS_BAD_PARAM;
        }
        for (i = 0u; i < n; i++)
        {
            if (secure_send_event(shm, RSIP_HSM_EVT_USER, shm->req_hdr.param[1] + i) != RSIP_HSM_STS_OK)
            {
                shm->rsp_hdr.param[0] = i;
                return RSIP_HSM_STS_TIMEOUT;
            }
        }
        shm->rsp_hdr.param[0] = n;
        return RSIP_HSM_STS_OK;
    }

    case RSIP_HSM_CMD_GET_STATS:
    {
        volatile uint32_t *o = shm->rsp_data;
        const uint32_t *s = (const uint32_t *)&s_stats;
        for (i = 0u; i < (sizeof(s_stats) / 4u); i++)
        {
            o[i] = s[i];
        }
        shm->rsp_hdr.len = sizeof(s_stats);
        return RSIP_HSM_STS_OK;
    }

    case RSIP_HSM_CMD_LED_DIMMING_APPROVE:
        return cmd_led_policy(shm);

    case RSIP_HSM_CMD_DFLASH2_READ:
#if (RSIP_CFG_SECURE_ENABLE_DFLASH2_READ != 0u)
    {
        const uint32_t off = shm->req_hdr.param[0];
        const uint32_t rl  = shm->req_hdr.param[1];
        volatile const uint8_t *df = (volatile const uint8_t *)(RSIP_DFLASH2_BASE + off);
        if ((rl == 0u) || (rl > RSIP_SHM_DATA_BYTES) || ((off + rl) > RSIP_DFLASH2_SIZE))
        {
            return RSIP_HSM_STS_BAD_PARAM;
        }
        for (i = 0u; i < rl; i++)
        {
            out[i] = df[i];          /* Data Area 2 : readable only by RSIP (RSIPRAD) */
        }
        shm->rsp_hdr.len = rl;
        return RSIP_HSM_STS_OK;
    }
#else
        return RSIP_HSM_STS_NOT_SUPPORTED;
#endif

    default:
        return RSIP_HSM_STS_BAD_CMD;
    }
}

/* ---------------------------------------------------------------------------
 * One request : REQ flag -> dispatch -> response slot -> RSP doorbell
 * ------------------------------------------------------------------------- */
static void secure_process_host_request(void)
{
    rsip_cmdreg_t * const cmdreg = RSIP_SECURE_CMDREG;
    volatile rsip_hsm_shm_t *shm;
    rsip_hsm_status_t sts;
    uint32_t msg;
    uint32_t seq = 0u;
    uint32_t cmd = 0u;

    if ((cmdreg->inth2sf0 & RSIP_H2S_REQ) == 0u)
    {
        return;
    }
    msg = cmdreg->msg_h2s0;                              /*                     [BP-S3] */
    g_rsip_secure_last_msg = msg;
    cmdreg->inth2sfc0 = RSIP_H2S_REQ | RSIP_H2S_ABORT;   /* ack REQ, drop stale ABORT */
    (void)cmdreg->inth2sf0;                              /* read-back: clear completed */
    RSIP_DSB();
    s_stats.req_count++;

    shm = secure_get_shm(msg);
    if (shm == 0)
    {
        /* cannot locate a trusted buffer -> answer with status only */
        s_stats.err_count++;
        cmdreg->msg_s2h0 = RSIP_TOKEN_S2H(RSIP_TOKEN_SEQ(msg), RSIP_HSM_STS_PROTO_ERROR);
        RSIP_DSB();
        cmdreg->ints2hfs0 = RSIP_S2H_RSP;
        return;
    }
    seq = shm->req_hdr.seq;
    cmd = shm->req_hdr.cmd;
    s_stats.last_cmd = cmd;
    shm->secure_heartbeat++;

    /* prepare response header (status filled after dispatch) */
    shm->rsp_hdr.len      = 0u;
    shm->rsp_hdr.flags    = 0u;
    shm->rsp_hdr.param[0] = 0u;
    shm->rsp_hdr.param[1] = 0u;
    shm->rsp_hdr.param[2] = 0u;
    shm->rsp_hdr.param[3] = 0u;

    sts = secure_dispatch(shm);                          /*                     [BP-S4] */
    g_rsip_secure_last_cmd = cmd;
    g_rsip_secure_last_sts = (uint32_t)sts;

    if (sts == RSIP_HSM_STS_OK) { s_stats.ok_count++; } else { s_stats.err_count++; }

#if (RSIP_CFG_USE_CRC != 0u)
    shm->rsp_hdr.crc   = rsip_crc32(shm->rsp_data, shm->rsp_hdr.len);
    shm->rsp_hdr.flags = RSIP_FLAG_CRC_VALID;
#endif
    shm->rsp_hdr.cmd     = cmd;
    shm->rsp_hdr.seq     = seq;
    shm->rsp_hdr.status  = (uint32_t)sts;
    shm->rsp_hdr.version = RSIP_HSM_PROTO_VERSION;
    shm->rsp_hdr.magic   = RSIP_HSM_MAGIC;            /* written last = slot valid */

    cmdreg->msg_s2h0 = RSIP_TOKEN_S2H(seq, sts);
    RSIP_DSB();                                       /* shm visible before doorbell */
    cmdreg->ints2hfs0 = RSIP_S2H_RSP;                 /* -> Host INTS2H0 (IRQ95) [BP-S5] */
}

#if (RSIP_CFG_SECURE_RX_MODE == RSIP_MODE_IRQ)
static void secure_enable_inth2s0_irq(void)
{
    const uint32_t irq   = RSIP_SECURE_IRQ_INTH2S0;
    const uint32_t index = RSIP_SECURE_NVIC_REG_INDEX(irq);
    const uint32_t bit   = RSIP_SECURE_NVIC_BIT(irq);

    RSIP_SECURE_NVIC_ICER[index] = bit;
    RSIP_SECURE_NVIC_ICPR[index] = bit;
    RSIP_SECURE_NVIC_IPR[irq] = (uint8_t)(RSIP_CFG_SECURE_IRQ_PRIORITY << (8u - RSIP_SECURE_NVIC_PRIO_BITS));
    RSIP_SECURE_NVIC_ISER[index] = bit;
    __asm(" cpsie i");
    RSIP_DSB();
    RSIP_ISB();
}
#endif

/* IRQ34 INTH2S0 (vector_data_rsip.c g_rsip_vector_table[34]). Always linked;
   in POLL mode the IRQ is never enabled, so this handler is not entered. */
void RSIP_INTH2S0_Handler(void)                          /*                     [BP-S2] */
{
    const uint32_t irq   = RSIP_SECURE_IRQ_INTH2S0;
    const uint32_t index = RSIP_SECURE_NVIC_REG_INDEX(irq);
    const uint32_t bit   = RSIP_SECURE_NVIC_BIT(irq);

    g_rsip_secure_irq_count++;
    if (3u == g_rsip_boot_stage)
    {
        g_rsip_boot_stage = 4u;                          /* 4 = first INTH2S (Host request) served */
        (void)g_rsip_real_app_entry;                     /* link guard, see rsip_secure_entry.c   */
    }
    secure_process_host_request();
    RSIP_SECURE_NVIC_ICPR[index] = bit;
    RSIP_DSB();
    RSIP_ISB();
}

void secure_cpu_main(void)                               /*                     [BP-S1] */
{
    rsip_cmdreg_t * const cmdreg = RSIP_SECURE_CMDREG;

    g_rsip_boot_stage = 3u;                              /* 3 = secure_cpu_main entered */

    /* VTOR = RSIP vector table (GHS: secure_cpu_start.arm "VTOR = __secure_vector_base") */
    RSIP_SECURE_SCB_VTOR = (uint32_t)&__RSIP_Vectors[0];
    RSIP_DSB();
    RSIP_ISB();

    /* REQ raises IRQ34 ; ABORT / EVT_ACK are polled inside long commands */
#if (RSIP_CFG_SECURE_RX_MODE == RSIP_MODE_IRQ)
    cmdreg->inth2sie0 = RSIP_H2S_REQ;
#else
    cmdreg->inth2sie0 = 0u;
#endif
    cmdreg->ints2hie0 = RSIP_S2H_ALL;                 /* RSP + EVT -> Host IRQ95 */
    cmdreg->inth2sfc0 = RSIP_H2S_ALL;
    cmdreg->ints2hfc0 = RSIP_S2H_ALL;
    RSIP_DSB();

    cmdreg->msg_s2h0 = RSIP_SECURE_READY_TOKEN;       /* Host waits for this (T0) [BP-S1] */
    RSIP_DSB();

#if (RSIP_CFG_SECURE_RX_MODE == RSIP_MODE_IRQ)
    secure_enable_inth2s0_irq();
    for (;;)
    {
        __asm(" wfi");
    }
#else
    for (;;)
    {
        secure_process_host_request();
    }
#endif
}
