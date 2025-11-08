################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
D:/Users/User/STMCubeIDE/Packs/ITTIA_DB/I-CUBE-ITTIADB/8.9.0/Middlewares/ST/levelx/common/drivers/lx_stm32_ospi_driver.c 

C_DEPS += \
./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.d 

OBJS += \
./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.o 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.o: D:/Users/User/STMCubeIDE/Packs/ITTIA_DB/I-CUBE-ITTIADB/8.9.0/Middlewares/ST/levelx/common/drivers/lx_stm32_ospi_driver.c Middlewares/LevelX/OctoSPI\ memory\ interface/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DFX_INCLUDE_USER_DEFINE_FILE -DLX_INCLUDE_USER_DEFINE_FILE -DTX_INCLUDE_USER_DEFINE_FILE -DTX_SINGLE_MODE_NON_SECURE=1 -DUSE_HAL_DRIVER -DSTM32U585xx -DOS_FILEX -DOS_THREADX -c -I../../FileX/App -I../../FileX/Target -I../../Core/Inc -I../../LevelX/App -I../../LevelX/Target -I../../AZURE_RTOS/App -I../../../../../../Drivers/STM32U5xx_HAL_Driver/Inc -I../../../../../../Drivers/STM32U5xx_HAL_Driver/Inc/Legacy -I../../../../../../Middlewares/ST/levelx/common/inc -I../../../../../../Drivers/BSP/Components/mx25lm51245g -I../../../../../../Middlewares/ST/threadx/common/inc -I../../../../../../Drivers/CMSIS/Device/ST/STM32U5xx/Include -I../../../../../../Middlewares/ST/filex/common/inc -I../../../../../../Middlewares/ST/filex/ports/generic/inc -I../../../../../../Middlewares/ST/threadx/ports/cortex_m33/gnu/inc -I../../../../../../Drivers/CMSIS/Include -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/inc/ -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/freertos -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/posix -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/threadx -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/ucos_ii -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/ucos_iii -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/vxworks -I../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/src/os/win32 -I../../ITTIA_DB_IoT/App -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/LevelX/OctoSPI memory interface/lx_stm32_ospi_driver.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-LevelX-2f-OctoSPI-20-memory-20-interface

clean-Middlewares-2f-LevelX-2f-OctoSPI-20-memory-20-interface:
	-$(RM) ./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.cyclo ./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.d ./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.o ./Middlewares/LevelX/OctoSPI\ memory\ interface/lx_stm32_ospi_driver.su

.PHONY: clean-Middlewares-2f-LevelX-2f-OctoSPI-20-memory-20-interface

