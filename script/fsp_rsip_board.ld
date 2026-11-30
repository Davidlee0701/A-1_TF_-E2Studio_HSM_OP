/*
                  Linker File for Renesas FSP  -  board variant (rsip_hsm_144)

  Copy of rcarmcuu5x_rsipcore/script/gcc/fsp_rsip.ld (FSP 1.3.0+RSIP).
  Only change: the RSIP-M30A code region is placed where the board's
  RSIP option bytes point (read on the board with e2 studio, 30.11.2026):
      RSIP_OPBT1 RSIPRESV  = 0x0018_0000  (RSIP reset vector)
      RSIP_OPBT2 RSIPRACS0 = 0x0018_0000  (RSIP code area start)
      RSIP_OPBT5 RSIPRACE0 = 0x0020_0000  (RSIP code area end)
  FSP default puts RSIP code in the other bank (0x0040_0000), which the
  RSIP core never boots from with the options above.
      RSIP_ROM : 0x0018_0000 .. 0x001F_FFFF   (RSIP-M30A code)
      ROM      : 0x0000_0000 .. 0x0017_FFFF   (CPU0 code, Bank A below RSIP)
  Change BOARD_RSIP_ROM_* if the RSIP option bytes are changed.
  If FSP regenerates fsp_rsip.ld, re-apply this override block.
*/
INCLUDE memory_regions.ld

/* The memory information for each device is done in memory regions file.
 * The starting address and length of memory not defined in memory regions file are defined as 0. */

/* Double map mode support */
ROM_DOUBLE_START                       = DEFINED(ROM_DOUBLE_START) ? ROM_DOUBLE_START : 0;
ROM_DOUBLE_LENGTH                      = DEFINED(ROM_DOUBLE_LENGTH) ? ROM_DOUBLE_LENGTH : 0;
ROM_SINGLE_BANKA_START                 = DEFINED(ROM_SINGLE_BANKA_START) ? ROM_SINGLE_BANKA_START : 0;
ROM_SINGLE_BANKA_LENGTH                = DEFINED(ROM_SINGLE_BANKA_LENGTH) ? ROM_SINGLE_BANKA_LENGTH : 0;
ROM_SINGLE_BANKB_START                 = DEFINED(ROM_SINGLE_BANKB_START) ? ROM_SINGLE_BANKB_START : 0;
ROM_SINGLE_BANKB_LENGTH                = DEFINED(ROM_SINGLE_BANKB_LENGTH) ? ROM_SINGLE_BANKB_LENGTH : 0;

/* Calculate the ROM region size */
MEMORY_TYPE                             = DEFINED(MEMORY_TYPE) ? 0 : 0;
ROM_START                               = DEFINED(MEMORY_TYPE) ?
                                            (MEMORY_TYPE == 1 ? ROM_DOUBLE_START :
                                            DEFINED(BANK_SEL) ? (BANK_SEL == 1 ? ROM_SINGLE_BANKB_START : ROM_SINGLE_BANKA_START): 0)
                                            : 0;
ROM_LENGTH                              = DEFINED(MEMORY_TYPE) ?
                                            (MEMORY_TYPE == 1 ? ROM_DOUBLE_LENGTH :
                                            DEFINED(BANK_SEL) ? (BANK_SEL == 1 ? ROM_SINGLE_BANKB_LENGTH : ROM_SINGLE_BANKA_LENGTH): 0)
                                            : 0;

RSIP_ROM_START                          = DEFINED(MEMORY_TYPE) ?
                                            (MEMORY_TYPE == 1 ? ROM_DOUBLE_START :
                                            DEFINED(BANK_SEL) ? (BANK_SEL == 1 ? ROM_SINGLE_BANKA_START : ROM_SINGLE_BANKB_START): 0)
                                            : 0;
RSIP_ROM_LENGTH                         = DEFINED(MEMORY_TYPE) ?
                                            (MEMORY_TYPE == 1 ? ROM_DOUBLE_LENGTH :
                                            DEFINED(BANK_SEL) ? (BANK_SEL == 1 ? ROM_SINGLE_BANKA_LENGTH : ROM_SINGLE_BANKB_LENGTH): 0)
                                            : 0;

