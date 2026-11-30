/*******************************************************************************
* File Name   : rsip_option_bytes.c
* Device(s)   : R-Car U5L4 RSIP (R7F711002EBFA_RSIP / R7F711001EBBB_RSIP)
* Description : Option byte images (source of the values).
*               The post-build step script/make_cpu0_elf.ps1 exports both
*               sections to Debug/<Project>_OPBT.mot and removes them from the
*               two ELFs that the debugger loads. Write the .mot with RFP
*               (Block Settings : Config Area 1 + Security Setting).
*               The e2 studio E2 debugger cannot write these areas
*               (device file rcaru5x_e2_RSIP.1.3.0+RSIP.xml : SSA = ProhibitMemArea,
*               "write-prohibited memory area" -> Load failed, 30.11.2026).
*
*   [A] CSA (Configuration Setting Area) back side : 0x4012_1300 - 0x4012_145F
*       = <CSAb_base> + 0x300 : SW config OPBT x32, CPU0 vector base, OPBT0-47
*       section .OPBT0_top (OPBT_Area of the linker script)
*       Values = "state at the shipping" except OPBT3 = 0xFFFF_FFFD (STMSEL = 0,
*       dual-core debug).
*
*   [B] RSIP_OPBT0-7 (Security Setting Area) back side : 0x4012_2700 - 0x4012_271F
*       section .rsip_opbt (-Wl,--section-start=.rsip_opbt=0x40122700)
*       Values = board values (read at 0x4012_1F00) : RSIP code 0x0018_0000 ..
*       0x0020_0000, which script/fsp_rsip_board.ld uses for RSIP_ROM.
*       RSIPRESV/RACS0/RACE0 and RSIP_ROM must always match.
*
* History     : 30.11.2026 1.00  first version
*             : 30.11.2026 1.10  .mot + RFP flow, board RSIP_OPBT values
*******************************************************************************/
#include <stdint.h>
#include "bsp_api.h"
#include "rsip_hsm_cfg.h"

#if (RSIP_CFG_EMBED_CSA_OPBT != 0u)

 #if defined(BSP_OPBT_CFG_SETTING_ENABLE) && (BSP_OPBT_CFG_SETTING_ENABLE != 0)
  #error "BSP tab 'Enable Configuration Setting Area' is True: set RSIP_CFG_EMBED_CSA_OPBT = 0 (both write .OPBT0_top)"
 #endif

/* <CSAb_base> + 0x300 .. 0x45F : 88 words (same layout as FSP opbt_setting) */
const uint32_t g_rsip_csa_opbt[88] __attribute__((used, section(".OPBT0_top"))) =
{
    /* +0x300 .. +0x37C : Software Configuration Option Byte n = 0..31 */
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,

    /* +0x380 : Vector Table Base Address (CPU0) = Bank A 0x0000_0000 */
    RSIP_CFG_CSA_CPU0_VECTOR_BASE,
    /* +0x384 .. +0x39C : Reserved (need to be programmed) */
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,

    /* +0x3A0 .. +0x45C : OPBT0 .. OPBT47 */
    0x3FE30010u,        /* OPBT0                                   (shipping) */
    0xFE7B0000u,        /* OPBT1                                   (shipping) */
    0xFFFFFFFFu,        /* OPBT2  reserved                                    */
    RSIP_CFG_CSA_OPBT3, /* OPBT3  STMSEL = 0 (shipping 0xFFFFFFFF)            */
    0xFCFFFFFFu,        /* OPBT4                                   (shipping) */
    0xFFFFE7FFu,        /* OPBT5  reserved                         (shipping) */
    0xFFFFFFFFu,        /* OPBT6                                   (shipping) */
    0xFFFFFFFFu,        /* OPBT7  reserved                                    */
    0xF9FFFFFFu,        /* OPBT8                                   (shipping) */
    0xFFFFFFFFu,        /* OPBT9  reserved                                    */
    0xFAFFFCCAu,        /* OPBT10 Main OSC / clock                 (shipping) */
    0xEFFFFFFFu,        /* OPBT11                                  (shipping) */
    0xFFFFFFFDu,        /* OPBT12 MAPMODE = 01b Single map         (shipping) */
    0xFFFFFFFFu,        /* OPBT13 Bank A valid                     (shipping) */
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,   /* OPBT14-19 reserved */
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,   /* OPBT20-25 reserved */
    0xFFFF0010u,        /* OPBT26                                  (shipping) */
    0xFFFF0000u,        /* OPBT27                                  (shipping) */
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,   /* OPBT28-34 */
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,   /* OPBT35-41 */
    0xFFFFFFFFu,        /* OPBT42                                  (shipping) */
    0x2B01B824u,        /* OPBT43                                  (shipping) */
    0x2C000000u,        /* OPBT44                                  (shipping) */
    0xFFFFFFFFu,        /* OPBT45                                  (shipping) */
    0xFFFFFFFFu,        /* OPBT46 reserved                                    */
    0xFFFFFFFFu,        /* OPBT47                                  (shipping) */
};

#endif /* RSIP_CFG_EMBED_CSA_OPBT */

#if (RSIP_CFG_EMBED_RSIP_OPBT != 0u)

/* <SSAb_base> + 0x700 .. 0x71C : RSIP_OPBT0 .. RSIP_OPBT7
 * = values read on the board (front side 0x4012_1F00, 30.11.2026).
 * script/fsp_rsip_board.ld places RSIP code at RSIPRESV/RACS0 0x0018_0000. */
const uint32_t g_rsip_opbt[8] __attribute__((used, section(".rsip_opbt"))) =
{
    0x0FFFFFFFu,        /* RSIP_OPBT0  RSIPON = 0 : RSIP-M30A on                         */
    0x00180000u,        /* RSIP_OPBT1  RSIPRESV  : RSIP reset vector (= __RSIP_Vectors)  */
    0x00180000u,        /* RSIP_OPBT2  RSIPRACS0 : RSIP code area start                  */
    0x400C0000u,        /* RSIP_OPBT3  RSIPRAD   : RSIP data area (Data Area 2)          */
    0xEFFFBFCFu,        /* RSIP_OPBT4  (board value)                                     */
    0x00200000u,        /* RSIP_OPBT5  RSIPRACE0 : RSIP code area end                    */
    0xFFFFFFFFu,        /* RSIP_OPBT6  region 1 disabled                                 */
    0xFFFFFFFFu,        /* RSIP_OPBT7  region 1 disabled                                 */
};

#endif /* RSIP_CFG_EMBED_RSIP_OPBT */
