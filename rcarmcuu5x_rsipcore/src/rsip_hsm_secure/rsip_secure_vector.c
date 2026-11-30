/*******************************************************************************
* File Name   : rsip_secure_vector.c  (RSIP-M30A core = CPU1)
* Description : RSIP application vector table with IRQ34 INTH2S (Host -> RSIP doorbell).
*
*   GHS  : sample_project/secure_cpu_vectors.arm  ".word (RSIP_INTH2S0_Handler + 1) ; IRQ34"
*   FSP  : rcarmcuu5x_rsipcore/src/vector_data_rsip.c builds g_rsip_vector_table[]
*          only when VECTOR_DATA_IRQ_RSIP_COUNT > 0 (FSP UM "RSIP-M30A support on FSP").
*          While that count is 0 (default) this file provides the table, so the
*          generated files can stay untouched. If you follow the FSP UM procedure
*          instead (edit vector_data_rsip.c/.h), put
*              [VECTOR_NUMBER_INTH2S_RSIP_IRQn] = RSIP_INTH2S0_Handler,
*          into that table; this file then compiles to nothing.
* History     : 30.11.2026 e2 studio / FSP 1.3.0+RSIP migration
*******************************************************************************/
#include "bsp_api.h"
#include "../bsp_common_rsip.h"
#include "../vector_data_rsip.h"

#if (VECTOR_DATA_IRQ_RSIP_COUNT == 0)

void RSIP_INTH2S0_Handler(void);       /* secure_cpu_main.c */

BSP_DONT_REMOVE const fsp_vector_t g_rsip_vector_table[BSP_RSIP_ICU_VECTOR_MAX_ENTRIES] \
    BSP_PLACE_IN_SECTION(BSP_RSIP_SECTION_APPLICATION_VECTORS) =
{
    [VECTOR_NUMBER_INTH2S_RSIP_IRQn] = RSIP_INTH2S0_Handler,   /* IRQ34 INTH2S (Host -> RSIP) */
};

#endif /* VECTOR_DATA_IRQ_RSIP_COUNT == 0 */
