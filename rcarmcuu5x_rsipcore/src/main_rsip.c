#include "hal_data.h"
#include "bsp_common_rsip.h"

extern int main_RSIP_secure(void);
extern int main_RSIP_app(void);

/*******************************************************************************************************************//**
 * Entry point for user-defined secure boot services.
 * Typical steps include: initializing security IPs, loading firmware from Flash to RAM,
 * and authenticating the firmware image before execution.
 * Function is currently empty—user should implement secure boot logic as needed.
 **********************************************************************************************************************/
int main_RSIP_secure ()
{
    /* TODO: add your own code here */

    return 0;
}

/*******************************************************************************************************************//**
 * main_RSIP_app(): User application after secure boot and CPU0 startup trigger
 **********************************************************************************************************************/
int main_RSIP_app ()
{
    /* TODO: add your own code here */

    return 0;
}
