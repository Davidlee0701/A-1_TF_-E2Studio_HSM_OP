################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

-include makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include src/rsip_hsm/subdir.mk
-include src/subdir.mk
-include rcarmcuu5x_rsipcore/src/rsip_hsm_secure/subdir.mk
-include rcarmcuu5x_rsipcore/src/subdir.mk
-include rcarmcuu5x_rsipcore/secureboot/subdir.mk
-include rcarmcuu5x_rsipcore/script/gcc/subdir.mk
-include rcarmcuu5x_gen/subdir.mk
-include rcarmcu/fsp/src/r_ioport/subdir.mk
-include rcarmcu/fsp/src/bsp/mcu/rcarmcuu5l/subdir.mk
-include rcarmcu/fsp/src/bsp/mcu/all/subdir.mk
-include rcarmcu/fsp/src/bsp/cmsis/Device/RENESAS/Source/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(JMP_DEPS)),)
-include $(JMP_DEPS)
endif
ifneq ($(strip $(FSY_DEPS)),)
-include $(FSY_DEPS)
endif
ifneq ($(strip $(C_UPPER_DEPS)),)
-include $(C_UPPER_DEPS)
endif
ifneq ($(strip $(SRC_UPPER_DEPS)),)
-include $(SRC_UPPER_DEPS)
endif
ifneq ($(strip $(P_UPPER_DEPS)),)
-include $(P_UPPER_DEPS)
endif
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(PP_UPPER_DEPS)),)
-include $(PP_UPPER_DEPS)
endif
ifneq ($(strip $(P_DEPS)),)
-include $(P_DEPS)
endif
ifneq ($(strip $(FSY_UPPER_DEPS)),)
-include $(FSY_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
ifneq ($(strip $(SRC_DEPS)),)
-include $(SRC_DEPS)
endif
ifneq ($(strip $(JMP_UPPER_DEPS)),)
-include $(JMP_UPPER_DEPS)
endif
ifneq ($(strip $(PP_DEPS)),)
-include $(PP_DEPS)
endif
ifneq ($(strip $(SX_DEPS)),)
-include $(SX_DEPS)
endif
ifneq ($(strip $(ASM_UPPER_DEPS)),)
-include $(ASM_UPPER_DEPS)
endif
ifneq ($(strip $(SX_UPPER_DEPS)),)
-include $(SX_UPPER_DEPS)
endif
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
rsip_hsm_144_u5l_ep.srec \

SECONDARY_SIZE += \
rsip_hsm_144_u5l_ep.siz \


# All Target
all:
	$(MAKE) --no-print-directory main-build
	$(MAKE) --no-print-directory post-build

# Main-build Target
main-build: rsip_hsm_144_u5l_ep.elf secondary-outputs

# Tool invocations
rsip_hsm_144_u5l_ep.elf: $(OBJS) $(USER_OBJS) $(LINKER_SCRIPT)
	$(file > rsip_hsm_144_u5l_ep.elf.in,-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 -O2 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-strict-aliasing -Wunused -Wuninitialized -Wall -Wextra -Wmissing-declarations -Wconversion -Wpointer-arith -Wshadow -Wlogical-op -Waggregate-return -Wfloat-equal -g -T "fsp_rsip_board.ld" -Xlinker --gc-sections -L "E:\\RCAR_U5L\\Sample_NoRSIP_Secu\\example_projects\\rcarmcuu5l4\\rsip_hsm_144\\rsip_hsm_144_u5l_ep\\e2studio/script" -L "E:\\RCAR_U5L\\Sample_NoRSIP_Secu\\example_projects\\rcarmcuu5l4\\rsip_hsm_144\\rsip_hsm_144_u5l_ep\\e2studio\\script/gcc" -L "E:\\RCAR_U5L\\Sample_NoRSIP_Secu\\example_projects\\rcarmcuu5l4\\rsip_hsm_144\\rsip_hsm_144_u5l_ep\\e2studio\\rcarmcuu5x_rsipcore\\script\\gcc" -Wl,-Map,"rsip_hsm_144_u5l_ep.map" --specs=nano.specs -Wl,--wrap=main_RSIP_secure -Wl,--wrap=main_RSIP_app -Wl,--section-start=.rsip_opbt=0x40122700 -Wl,--undefined=g_rsip_opbt -o "rsip_hsm_144_u5l_ep.elf" -Wl,--start-group $(OBJS) $(USER_OBJS) $(LIBS) -Wl,--end-group)
	@echo Building target: $@ && arm-none-eabi-gcc @"rsip_hsm_144_u5l_ep.elf.in"
rsip_hsm_144_u5l_ep.srec: rsip_hsm_144_u5l_ep.elf
	arm-none-eabi-objcopy -O srec "rsip_hsm_144_u5l_ep.elf"  "rsip_hsm_144_u5l_ep.srec"
rsip_hsm_144_u5l_ep.siz: rsip_hsm_144_u5l_ep.elf
	arm-none-eabi-size --format=berkeley "rsip_hsm_144_u5l_ep.elf"
# Other Targets
clean:
	-$(file > clean_file.tmp,  $(JMP_DEPS)  $(FSY_DEPS)  $(C_UPPER_DEPS)  $(SECONDARY_SIZE)  $(SRC_UPPER_DEPS)  $(P_UPPER_DEPS)  $(S_DEPS)  $(PP_UPPER_DEPS)  $(P_DEPS)  $(FSY_UPPER_DEPS)  $(C_DEPS)  $(SRC_DEPS)  $(JMP_UPPER_DEPS)  $(PP_DEPS)  $(SX_DEPS)  $(ASM_UPPER_DEPS)  $(SX_UPPER_DEPS)  $(OBJS)  $(SECONDARY_FLASH)  $(ASM_DEPS)  $(SREC)  $(S_UPPER_DEPS)  $(MAP) )
	-@ xargs -P 2 -s 32000 -t -a clean_file.tmp $(RM)
	-@$(RM) clean_file.tmp
	-$(RM)  rsip_hsm_144_u5l_ep.elf
	-@echo ' '

post-build:
	-@echo 'Create ${ProjName}_CPU0.elf (entry = Reset_Handler) for CPU0 debug'
	-powershell -NoProfile -ExecutionPolicy Bypass -File "E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/script/make_cpu0_elf.ps1" "rsip_hsm_144_u5l_ep"
	-@echo ' '

secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_SIZE)

.PHONY: all clean dependents post-build

-include ../makefile.targets
