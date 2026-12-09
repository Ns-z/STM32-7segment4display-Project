################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/AdcTemperature.c \
../Src/ButtonController.c \
../Src/CharWriter.c \
../Src/DisplayMultiplexer.c \
../Src/SegmentController.c \
../Src/SysTickTime.c \
../Src/Syscalls.c \
../Src/UartDma.c \
../Src/WatchdogController.c \
../Src/main.c 

OBJS += \
./Src/AdcTemperature.o \
./Src/ButtonController.o \
./Src/CharWriter.o \
./Src/DisplayMultiplexer.o \
./Src/SegmentController.o \
./Src/SysTickTime.o \
./Src/Syscalls.o \
./Src/UartDma.o \
./Src/WatchdogController.o \
./Src/main.o 

C_DEPS += \
./Src/AdcTemperature.d \
./Src/ButtonController.d \
./Src/CharWriter.d \
./Src/DisplayMultiplexer.d \
./Src/SegmentController.d \
./Src/SysTickTime.d \
./Src/Syscalls.d \
./Src/UartDma.d \
./Src/WatchdogController.d \
./Src/main.d 


# Each subdirectory must supply rules for building sources it contributes
Src/%.o Src/%.su Src/%.cyclo: ../Src/%.c Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32G0 -DSTM32G031xx -DSTM32G031K8Tx -c -I../Inc -I"C:/Users/enesg/Documents/Fork/STM32-Projects/STM32-7segment4display-Project/include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Src

clean-Src:
	-$(RM) ./Src/AdcTemperature.cyclo ./Src/AdcTemperature.d ./Src/AdcTemperature.o ./Src/AdcTemperature.su ./Src/ButtonController.cyclo ./Src/ButtonController.d ./Src/ButtonController.o ./Src/ButtonController.su ./Src/CharWriter.cyclo ./Src/CharWriter.d ./Src/CharWriter.o ./Src/CharWriter.su ./Src/DisplayMultiplexer.cyclo ./Src/DisplayMultiplexer.d ./Src/DisplayMultiplexer.o ./Src/DisplayMultiplexer.su ./Src/SegmentController.cyclo ./Src/SegmentController.d ./Src/SegmentController.o ./Src/SegmentController.su ./Src/SysTickTime.cyclo ./Src/SysTickTime.d ./Src/SysTickTime.o ./Src/SysTickTime.su ./Src/Syscalls.cyclo ./Src/Syscalls.d ./Src/Syscalls.o ./Src/Syscalls.su ./Src/UartDma.cyclo ./Src/UartDma.d ./Src/UartDma.o ./Src/UartDma.su ./Src/WatchdogController.cyclo ./Src/WatchdogController.d ./Src/WatchdogController.o ./Src/WatchdogController.su ./Src/main.cyclo ./Src/main.d ./Src/main.o ./Src/main.su

.PHONY: clean-Src

