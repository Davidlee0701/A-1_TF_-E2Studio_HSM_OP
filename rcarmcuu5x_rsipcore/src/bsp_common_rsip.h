/*
* Copyright (c) 2024 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef BSP_COMMON_RSIP_H
#define BSP_COMMON_RSIP_H

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "bsp_irq_info_rsip.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define BSP_RSIP_STACK_ALIGNMENT                (8)

/* Compiler */
#define BSP_RSIP_SECTION_TEXT                   ".RSIP_text"
#define BSP_RSIP_SECTION_STCM_DATA              ".RSIP_STCM_RAM_data"
#define BSP_RSIP_SECTION_STCM_BSS               ".RSIP_STCM_RAM_bss"
#define BSP_RSIP_SECTION_RODATA                 ".RSIP_rodata"
#define BSP_RSIP_SECTION__GRAM_BSS              ".RSIP_gram_bss"

#define BSP_GRAM_SECTION_TEXT                   ".code_in_gram"
#define BSP_GRAM_SECTION_DATA                   ".gram_data"
#define BSP_GRAM_SECTION_BSS                    ".gram_bss"
#define BSP_GRAM_SECTION_NOINIT                 ".gram_noinit"

#define BSP_RRAM_SECTION_TEXT                   ".code_in_rram"
#define BSP_RRAM_SECTION_DATA                   ".rram_data"
#define BSP_RRAM_SECTION_BSS                    ".rram_bss"
#define BSP_RRAM_SECTION_NOINIT                 ".rram_noinit"

#define BSP_RAMSELF_SECTION_TEXT                ".code_in_ramself"
#define BSP_RAMSELF_SECTION_DATA                ".ramself_data"
#define BSP_RAMSELF_SECTION_BSS                 ".ramself_bss"
#define BSP_RAMSELF_SECTION_NOINIT              ".ramself_noinit"

#define BSP_RSIP_SECTION_APPLICATION_VECTORS    ".rsip_application_vectors"
#define BSP_RSIP_SECTION_FIXED_VECTORS          ".rsip_fixed_vectors"
#ifndef BSP_RSIP_SECTION_STACK
 #define BSP_RSIP_SECTION_STACK                 BSP_UNINIT_SECTION_PREFIX ".rsip_stack"
#endif

#if defined(__GNUC__) || (defined(__llvm__) && defined(__clang__))
 #ifndef BSP_RSIP_SECTION_HEAP
  #define BSP_RSIP_SECTION_HEAP                 ".heap"
 #endif
#elif defined(__ICCARM__)
 #ifndef BSP_RSIP_SECTION_HEAP
  #define BSP_RSIP_SECTION_HEAP                 "HEAP"
 #endif
#endif

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

#endif
