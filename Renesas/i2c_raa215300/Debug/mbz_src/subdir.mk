################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/MicroBlazeCore.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/dbg.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/main.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/platform.c 

OBJS += \
./mbz_src/MicroBlazeCore.o \
./mbz_src/dbg.o \
./mbz_src/main.o \
./mbz_src/platform.o 

C_DEPS += \
./mbz_src/MicroBlazeCore.d \
./mbz_src/dbg.d \
./mbz_src/main.d \
./mbz_src/platform.d 


# Each subdirectory must supply rules for building sources it contributes
mbz_src/MicroBlazeCore.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/MicroBlazeCore.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_src/dbg.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/dbg.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_src/main.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/main.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_src/platform.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_src/platform.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


