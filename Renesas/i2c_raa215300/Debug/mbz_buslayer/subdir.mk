################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/I2C.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/JTAG.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/SPI.c \
C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/SWD.c 

OBJS += \
./mbz_buslayer/I2C.o \
./mbz_buslayer/JTAG.o \
./mbz_buslayer/SPI.o \
./mbz_buslayer/SWD.o 

C_DEPS += \
./mbz_buslayer/I2C.d \
./mbz_buslayer/JTAG.d \
./mbz_buslayer/SPI.d \
./mbz_buslayer/SWD.d 


# Each subdirectory must supply rules for building sources it contributes
mbz_buslayer/I2C.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/I2C.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_buslayer/JTAG.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/JTAG.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_buslayer/SPI.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/SPI.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mbz_buslayer/SWD.o: C:/GitHub_ICSupport_WorkSpace/MBZ/MBZ_Workspace/mbz_buslayer/SWD.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -I"C:\MBZ_WorkSpace_Local\Renesas\i2c_raa215300\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -I../../MBZ_bsp_def/microblaze_mcs_0_microblaze_I/include -I"/i2c_raa215300/src" -I"/i2c_raa215300/mbz_src" -I"/i2c_raa215300/mbz_buslayer" -c -fmessage-length=0 -MT"$@" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


