################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
D:/Users/User/STMCubeIDE/Packs/ITTIA_DB/I-CUBE-ITTIADB/8.9.0/Projects/B-U585I-IOT02A/Demonstrations/ITTIA_Fx_NoR_Sensor_Fusion/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.c 

C_DEPS += \
./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.d 

OBJS += \
./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.o 


# Each subdirectory must supply rules for building sources it contributes
Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.o: D:/Users/User/STMCubeIDE/Packs/ITTIA_DB/I-CUBE-ITTIADB/8.9.0/Projects/B-U585I-IOT02A/Demonstrations/ITTIA_Fx_NoR_Sensor_Fusion/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.c Application/User/ITTIA_DB_IoT/App/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DFX_INCLUDE_USER_DEFINE_FILE -DLX_INCLUDE_USER_DEFINE_FILE -DTX_INCLUDE_USER_DEFINE_FILE -DTX_SINGLE_MODE_NON_SECURE=1 -DUSE_HAL_DRIVER -DSTM32U585xx -DOS_FILEX -DOS_THREADX -c -I../../FileX/App -I../../FileX/Target -I../../Core/Inc -I../../LevelX/App -I../../LevelX/Target -I../../AZURE_RTOS/App -I../../../../../../Drivers/STM32U5xx_HAL_Driver/Inc -I../../../../../../Drivers/STM32U5xx_HAL_Driver/Inc/Legacy -I../../../../../../Middlewares/ST/levelx/common/inc -I../../../../../../Drivers/BSP/Components/mx25lm51245g -I../../../../../../Middlewares/ST/threadx/common/inc -I../../../../../../Drivers/CMSIS/Device/ST/STM32U5xx/Include -I../../../../../../Middlewares/ST/filex/common/inc -I../../../../../../Middlewares/ST/filex/ports/generic/inc -I../../../../../../Middlewares/ST/threadx/ports/cortex_m33/gnu/inc -I../../../../../../Drivers/CMSIS/Include -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/inc/ -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/freertos -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/posix -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/threadx -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/ucos_ii -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/ucos_iii -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/vxworks -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/win32 -I../../ITTIA_DB_IoT/App -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Application-2f-User-2f-ITTIA_DB_IoT-2f-App

clean-Application-2f-User-2f-ITTIA_DB_IoT-2f-App:
	-$(RM) ./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.cyclo ./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.d ./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.o ./Application/User/ITTIA_DB_IoT/App/time_series_sensor_fusion_example.su

.PHONY: clean-Application-2f-User-2f-ITTIA_DB_IoT-2f-App

