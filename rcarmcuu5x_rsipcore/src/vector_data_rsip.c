/* generated vector source file - do not edit */
#include "bsp_api.h"
#include "bsp_common_rsip.h"

/* Do not build these data structures if no interrupts are currently allocated because IAR will have build errors. */

#if VECTOR_DATA_IRQ_RSIP_COUNT > 0
BSP_DONT_REMOVE const fsp_vector_t g_rsip_vector_table[BSP_RSIP_ICU_VECTOR_MAX_ENTRIES] \
    BSP_PLACE_IN_SECTION(BSP_RSIP_SECTION_APPLICATION_VECTORS) =
    {
    };
#endif                                 /* VECTOR_DATA_IRQ_RSIP_COUNT */
