################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_entry.c \
../rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_vector.c \
../rcarmcuu5x_rsipcore/src/rsip_hsm_secure/secure_cpu_main.c 

C_DEPS += \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_entry.d \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_vector.d \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/secure_cpu_main.d 

OBJS += \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_entry.o \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/rsip_secure_vector.o \
./rcarmcuu5x_rsipcore/src/rsip_hsm_secure/secure_cpu_main.o 

SREC += \
rsip_hsm_144_u5l_ep.srec 

MAP += \
rsip_hsm_144_u5l_ep.map 


# Each subdirectory must supply rules for building sources it contributes
rcarmcuu5x_rsipcore/src/rsip_hsm_secure/%.o: ../rcarmcuu5x_rsipcore/src/rsip_hsm_secure/%.c
	$(file > $@.in,-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 -O2 -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-strict-aliasing -Wunused -Wuninitialized -Wall -Wextra -Wmissing-declarations -Wconversion -Wpointer-arith -Wshadow -Wlogical-op -Waggregate-return -Wfloat-equal -g -D_RENESAS_RCARMCUU5X_ -D_RCARMCUU5X_ORDINAL=1 -D_RCARMCUU5X_CORE=CM33_RSIP -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcuu5x_gen" -I"." -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcuu5x_cfg/fsp_cfg/bsp" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcuu5x_cfg/fsp_cfg" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/src/bsp/mcu/rcarmcuu5l/rcarmcuu5l4" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/src/bsp/mcu/rcarmcuu5l" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/arm/CMSIS_6/CMSIS/Core/Include" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/src" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/inc" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/inc/api" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/inc/instances" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/fsp/src/bsp/mcu/all" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcuu5x_rsipcore/src" -I"E:/RCAR_U5L/Sample_NoRSIP_Secu/example_projects/rcarmcuu5l4/rsip_hsm_144/rsip_hsm_144_u5l_ep/e2studio/rcarmcu/board/custom" -std=c99 -Wno-stringop-overflow -Wno-format-truncation --param=min-pagesize=0 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" -x c "$<")
	@echo Building file: $< && arm-none-eabi-gcc @"$@.in"

