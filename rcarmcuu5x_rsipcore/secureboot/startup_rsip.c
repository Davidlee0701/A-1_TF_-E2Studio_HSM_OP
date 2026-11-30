/*
* Copyright (c) 2024 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @addtogroup BSP_MCU
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "bsp_common_rsip.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Defines function pointers to be used with vector table. */
typedef void (* exc_ptr_t)(void);

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Linker-defined RAM region symbols
 **********************************************************************************************************************/
extern const uint32_t RSIP_STCM_RAM_START;
extern const uint32_t RSIP_STCM_RAM_LENGTH;
extern const uint32_t GRAM_START;
extern const uint32_t GRAM_LENGTH;

/***********************************************************************************************************************
 * Private global variables and functions
 **********************************************************************************************************************/
void       Reset_Handler_RSIP(void);
void       Default_Handler_RSIP(void);
void       RAM_RSIP_Init(void);
void       SystemInit_RSIP(void);
void       RSIP_Trigger_CPU0_Startup(void);
extern int main_RSIP_secure(void);
extern int main_RSIP_app(void);

BSP_ATTRIBUTE_STACKLESS void RAM_RSIP_Init ()
{
    __ASM volatile (
        "mov r5, lr                 \n"     /* Save the LR register from caller Reset_Handler */
        "mov r4, #0xaaaaaaaa        \n"     /* Initialize default value */

        "ldr r1, = GRAM_START       \n"     /* Load GRAM_START base address to r1 */
        "ldr r2, = GRAM_LENGTH      \n"     /* Load GRAM_LENGTH to r2 */
        "add r2, r1, r2             \n"
        "bl FillDefaultValue        \n"

        "ldr r1, = RSIP_STCM_RAM_START  \n" /* RSIP_STCM_RAM_START base address to r1 */
        "ldr r2, = RSIP_STCM_RAM_LENGTH \n" /* RSIP_STCM_RAM_LENGTH length to r2 */
        "add r2, r1, r2             \n"
        "bl FillDefaultValue        \n"

        "bx r5                      \n"     /* Return to caller (Reset_Handler) */

        /*******************************************************************************
         * Initialize the RAM space via 4 bytes write accesses
         *******************************************************************************/

        "FillDefaultValue:          \n"
        "   str  r4, [r1]           \n"
        "   add r1, r1, #4          \n"
        "LoopFillDefaultValue:      \n"
        "   cmp r1, r2              \n"
        "   blo FillDefaultValue    \n"
        "   bx lr                   \n" /* Return to initialization process */
        );
}

/*******************************************************************************************************************//**
 * SOC starts executing here out of reset. Main stack pointer is set up already.
 **********************************************************************************************************************/
void Reset_Handler_RSIP (void)
{
    /* RAM initialization */
    RAM_RSIP_Init();

    /* Initialize system using BSP. */
    SystemInit_RSIP();

    /* Entry point for user-defined secure boot services */
    main_RSIP_secure();

    /* Release CPUWAIT for normal boot */
    RSIP_Trigger_CPU0_Startup();

    /* Call user application. */
    main_RSIP_app();

    while (1)
    {
        /* Infinite Loop. */
    }
}

/*******************************************************************************************************************//**
 * Default exception handler.
 **********************************************************************************************************************/
void Default_Handler_RSIP (void)
{
    /** A error has occurred. The user will need to investigate the cause. Common problems are stack corruption
     *  or use of an invalid pointer. Use the Fault Status window in e2 studio or manually check the fault status
     *  registers for more information.
     */
    BSP_CFG_HANDLE_UNRECOVERABLE_ERROR(0);
}

/* Main stack */
static uint8_t g_rsip_main_stack[BSP_RSIP_CFG_STACK_MAIN_BYTES] \
    BSP_ALIGN_VARIABLE(BSP_RSIP_STACK_ALIGNMENT) BSP_PLACE_IN_SECTION(BSP_RSIP_SECTION_STACK);

/* Heap */
#if (BSP_RSIP_CFG_HEAP_SIZE_BYTES > 0)
BSP_DONT_REMOVE static uint8_t g_rsip_heap[BSP_RSIP_CFG_HEAP_SIZE_BYTES] \
    BSP_ALIGN_VARIABLE(BSP_RSIP_STACK_ALIGNMENT) BSP_PLACE_IN_SECTION(BSP_RSIP_SECTION_HEAP);
#endif

/* All system exceptions in the vector table are weak references to Default_Handler_RSIP.
 * If the user wishes to handle these exceptions in their code they should define their own function with the same name.
 */
#define RSIP_WEAK_REF_ATTRIBUTE    __attribute__((weak, alias("Default_Handler_RSIP")))

void HardFault_Handler_RSIP(void)                       RSIP_WEAK_REF_ATTRIBUTE;
void MemManage_Handler_RSIP(void)                       RSIP_WEAK_REF_ATTRIBUTE;
void BusFault_Handler_RSIP(void)                        RSIP_WEAK_REF_ATTRIBUTE;
void UsageFault_Handler_RSIP(void)                      RSIP_WEAK_REF_ATTRIBUTE;
void SecureFault_Handler_RSIP(void)                     RSIP_WEAK_REF_ATTRIBUTE;
void SVC_Handler_RSIP(void)                             RSIP_WEAK_REF_ATTRIBUTE;
void DebugMon_Handler_RSIP(void)                        RSIP_WEAK_REF_ATTRIBUTE;
void PendSV_Handler_RSIP(void)                          RSIP_WEAK_REF_ATTRIBUTE;
void SysTick_Handler_RSIP(void)                         RSIP_WEAK_REF_ATTRIBUTE;
void NMI_Handler_RSIP(void)                             RSIP_WEAK_REF_ATTRIBUTE;

/* Vector table. */
BSP_DONT_REMOVE const exc_ptr_t __RSIP_Vectors[BSP_CORTEX_VECTOR_TABLE_ENTRIES] BSP_PLACE_IN_SECTION(
    BSP_RSIP_SECTION_FIXED_VECTORS) =
{
    (exc_ptr_t) (&g_rsip_main_stack[0] + BSP_RSIP_CFG_STACK_MAIN_BYTES), /*      Initial Stack Pointer     */
    Reset_Handler_RSIP,                                                  /*      Reset Handler             */
    NMI_Handler_RSIP,                                                    /*      NMI Handler               */
    HardFault_Handler_RSIP,                                              /*      Hard Fault Handler        */
    MemManage_Handler_RSIP,                                              /*      MPU Fault Handler         */
    BusFault_Handler_RSIP,                                               /*      Bus Fault Handler         */
    UsageFault_Handler_RSIP,                                             /*      Usage Fault Handler       */
    SecureFault_Handler_RSIP,                                            /*      Secure Fault Handler      */
    0,                                                                   /*      Reserved                  */
    0,                                                                   /*      Reserved                  */
    0,                                                                   /*      Reserved                  */
    SVC_Handler_RSIP,                                                    /*      SVCall Handler            */
    DebugMon_Handler_RSIP,                                               /*      Debug Monitor Handler     */
    0,                                                                   /*      Reserved                  */
    PendSV_Handler_RSIP,                                                 /*      PendSV Handler            */
    SysTick_Handler_RSIP,                                                /*      SysTick Handler           */
};

/** @} (end addtogroup BSP_MCU) */
