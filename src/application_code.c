/*******************************************************************************
* File Name   : application_code.c
* Device(s)   : R-Car U5L4 Host CPU (CPU0) on Y-RCAR-U5L-144PIN-PB
* Description : application_main() : UART init -> RSIP test T0..T10 -> LED result
*               -> HSM approved LED dimming.  Called from hal_entry().
*
*   GHS original : PE0/PE0/application_code.c (Created 06.11.2024, a5105882)
*   e2 studio port (30.11.2026)
*     - main0.c main_pe0()  -> FSP main() -> hal_entry() -> application_main()
*     - boot.arm clkGearUp() / _hdwinit_PE0 -> FSP SystemInit() (Clocks tab)
*     - PORT_Enable / PORT_WriteBit (standardports) -> R_IOPORT_PinCfg / PinWrite
*     - AP0_0 LED (144PIN-PB, J37)  -> RSIP_CFG_LED_PIN = AP0_0 LED10 (same pin as GHS)
*     - UART_init_debug(..RLIN3_1)   -> rsip_log_init()
*     - OSTM0 free run / EXTCLK1O    -> RSIP_CFG_LEGACY_OSTM0 / _EXTCLK1O options
*     - ISR_INTOSTM0TINT (never enabled in GHS) -> removed
*   Test flow, timing loops and LED patterns are unchanged.
*******************************************************************************/
#include "hal_data.h"
#include "rsip_hsm/rsip_hsm_cmd.h"
#include "rsip_hsm/rsip_log_uart.h"

void application_main(void);
void led_port_toggle(void);

#define TOGGLE_WAIT 2450000

#define RSIP_KCPROT_UNLOCK   (0xA5A5A501u)     /* GHS U5L_common_types.h UNLOCK_KCPROT */
#define RSIP_KCPROT_LOCK     (0xA5A5A500u)

static volatile rsip_hsm_status_t g_rsip_hsm_last_status;