/* Secure CPU memory region */
RSIP_STCM_RAM_START                     = DEFINED(RSIP_STCM_RAM_START)? RSIP_STCM_RAM_START : 0;
RSIP_ROM_START                          = DEFINED(RSIP_ROM_START)? RSIP_ROM_START : 0;
RSIP_STCM_RAM_LENGTH                    = DEFINED(RSIP_STCM_RAM_LENGTH)? RSIP_STCM_RAM_LENGTH : 0;
RSIP_ROM_LENGTH                         = DEFINED(RSIP_ROM_LENGTH)? RSIP_ROM_LENGTH : 0;

/* ---- board override (see header) ---- */
BOARD_RSIP_ROM_START  = 0x00180000;
BOARD_RSIP_ROM_END    = 0x00200000;
RSIP_ROM_START        = BOARD_RSIP_ROM_START;
RSIP_ROM_LENGTH       = BOARD_RSIP_ROM_END - BOARD_RSIP_ROM_START;
ROM_LENGTH            = BOARD_RSIP_ROM_START - ROM_START;

/* Define memory regions. */
MEMORY
{
  RSIP_ROM (rx)                 : ORIGIN = RSIP_ROM_START,          LENGTH = RSIP_ROM_LENGTH
  ROM (rx)                      : ORIGIN = ROM_START,               LENGTH = ROM_LENGTH
  RAM_SELF (rwx)                : ORIGIN = RAM_SELF_START,          LENGTH = RAM_SELF_LENGTH
  RAM (rwx)                     : ORIGIN = RAM_START,               LENGTH = RAM_LENGTH
  RSIP_STCM_RAM (rwx)           : ORIGIN = RSIP_STCM_RAM_START,     LENGTH = RSIP_STCM_RAM_LENGTH
  GRAM (rwx)                    : ORIGIN = GRAM_START,              LENGTH = GRAM_LENGTH
  RRAM (rwx)                    : ORIGIN = RRAM_START,              LENGTH = RRAM_LENGTH
  DATA_FLASH (rx)               : ORIGIN = DATA_FLASH_START,        LENGTH = DATA_FLASH_LENGTH
  OPBT_Area (r)                 : ORIGIN = OPBYTE_AREA_START,       LENGTH = OPBYTE_AREA_LENGTH
}

/* Library configurations */
GROUP(libgcc.a libc.a libm.a)

/* Linker script to place sections and symbol values. Should be used together
 * with other linker script that defines memory regions FLASH and RAM.
 * It references following symbols, which must be DEFINED in code:
 *   Reset_Handler : Entry of reset handler
 *
 * It defines following symbols, which code can use without definition:
 *   CPU0:
 *   __exidx_start
 *   __exidx_end
 *   __copy_table_start__
 *   __copy_table_end__
 *   __zero_table_start__
 *   __zero_table_end__
 *   __etext
 *   __data_start__
 *   __data_load_start__
 *   __preinit_array_start
 *   __preinit_array_end
 *   __init_array_start
 *   __init_array_end
 *   __fini_array_start
 *   __fini_array_end
 *   __data_end__
 *   __bss_start__
 *   __bss_end__
 *   __HeapLimit
 *   __StackLimit
 *   __StackTop
 *   __stack
 *   __Vectors_End
 *   __Vectors_Size
 *  RSIPM:
 *   __rsip_stcm_ram_initialized_block_start
 *   __rsip_stcm_ram_initialized_block_end
 *   __rsip_stcm_ram_zero_initialized_block_start
 *   __rsip_stcm_ram_zero_initialized_block_end
 *   __Rsip_HeapLimit
 *   __Rsip_StackLimit
 *   __Rsip_StackTop
 *   __rsip_stack
 *   __RSIP_Vectors_End
 *   __RSIP_Vectors_Size
 */
ENTRY(Reset_Handler_RSIP)

