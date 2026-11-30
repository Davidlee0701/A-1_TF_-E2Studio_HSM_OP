/*******************************************************************************
* File Name   : cpu0_fault_capture.c
* Device(s)   : R-Car U5L4 Host CPU (CPU0, Cortex-M33)
* Description : Debug aid. Gives CPU0 its own HardFault / MemManage / BusFault /
*               UsageFault / SecureFault handlers (FSP startup.c only provides
*               weak aliases to Default_Handler), stores the fault registers
*               and the stacked frame in g_cpu0_fault and stops with BKPT.
*
*   In e2 studio (CPU0 selected) : Expressions -> g_cpu0_fault
*     .ipsr       exception number (3 HardFault, 4 MemManage, 5 BusFault,
*                 6 UsageFault, 7 SecureFault)
*     .cfsr/.hfsr/.mmfar/.bfar/.sfsr/.sfar   fault status / address
*     .pc/.lr/.xpsr   stacked frame = where the fault happened
*   If CPU0 still ends in Default_Handler, it is NOT a fault but an
*   interrupt without handler : check "info registers xpsr" (IPSR = 16 + IRQn).
*
*   Debug-start recovery (RSIP_CFG_CPU0_DEBUG_START_FIX) :
*     After the e2 studio download the debugger leaves CPU0 PC at the ELF entry
*     of the RSIP image (Reset_Handler_RSIP, 0x0018_06E0). CPU0 cannot fetch
*     from the RSIP code area (RSIPRACS0..RACE0) -> HardFault, CFSR.IBUSERR,
*     stacked PC inside 0x0018_0000..0x001F_FFFF (measured 30.11.2026).
*     In that case (first time only) the stacked frame is rewritten to
*     PC = CPU0 Reset_Handler (vector[1]), xPSR = T bit, and the handler returns,
*     so CPU0 starts normally. A real reset never gets here.
*
*   Remove this file (or set RSIP_CFG_CPU0_FAULT_CAPTURE 0) when not needed.
* History     : 30.11.2026 1.00  first version
*******************************************************************************/
#include <stdint.h>
#include "rsip_hsm_cfg.h"

#ifndef RSIP_CFG_CPU0_FAULT_CAPTURE
#define RSIP_CFG_CPU0_FAULT_CAPTURE   (1u)
#endif

#ifndef RSIP_CFG_CPU0_DEBUG_START_FIX
#define RSIP_CFG_CPU0_DEBUG_START_FIX (1u)
#endif
#define RSIP_CODE_AREA_START          (0x00180000u)   /* RSIP_OPBT2 RSIPRACS0 */
#define RSIP_CODE_AREA_END            (0x00200000u)   /* RSIP_OPBT5 RSIPRACE0 */

#if (RSIP_CFG_CPU0_FAULT_CAPTURE != 0u)

typedef struct
{
    uint32_t ipsr;
    uint32_t cfsr;
    uint32_t hfsr;
    uint32_t mmfar;
    uint32_t bfar;
    uint32_t sfsr;
    uint32_t sfar;
    uint32_t exc_return;
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t pc;
    uint32_t xpsr;
    uint32_t count;
    uint32_t debug_start_fixed;   /* 1 : CPU0 was redirected from RSIP entry to Reset_Handler */
} cpu0_fault_t;

volatile cpu0_fault_t g_cpu0_fault;

void cpu0_fault_capture(uint32_t * frame, uint32_t exc_return);
void HardFault_Handler(void)   __attribute__((naked));
void MemManage_Handler(void)   __attribute__((naked));
void BusFault_Handler(void)    __attribute__((naked));
void UsageFault_Handler(void)  __attribute__((naked));
void SecureFault_Handler(void) __attribute__((naked));

#define REG32(a)    (*(volatile uint32_t *) (a))

void cpu0_fault_capture (uint32_t * frame, uint32_t exc_return)
{
    uint32_t ipsr;

    __asm volatile ("mrs %0, ipsr" : "=r" (ipsr));

    g_cpu0_fault.ipsr       = ipsr;
    g_cpu0_fault.cfsr       = REG32(0xE000ED28u);
    g_cpu0_fault.hfsr       = REG32(0xE000ED2Cu);
    g_cpu0_fault.mmfar      = REG32(0xE000ED34u);
    g_cpu0_fault.bfar       = REG32(0xE000ED38u);
    g_cpu0_fault.sfsr       = REG32(0xE000EDE4u);
    g_cpu0_fault.sfar       = REG32(0xE000EDE8u);
    g_cpu0_fault.exc_return = exc_return;
    g_cpu0_fault.r0         = frame[0];
    g_cpu0_fault.r1         = frame[1];
    g_cpu0_fault.r2         = frame[2];
    g_cpu0_fault.r3         = frame[3];
    g_cpu0_fault.r12        = frame[4];
    g_cpu0_fault.lr         = frame[5];
    g_cpu0_fault.pc         = frame[6];
    g_cpu0_fault.xpsr       = frame[7];
    g_cpu0_fault.count++;

#if (RSIP_CFG_CPU0_DEBUG_START_FIX != 0u)
    if ((g_cpu0_fault.debug_start_fixed == 0u) &&
        (frame[6] >= RSIP_CODE_AREA_START) && (frame[6] < RSIP_CODE_AREA_END))
    {
        const uint32_t * vec = (const uint32_t *) 0x00000000u;   /* CPU0 __Vectors (VTOR) */

        g_cpu0_fault.debug_start_fixed = 1u;
        REG32(0xE000ED28u) = 0xFFFFFFFFu;          /* clear CFSR (w1c) */
        REG32(0xE000ED2Cu) = 0xFFFFFFFFu;          /* clear HFSR (w1c) */
        frame[6] = vec[1] & ~1u;                   /* PC   = Reset_Handler       */
        frame[7] = 0x01000000u;                    /* xPSR = Thumb, thread mode  */
        return;                                    /* exception return -> Reset_Handler */
    }
#endif

    __asm volatile ("bkpt #0");          /* debugger stops here : see g_cpu0_fault */

    for (;;)
    {
        __asm volatile ("nop");
    }
}

#define FAULT_ENTRY                         \
    __asm volatile (                        \
        "tst   lr, #4            \n"        \
        "ite   eq                \n"        \
        "mrseq r0, msp           \n"        \
        "mrsne r0, psp           \n"        \
        "mov   r1, lr            \n"        \
        "push  {r1, r2}          \n"        \
        "bl    cpu0_fault_capture\n"        \
        "pop   {r1, r2}          \n"        \
        "bx    r1                \n")

void HardFault_Handler (void)   { FAULT_ENTRY; }
void MemManage_Handler (void)   { FAULT_ENTRY; }
void BusFault_Handler (void)    { FAULT_ENTRY; }
void UsageFault_Handler (void)  { FAULT_ENTRY; }
void SecureFault_Handler (void) { FAULT_ENTRY; }

#endif /* RSIP_CFG_CPU0_FAULT_CAPTURE */
