################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include Middlewares/ThreadX/Core/subdir.mk
-include Middlewares/LevelX/OctoSPI\ memory\ interface/subdir.mk
-include Middlewares/LevelX/NOR\ Flash\ Support/subdir.mk
-include Middlewares/ITTIA_DB_IoT/Database/ITTIA_DB_IoT/ThreadX\ Support/subdir.mk
-include Middlewares/ITTIA_DB_IoT/Database/ITTIA_DB_IoT/Core/subdir.mk
-include Middlewares/FileX/LevelX\ NOR\ interface/subdir.mk
-include Middlewares/FileX/Core/subdir.mk
-include Drivers/STM32U5xx_HAL_Driver/subdir.mk
-include Drivers/CMSIS/subdir.mk
-include Drivers/BSP/Components/subdir.mk
-include Application/User/Startup/subdir.mk
-include Application/User/LevelX/Target/subdir.mk
-include Application/User/ITTIA_DB_IoT/Target/subdir.mk
-include Application/User/ITTIA_DB_IoT/App/subdir.mk
-include Application/User/FileX/App/subdir.mk
-include Application/User/Core/subdir.mk
-include Application/User/AZURE_RTOS/App/subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(CC_DEPS)),)
-include $(CC_DEPS)
endif
ifneq ($(strip $(C++_DEPS)),)
-include $(C++_DEPS)
endif
ifneq ($(strip $(CCM_DEPS)),)
-include $(CCM_DEPS)
endif
ifneq ($(strip $(C_UPPER_DEPS)),)
-include $(C_UPPER_DEPS)
endif
ifneq ($(strip $(CXX_DEPS)),)
-include $(CXX_DEPS)
endif
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(CXXM_DEPS)),)
-include $(CXXM_DEPS)
endif
ifneq ($(strip $(C++M_DEPS)),)
-include $(C++M_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
ifneq ($(strip $(CPP_DEPS)),)
-include $(CPP_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := ITTIA_Fx_NoR_Sensor_Fusion
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
EXECUTABLES += \
ITTIA_Fx_NoR_Sensor_Fusion.elf \

MAP_FILES += \
ITTIA_Fx_NoR_Sensor_Fusion.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
ITTIA_Fx_NoR_Sensor_Fusion.list \


# All Target
all: main-build

# Main-build Target
main-build: ITTIA_Fx_NoR_Sensor_Fusion.elf secondary-outputs

# Tool invocations
ITTIA_Fx_NoR_Sensor_Fusion.elf ITTIA_Fx_NoR_Sensor_Fusion.map: $(OBJS) $(USER_OBJS) D:\Users\User\STMCubeIDE\Packs\ITTIA_DB\I-CUBE-ITTIADB\8.9.0\Projects\B-U585I-IOT02A\Demonstrations\ITTIA_Fx_NoR_Sensor_Fusion\STM32CubeIDE\STM32U585AIIXQ_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-g++ -o "ITTIA_Fx_NoR_Sensor_Fusion.elf" @"objects.list" $(USER_OBJS) -Wl,--start-group $(LIBS) -Wl,--end-group -mcpu=cortex-m33 -T"D:\Users\User\STMCubeIDE\Packs\ITTIA_DB\I-CUBE-ITTIADB\8.9.0\Projects\B-U585I-IOT02A\Demonstrations\ITTIA_Fx_NoR_Sensor_Fusion\STM32CubeIDE\STM32U585AIIXQ_FLASH.ld" -Wl,-Map="ITTIA_Fx_NoR_Sensor_Fusion.map" -Wl,--gc-sections -static -L../../../../../../Middlewares/Third_Party/ITTIA_DB_IoT/lib --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -u _printf_float -Wl,--start-group -lc -lm -lstdc++ -lsupc++ -Wl,--end-group
	@echo 'Finished building target: $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo 'Finished building: $@'
	@echo ' '

ITTIA_Fx_NoR_Sensor_Fusion.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "ITTIA_Fx_NoR_Sensor_Fusion.list"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) ITTIA_Fx_NoR_Sensor_Fusion.elf ITTIA_Fx_NoR_Sensor_Fusion.list ITTIA_Fx_NoR_Sensor_Fusion.map default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
