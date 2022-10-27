################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
LD_SRCS += \
../src/lscript.ld 

C_SRCS += \
../src/ic_function.c \
../src/operation.c 

OBJS += \
./src/ic_function.o \
./src/operation.o 

C_DEPS += \
./src/ic_function.d \
./src/operation.d 


# Each subdirectory must supply rules for building sources it contributes
src/%.o: ../src/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