SECTIONS
{
    /* RSIP */
    /* Vector table RSIP core */
    .intvect_RSIP :
    {
        __rsip_rom_start = .;

        /* Even though the vector table is not 256 entries (1KB) long, we still allocate that much
         * space because ROM registers are at address 0x400 and there is very little space
         * in between. */
        __RSIP_Vectors = .;
        KEEP(*(.rsip_fixed_vectors*))
        KEEP(*(.rsip_application_vectors*))
        __RSIP_Vectors_End = .;

        . = ALIGN(32);
    } > RSIP_ROM

    ASSERT(ORIGIN(RSIP_ROM) % 512 == 0, "RSIP_ROM memory region origin must be aligned to 512 bytes.")

    /* Size of Vector Table */
    __RSIP_Vectors_Size = __RSIP_Vectors_End - __RSIP_Vectors;

    .RSIP_text :
    {
        *(.RSIP_text*)
        *rcarmcuu5x_rsipcore*/**.o(.text*)
        *(.RSIP_rodata*)
        *rcarmcuu5x_rsipcore*/**.o(.rodata*)

        __rsip_rom_end = .;
    } > RSIP_ROM = 0xFF

    /* Calculate the address of RSIP_STCM_RAM_data in ROM */
    __RSIP_STCM_RAM_data_pre_location = .;
    . = ALIGN(16);

    PROVIDE(__code_flash_rsip_stcm_ram_initialized_block_start = LOADADDR(.RSIP_STCM_RAM_data));

    /* RSIP STCM RAM section start */
    .RSIP_STCM_RAM_start (NOLOAD):
    {
        . = ALIGN(16);
        __ddsc_RSIP_STCM_RAM_START = .;
    } > RSIP_STCM_RAM

    /* Initialized RSIP_STCM_RAM data. */
    .RSIP_STCM_RAM_data : ALIGN(16)
    {
        /* Initialized RSIP_STCM_RAM data start */
        __rsip_stcm_ram_initialized_block_start = .;

        KEEP(*(.RSIP_STCM_RAM_data*))
        *rcarmcuu5x_rsipcore*/**.o(.data.*)
        *rcarmcuu5x_rsipcore*/**.o(.data)

        /* Pad to eight byte alignment in case of ECC initialization. Fill zero. */
        . = ALIGN(8);

        /* Initialized RSIP_STCM_RAM data end */
        __rsip_stcm_ram_initialized_block_end = .;
    } > RSIP_STCM_RAM AT > RSIP_ROM = 0x00

    . = __rsip_stcm_ram_initialized_block_end;

    /* Uninitialized RSIP_STCM_RAM data. */
    .RSIP_STCM_RAM_bss ALIGN(8) (NOLOAD) :
    {
        /* Uninitialized RSIP_STCM_RAM data start */
        __rsip_stcm_ram_zero_initialized_block_start = .;

        KEEP(*(.RSIP_STCM_RAM_bss*))
        *rcarmcuu5x_rsipcore*/**.o(.bss*)

        /* Pad to eight byte alignment in case of ECC initialization. No fill because of NOLOAD. */
        . = ALIGN(8);

        /* Uninitialized RSIP_STCM_RAM data end */
        __rsip_stcm_ram_zero_initialized_block_end = .;
    } > RSIP_STCM_RAM

    /* Addresses exported for RSIP_STCM_RAM initialization. */
    __RSIP_STCM_RAM_data_init_start = LOADADDR(.RSIP_STCM_RAM_data);
    __RSIP_STCM_RAM_data_init_end = LOADADDR(.RSIP_STCM_RAM_data) + SIZEOF(.RSIP_STCM_RAM_data);

    ASSERT(ORIGIN(RSIP_STCM_RAM) % 8 == 0, "RSIP_STCM_RAM memory region origin must be aligned to 8 bytes.")
    ASSERT(LENGTH(RSIP_STCM_RAM) % 8 == 0, "RSIP_STCM_RAM memory region length must be a multiple of 8 bytes.")
    ASSERT(LOADADDR(.RSIP_STCM_RAM_bss) == ADDR(.RSIP_STCM_RAM_bss),
                                                ".RSIP_STCM_RAM_bss has (VMA != LMA) but should be NOLOAD (VMA == LMA).")
    ASSERT(LOADADDR(.RSIP_STCM_RAM_data) % 16 == 0, ".RSIP_STCM_RAM_data section must be aligned to 16 bytes.")
    ASSERT(SIZEOF(.RSIP_STCM_RAM_data) % 8 == 0, ".RSIP_STCM_RAM_data section size must be a multiple of 8 bytes.")
    ASSERT(LOADADDR(.RSIP_STCM_RAM_bss) % 8 == 0, ".RSIP_STCM_RAM_bss section must be aligned to 8 bytes.")
    ASSERT(SIZEOF(.RSIP_STCM_RAM_bss) % 8 == 0, ".RSIP_STCM_RAM_bss section size must be a multiple of 8 bytes.")
    ASSERT(__rsip_stcm_ram_zero_initialized_block_start == __rsip_stcm_ram_initialized_block_end,
                                                ".RSIP_STCM_RAM_bss section is not adjacent to .STCM_data section.")

    /* Restore location counter. */
    /* If RSIP_STCM_RAM is not present, this will be the address stored in '.' before ALIGN was attempted. */
    /* If RSIP_STCM_RAM is present, this will be the absolute address that follows the RSIP_STCM_RAM ROM location. */
    . = (SIZEOF(.RSIP_STCM_RAM_data) > 0) ? __RSIP_STCM_RAM_data_init_end : __RSIP_STCM_RAM_data_pre_location;

    /* Stacks are stored in this section. */
    .stack_dummy_RSIP (NOLOAD):
    {
        . = ALIGN(8);
        __Rsip_StackLimit = .;
        /* Main stack */
        KEEP(*(.rsip_stack))
        __Rsip_StackTop = .;
        /* Thread stacks */
        KEEP(*(.rsip_stack*))
        __Rsip_StackTopAll = .;
    } > RSIP_STCM_RAM

    /* RSIP STCM RAM section end */
    .RSIP_STCM_RAM_end (NOLOAD):
    {
        . = ALIGN(16);
        __ddsc_RSIP_STCM_RAM_END = .;
    } > RSIP_STCM_RAM

    PROVIDE(__rsip_stack = __Rsip_StackTopAll);

    /* This symbol represents the end of user allocated RAM. The RAM after this symbol can be used
       at run time for things such as ThreadX memory pool allocations. */
    __RSIP_RAM_segment_used_end__ = ALIGN(__Rsip_StackTopAll , 4);

    /* CPU0 */
    .text :
    {
        /* ROM section start */
        __ddsc_ROM_START = ABSOLUTE(ROM_START);

        __ROM_Start = .;

        /* FreeRTOS MPU privileged functions region.
         * Keep the interrupt table data and privileged/kernel code in this protected region. */
        . = ALIGN(32);
        __privileged_functions_start__ = .;

        /* Even though the vector table is not 256 entries (1KB) long, we still allocate that much
         * space because ROM registers are at address 0x400 and there is very little space
         * in between. */
        KEEP(*(.fixed_vectors*))
        KEEP(*(.application_vectors*))
        __Vectors_End = .;

        /* ROM Registers start at address 0x00000400 for devices that do not have the OPTION_SETTING region. */
        . = __ROM_Start + 0x400;
        KEEP(*(.rom_registers*))

        /* Reserving 0x100 bytes of space for ROM registers. */
        . = __ROM_Start + 0x500;

        /* Keep all functions explicitly placed in privileged_functions sections.
         * Protect the selected functions as kernel-level code with the FreeRTOS MPU. */
        KEEP(*(privileged_functions*))

        /* End the FreeRTOS MPU privileged functions region.
         * Use an inclusive end address when the region contains data. */
        . = ALIGN(32);
        __privileged_functions_end__ = . - 1;

        /* FreeRTOS MPU system-call wrapper region.
         * Allow unprivileged tasks to call FreeRTOS APIs through SVC/system-call. */
        . = ALIGN(32);
        __syscalls_flash_start__ = .;

        /* Keep all functions explicitly placed in freertos_system_calls sections.
         * Provide controlled entry points from User mode to kernel services. */
        KEEP(*(freertos_system_calls*))

        /* End the FreeRTOS MPU system-call wrapper region.
         * Use an inclusive end address when the region contains data. */
        . = ALIGN(32);
        __syscalls_flash_end__ = (. > __syscalls_flash_start__) ? (. - 1) : .;

        /* FreeRTOS MPU unprivileged flash region.
         * Normal application code is placed after this symbol. */
        . = ALIGN(32);
        __unprivileged_flash_start__ = .;

        /* Allocate flash write-boundary-aligned
         * space for sce9 wrapped public keys for mcuboot if the module is used.
         */
        . = ALIGN(128);

        *(.text*)

        KEEP(*(.version))
        KEEP(*(.init))
        KEEP(*(.fini))

        /* .ctors */
        *crtbegin.o(.ctors)
        *crtbegin?.o(.ctors)
        *(EXCLUDE_FILE(*crtend?.o *crtend.o) .ctors)
        *(SORT(.ctors.*))
        *(.ctors)

        /* .dtors */
        *crtbegin.o(.dtors)
        *crtbegin?.o(.dtors)
        *(EXCLUDE_FILE(*crtend?.o *crtend.o) .dtors)
        *(SORT(.dtors.*))
        *(.dtors)

        *(.rodata*)

        KEEP(*(.eh_frame*))

        /* End the FreeRTOS MPU unprivileged flash region.
         * Use an inclusive end address when the region contains data. */
        . = ALIGN(32);
        __unprivileged_flash_end__ = . - 1;

        __ROM_End = .;
    } > ROM = 0xFF

    __Vectors_Size = __Vectors_End - __Vectors;

    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > ROM

    __exidx_start = .;
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > ROM
    __exidx_end = .;

    __etext = LOADADDR(.data);

    /* RAM section start */
    .RAM_start (NOLOAD):
    {
        . = ALIGN(16);
        __ddsc_RAM_START = .;
    } > RAM

    /* If DTC is used, put the DTC vector table at the start of SRAM.
       This avoids memory holes due to 1K alignment required by it. */
    .fsp_dtc_vector_table (NOLOAD) :
    {
        . = ORIGIN(RAM);
        *(.fsp_dtc_vector_table)
    } > RAM

    __data_load_start__ = LOADADDR(.data);
    /* Initialized data section. */
    .data :
    {
        __data_start__ = .;
        . = ALIGN(4);

        /* FreeRTOS MPU privileged data region.
         * Keep the region inside the initialized data range,
         * so that startup code can copy the initial values correctly. */
        . = ALIGN(32);
        __privileged_ram_start__ = .;

        /* Keep all data explicitly placed in privileged_data sections.
         * Protect the selected variables as kernel-level data with the FreeRTOS MPU. */
        KEEP(*(privileged_data*))

        /* End the FreeRTOS MPU privileged data region.
         * Use an inclusive end address when the region contains data. */
        . = ALIGN(32);
        __privileged_ram_end__ = (. > __privileged_ram_start__) ? (. - 1) : .;

        __Code_In_RAM_Start = .;

        KEEP(*(.code_in_ram*))
        __Code_In_RAM_End = .;

        *(vtable)
        /* Don't use *(.data*) because it will place data meant for .data_flash in this section. */
        *(.data.*)
        *(.data)

        . = ALIGN(4);
        /* preinit data */
        PROVIDE_HIDDEN (__preinit_array_start = .);
        KEEP(*(.preinit_array))
        PROVIDE_HIDDEN (__preinit_array_end = .);

        . = ALIGN(4);
        /* init data */
        PROVIDE_HIDDEN (__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        PROVIDE_HIDDEN (__init_array_end = .);

        . = ALIGN(4);
        /* finit data */
        PROVIDE_HIDDEN (__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array))
        PROVIDE_HIDDEN (__fini_array_end = .);

        KEEP(*(.jcr*))

        . = ALIGN(4);

        /* All data end */
        __data_end__ = .;

    } > RAM AT > ROM

    /* GRAM section start */
    .gram_start (NOLOAD):
    {
        . = ALIGN(4);
        __ddsc_GRAM_START = .;
    } > GRAM

    PROVIDE(__code_flash_gram_initialized_block_start = LOADADDR(.gram_data));

    /* Initialized data section. */
    .gram_data :
    {
         /* Start of initialized GRAM region */
        __gram_initialized_block_start = .;

        /* Code relocated to GRAM */
        . = ALIGN(4);
        __Code_In_GRAM_Start = .;
        KEEP(*(.code_in_gram*))
        __Code_In_GRAM_End = .;

         /* Initialized data sections located in GRAM */
        *(.gram_data.*)
        *(.gram_data)
        . = ALIGN(4);

         /* End of initialized GRAM data region */
        __gram_initialized_block_end = .;
    } > GRAM AT > ROM

    /* RRAM section start */
    .rram_start (NOLOAD):
    {
        . = ALIGN(4);
        __ddsc_RRAM_START = .;
    } > RRAM

    .rram_etext :
    {
        /* Start of initialized code/data region in RRAM (copied from ROM) */
        __code_flash_rram_initialized_block_start = .;
    } > ROM

    /* Initialized data section. */
    .rram_data :
    {
         /* Start of initialized RRAM region */
        __rram_initialized_block_start = .;

        /* Code relocated to RRAM */
        . = ALIGN(4);
        __Code_In_RRAM_Start = .;
        KEEP(*(.code_in_rram*))
        __Code_In_RRAM_End = .;

         /* Initialized data sections located in RRAM */
        *(.rram_data.*)
        *(.rram_data)
        . = ALIGN(4);

         /* End of initialized RRAM data region */
        __rram_initialized_block_end = .;
    } > RRAM AT > ROM

    /* RAMSELF section start */
    .ramself_start (NOLOAD):
    {
        . = ALIGN(4);
        __ddsc_RAM_SELF_START = .;
    } > RAM_SELF

    .ramself_etext :
    {
        /* Start of initialized code/data region in RAM SELF (copied from ROM) */
        __code_flash_ramself_initialized_block_start = .;
    } > ROM

    /* Initialized data section. */
    .ramself_data :
    {
         /* Start of initialized RAM_SELF region */
        __ramself_initialized_block_start = .;

        /* Code relocated to RAM_SELF */
        . = ALIGN(4);
        __Code_In_RAMSELF_Start = .;
        KEEP(*(.code_in_ramself*))
        __Code_In_RAMSELF_End = .;

         /* Initialized data sections located in RAM_SELF */
        *(.ramself_data.*)
        *(.ramself_data)
        . = ALIGN(4);

         /* End of initialized RAM_SELF data region */
        __ramself_initialized_block_end = .;
    } > RAM_SELF AT > ROM

    .noinit (NOLOAD):
    {
        . = ALIGN(4);
        __noinit_start = .;
        KEEP(*(.noinit*))
        . = ALIGN(8);
        /* Place the FreeRTOS heap here so that the __HeapLimit calculation does not include the freertos heap. */
        KEEP(*(.heap.*))
        __noinit_end = .;
    } > RAM

    .gram_noinit (NOLOAD) :
    {
        . = ALIGN(4);
        /* Start of the non-initialized GRAM block. */
        __gram_noinit_block_start = .;
        /* Non-initialized GRAM sections. */
        *(.gram_noinit*)
        . = ALIGN(4);
        /* End of the non-initialized GRAM block. */
        __gram_noinit_block_end = .;
    } > GRAM

    .rram_noinit (NOLOAD) :
    {
        . = ALIGN(4);
        /* Start of the non-initialized RRAM block. */
        __rram_noinit_block_start = .;
        /* Non-initialized RRAM sections. */
        *(.rram_noinit*)
        . = ALIGN(4);
        /* End of the non-initialized RRAM block. */
        __rram_noinit_block_end = .;
    } > RRAM

    .ramself_noinit (NOLOAD) :
    {
        . = ALIGN(4);
        /* Start of the non-initialized RAM_SELF block. */
        __ramself_noinit_block_start = .;
        /* Non-initialized RAM_SELF sections. */
        *(.ramself_noinit*)
        . = ALIGN(4);
        /* End of the non-initialized RAM_SELF block. */
        __ramself_noinit_block_end = .;
    } > RAM_SELF

    .bss :
    {
        . = ALIGN(4);
        __bss_start__ = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > RAM

    .gram_bss (NOLOAD):
    {
        . = ALIGN(4);

        /* Start of secure non-initialized GRAM region */
        __gram_secure_zero_initialized_block_start = .;
        KEEP(*(.RSIP_gram_bss*))
        *rcarmcuu5x_rsipcore*/**.o(.gram_bss.*)
        *rcarmcuu5x_rsipcore*/**.o(.gram_bss)
        . = ALIGN(4);
        /* End of secure non-initialized GRAM region */
        __gram_secure_zero_initialized_block_end = .;

        __gram_bss_start__ = .;
        *(.gram_bss*)
        . = ALIGN(4);
        __gram_bss_end__ = .;
    } > GRAM

    .rram_bss (NOLOAD):
    {
        . = ALIGN(4);

        /* Start of non-initialized RRAM region */
        __rram_zero_initialized_block_start = .;
        /* Uninitialized RRAM BSS sections */
        *(.rram_bss*)
        . = ALIGN(4);
        /* End of non-initialized RRAM region */
        __rram_zero_initialized_block_end = .;
    } > RRAM

    .ramself_bss (NOLOAD):
    {
        . = ALIGN(4);

        /* Start of non-initialized RAM_SELF region */
        __ramself_zero_initialized_block_start = .;
        /* Uninitialized RAM_SELF BSS sections */
        *(.ramself_bss*)
        . = ALIGN(4);
        /* End of non-initialized RAM_SELF region */
        __ramself_zero_initialized_block_end = .;
    } > RAM_SELF

    .heap (NOLOAD):
    {
        . = ALIGN(8);
        __HeapBase = .;
        /* Place the STD heap here. */
        KEEP(*(.heap))
        __HeapLimit = .;
    } > GRAM

    /* Stacks are stored in this section. */
    .stack_dummy (NOLOAD):
    {
        . = ALIGN(8);
        __StackLimit = .;
        /* Main stack */
        KEEP(*(.stack))
        __StackTop = .;
        /* Thread stacks */
        KEEP(*(.stack*))
        __StackTopAll = .;
    } > RAM

    PROVIDE(__stack = __StackTopAll);

    /* This symbol represents the end of user allocated RAM. The RAM after this symbol can be used
       at run time for things such as ThreadX memory pool allocations. */
    __RAM_segment_used_end__ = ALIGN(__StackTopAll , 4);

    /* Non-secure buffers must be in non-secure RAM. This is primarily used for the EDMAC in flat projects.
     * The EDMAC is a non-secure bus master and can only access non-secure RAM. */
    .ns_buffer (NOLOAD):
    {
        /* Allocate RAM on a 32-byte boundary to help with placement of Ethernet buffers. */
        . = .;

        KEEP(*(.ns_buffer*))
    } > RAM

    /* ROM/RAM section end */
    .rom_end (NOLOAD):
    {
        . = ALIGN(4);
        /* End address of ROM region */
        __ddsc_ROM_END = .;
    } > ROM

    .ram_end (NOLOAD):
    {
        . = ALIGN(4);
        /* End address of RAM region */
        __ddsc_RAM_END = .;
    } > RAM

    .gram_end (NOLOAD):
    {
        . = ALIGN(4);
        /* End address of GRAM region */
        __ddsc_GRAM_END = .;
    } > GRAM

    .rram_end (NOLOAD):
    {
        . = ALIGN(4);
        /* End address of RRAM region */
        __ddsc_RRAM_END = .;
    } > RRAM

    .ramself_end (NOLOAD):
    {
        . = ALIGN(4);
        /* End address of RAM SELF region */
        __ddsc_RAM_SELF_END = .;
    } > RAM_SELF

    /* Data flash. */
    .data_flash :
    {
        . = ORIGIN(DATA_FLASH);
        __ddsc_DATA_FLASH_START = .;
        __Data_Flash_Start = .;
        KEEP(*(.data_flash*))
        __Data_Flash_End = .;
        __ddsc_DATA_FLASH_END = .;
    } > DATA_FLASH

    /* OPBT */
    .OPBT0_top :
    {
        __ddsc_OPBYTE_AREA_START = .;
        KEEP(*(.OPBT0_top*))
        __ddsc_OPBYTE_AREA_END = .;
    } > OPBT_Area
}
