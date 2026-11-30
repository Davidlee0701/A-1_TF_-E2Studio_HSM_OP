/*******************************************************************************
* File Name   : rsip_secure_entry.c  (RSIP-M30A core = CPU1)
* Description : Hooks the sample into the FSP RSIP boot WITHOUT editing
*               rcarmcuu5x_rsipcore/src/main_rsip.c.
*               main_rsip.c is re-copied from the FSP pack by "Generate Project
*               Content" (TODO template), so the sample uses the GNU linker
*               option (C/C++ Build > Settings > GNU Arm Cross C Linker >
*               Miscellaneous > Other linker flags):
*                   -Wl,--wrap=main_RSIP_secure -Wl,--wrap=main_RSIP_app
*               startup_rsip.c Reset_Handler_RSIP then calls
*                   __wrap_main_RSIP_secure()  [BP-S0]  -> main_RSIP_secure() (FSP template)
*                   RSIP_Trigger_CPU0_Startup()          (CPU0WAITCR.CPUWAIT = 0)
*                   __wrap_main_RSIP_app()              -> main_RSIP_app()    (FSP template)
*                                                       -> secure_cpu_main()  (never returns)
*               If the linker option is missing, the link stops with
*               "undefined reference to __real_main_RSIP_app" (see
*               g_rsip_real_app_entry, referenced from RSIP_INTH2S0_Handler).
* History     : 30.11.2026 1.10  e2 studio / FSP 1.3.0+RSIP port
*******************************************************************************/
#include <stdint.h>

int  __real_main_RSIP_secure(void);
int  __real_main_RSIP_app(void);
int  __wrap_main_RSIP_secure(void);
int  __wrap_main_RSIP_app(void);
void secure_cpu_main(void);              /* rsip_hsm_secure/secure_cpu_main.c */

/* debug helper (Expressions, CPU1) :
   1 = main_RSIP_secure done   2 = main_RSIP_app entered
   3 = secure_cpu_main entered 4 = first Host request (INTH2S) served       */
volatile uint32_t g_rsip_boot_stage;

/* link-time guard : resolves only when -Wl,--wrap=main_RSIP_app is set.
   In the debugger it shows the address of the FSP template main_RSIP_app. */
int (* volatile const g_rsip_real_app_entry)(void) = &__real_main_RSIP_app;

int __wrap_main_RSIP_secure(void)                                     /* [BP-S0] */
{
    int ret = __real_main_RSIP_secure();   /* FSP template : secure boot (empty) */
    g_rsip_boot_stage = 1u;
    return ret;
}

int __wrap_main_RSIP_app(void)
{
    g_rsip_boot_stage = 2u;
    (void)__real_main_RSIP_app();          /* FSP template : user part (empty)   */
    secure_cpu_main();                     /* CMDREG init, 'RDY!' token, IRQ34 wait loop */
    return 0;
}
