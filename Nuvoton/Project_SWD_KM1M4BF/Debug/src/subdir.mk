################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
LD_SRCS += \
../src/lscript.ld 

C_SRCS += \
../src/MySWD.c \
../src/Your_Bus.c \
../src/ic_function.c 

OBJS += \
./src/MySWD.o \
./src/Your_Bus.o \
./src/ic_function.o 

C_DEPS += \
./src/MySWD.d \
./src/Your_Bus.d \
./src/ic_function.d 


# Each subdirectory must supply rules for building sources it contributes
src/%.o: ../src/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: MicroBlaze gcc compiler'
	mb-gcc -D_DEBUG -Wall -O0 -g3 -O0 -I"C:\MBZ_WorkSpace_Local\Nuvoton\Project_SWD_KM1M4BF\src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_src" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_buslayer" -c -fmessage-length=0 -MT"$@" -I"C:\GitHub_ICSupport_WorkSpace\MBZ\MBZ_Workspace\mbz_bsp_def\microblaze_mcs_0_microblaze_I\include" -mno-xl-reorder -mlittle-endian -mcpu=v10.0 -mxl-soft-mul -Wl,--no-relax -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