static void led_dimming_port_init(void)
{
    /* GHS: PORT_Enable(AP_0, BIT_0, PORT_DIR_OUTPUT, PORT_MODE_IO, PORT_FUNCTION_NORMAL) */
    (void) R_IOPORT_PinCfg(&IOPORT_CFG_CTRL, RSIP_CFG_LED_PIN,
                           (uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT | (uint32_t) IOPORT_CFG_PORT_OUTPUT_LOW);
}

static void led_dimming_write(uint32_t on)
{
    /* GHS: PORT_WriteBit(AP_0, BIT_0, on ? 1u : 0u) */
    const uint32_t level = (on != 0u) ? RSIP_CFG_LED_ON_LEVEL : (1u - RSIP_CFG_LED_ON_LEVEL);
    (void) R_IOPORT_PinWrite(&IOPORT_CFG_CTRL, RSIP_CFG_LED_PIN,
                             (level != 0u) ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

static void led_dimming_wait(uint32_t count)
{
    volatile uint32_t i;

    for (i = 0u; i < count; i++)
    {
        __asm("nop");
    }
}

#if (RSIP_CFG_RUN_LED_DIMMING_DEMO != 0u)
static void led_dimming_run(uint32_t min_duty,
                            uint32_t max_duty,
                            uint32_t step,
                            uint32_t frame_delay)
{
    uint32_t duty = min_duty;
    uint32_t up = 1u;

    for (;;)                                                  /* [BP-A3] */
    {
        uint32_t f;

        /* one duty step = RSIP_CFG_LED_FRAMES_PER_STEP PWM frames
           (without it a full fade takes only ~0.1 s and looks like fast blinking) */
        for (f = 0u; f < RSIP_CFG_LED_FRAMES_PER_STEP; f++)
        {
            led_dimming_write(1u);
            led_dimming_wait(duty * frame_delay);
            led_dimming_write(0u);
            led_dimming_wait((max_duty - duty + 1u) * frame_delay);
        }

        if (up != 0u)
        {
            if ((duty + step) >= max_duty)
            {
                duty = max_duty;
                up = 0u;
            }
            else
            {
                duty += step;
            }
        }
        else
        {
            if (duty <= (min_duty + step))
            {
                duty = min_duty;
                up = 1u;
            }
            else
            {
                duty -= step;
            }
        }
    }
}

#endif /* RSIP_CFG_RUN_LED_DIMMING_DEMO */

/* GHS: AP0_0..AP0_7 alternating pattern (not called by default).
   144PIN-PB : AP0_0..AP0_7 = LED10..LED17 (J37 all 8 jumpers closed) */
void led_port_toggle(void)
{
    volatile int i;
    uint32_t     b;

    for (b = 0u; b < 8u; b++)
    {
        (void) R_IOPORT_PinCfg(&IOPORT_CFG_CTRL, (bsp_io_port_pin_t) ((uint32_t) RSIP_CFG_LED_PORT | b),
                               (uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT);
    }

    while (1)
    {
        (void) R_IOPORT_PortWrite(&IOPORT_CFG_CTRL, RSIP_CFG_LED_PORT, 0x55u, 0xFFu);
        for (i = 0; i < TOGGLE_WAIT; i++)
        {
            __asm("nop");
        }
        (void) R_IOPORT_PortWrite(&IOPORT_CFG_CTRL, RSIP_CFG_LED_PORT, 0xAAu, 0xFFu);
        for (i = 0; i < TOGGLE_WAIT; i++)
        {
            __asm("nop");
        }
    }
}

/* ---------------------------------------------------------------------------
 * Result indication on RSIP_CFG_LED_PIN (no UART needed)
 *   all PASS : slow blink 3 times   /   any FAIL : fast blink 10 times
 * ------------------------------------------------------------------------- */
static void rsip_result_led(uint32_t fail)
{
    uint32_t n;
    const uint32_t cnt  = (fail == 0u) ? 3u : 10u;
    const uint32_t wait = (fail == 0u) ? 1500000u : 200000u;

    for (n = 0u; n < cnt; n++)
    {
        led_dimming_write(1u);
        led_dimming_wait(wait);
        led_dimming_write(0u);
        led_dimming_wait(wait);
    }
}

#if (RSIP_CFG_LEGACY_OSTM0 != 0u)
/* GHS application_main() #if 1 block : OSTM0 free run, compare 0x80, no IRQ */
static void legacy_ostm0_start(void)
{
    volatile uint32_t *MSRKCPROT = (volatile uint32_t *) 0x5C081710u;
    volatile uint32_t *MSR_OSTM  = (volatile uint32_t *) 0x5C081180u;
    volatile uint8_t  *OSTM0CTL  = (volatile uint8_t *)  0x5C3A0020u;
    volatile uint32_t *OSTM0CMP  = (volatile uint32_t *) 0x5C3A0000u;
    volatile uint8_t  *OSTM0TS   = (volatile uint8_t *)  0x5C3A0014u;

    *MSRKCPROT = RSIP_KCPROT_UNLOCK;
    *MSR_OSTM  = 0u;
    *MSRKCPROT = RSIP_KCPROT_LOCK;

    *OSTM0CTL = 0x81u;
    *OSTM0CMP = 0x00000080u;
    *OSTM0TS  = 1u;
}
#endif

#if (RSIP_CFG_LEGACY_EXTCLK1O != 0u)
/* GHS CFG_EXTCLK1O_PORT() + Init_EXTCLK1O(SOURCE_CLOCK_PLL0) : 7.5 MHz on P10_3 */
static void legacy_extclk1o_start(void)
{
    volatile uint32_t *CKS_EXTCLK1C = (volatile uint32_t *) 0x5C080600u;
    volatile uint32_t *CKS_EXTCLK1S = (volatile uint32_t *) 0x5C080608u;
    volatile uint32_t *CKD_EXTCLK1C = (volatile uint32_t *) 0x5C080610u;
    volatile uint32_t *CKD_EXTCLK1S = (volatile uint32_t *) 0x5C080618u;
    volatile uint32_t *CLKKCPROT1   = (volatile uint32_t *) 0x5C080700u;

    /* P10_3 : ALT-OUT5 (PFC bits = 4), drive strength high */
    (void) R_IOPORT_PinCfg(&IOPORT_CFG_CTRL, BSP_IO_PORT_P10_PIN_3,
                           (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT |
                           (uint32_t) IOPORT_CFG_DRIVE_HIGH | 4u);

    *CLKKCPROT1 = RSIP_KCPROT_UNLOCK;
    *CKS_EXTCLK1C = 0u;                                 /* SOURCE_CLOCK_PLL0 */
    while (*CKS_EXTCLK1S != 0u)
    {
    }
    *CKD_EXTCLK1C = 4u;
    while (*CKD_EXTCLK1S != 0x03u)
    {
    }
    *CLKKCPROT1 = RSIP_KCPROT_LOCK;
}
#endif

volatile uint32_t g_rsip_fail_count;

void application_main(void)                                   /* [BP-A1] */
{
#if (RSIP_CFG_LEGACY_OSTM0 != 0u)
    legacy_ostm0_start();
#endif
#if (RSIP_CFG_LEGACY_EXTCLK1O != 0u)
    legacy_extclk1o_start();                            /* --> 7.5 MHz on P10_3 */
#endif

    led_dimming_port_init();

#if (RSIP_CFG_LOG_UART != 0u)
    /* 144PIN-PB : RLIN3_1 TX=P00_5 / RX=P00_4 -> J16 -> J-Link VCOM, 115200 bps */
    (void) rsip_log_init(RSIP_CFG_LOG_BAUD);
#endif

    /* ---------------------------------------------------------------
     * 1) Host <-> RSIP(HSM) communication test : T0..T10
     *    options : src/rsip_hsm/rsip_hsm_cfg.h
     *    results : g_rsip_test_report[] (Expressions) / UART log
     * --------------------------------------------------------------- */
    g_rsip_fail_count = rsip_test_run_all();
    rsip_result_led(g_rsip_fail_count);                       /* [BP-A2] */

#if (RSIP_CFG_RUN_LED_DIMMING_DEMO != 0u)
    /* ---------------------------------------------------------------
     * 2) Application use case : HSM approves LED dimming parameters
     * --------------------------------------------------------------- */
    {
        uint32_t ap[4];

        g_rsip_hsm_last_status = rsip_host_request_led_dimming(1u, 64u, 1u, 550u, ap);
        if (g_rsip_hsm_last_status == RSIP_HSM_STS_OK)
        {
            led_dimming_run(ap[0], ap[1], ap[2], ap[3]);   /* never returns */
        }
    }
#endif

    /* denied / error / demo disabled : keep servicing RSIP events */
    for (;;)
    {
#if (RSIP_CFG_HOST_NOTIFY_MODE == RSIP_MODE_POLL)
        rsip_host_service();
#endif
        __asm("nop");
    }
}
