
## ITTIA_Fx_uSD_Access_Control_Tables Application Description

This application demonstrates ITTIA DB IoT with Azure RTOS on STM32H747I-DISCO
board (Cortex-M7 core). It demonstrates how to process and store local data on
a FAT file system on the MicroSD flash using FileX.

For questions about this package, please contact ITTIA by email at:

info@ittia.com

For more information about ITTIA DB IoT on STM32, see the release notes for
this package.

Documentation for ITTIA DB IoT is available at:

<https://docs.ittia.com/ittia-db-iot/embedded-database-manual/>


### Expected success behavior

Information about the sensor values sampled, processed, and stored is printed
to the serial port.

### Error behaviors

On failure, the red led starts toggeling while the green led is switched off.

### Assumptions if any

None

### Known limitations

None

### Notes

None


### FileX/LevelX usage hints

  - When calling the fx_media_format() API, it is highly recommended to
    understand all the parameters used by the API to correctly generate a valid
    filesystem.


## Keywords

RTOS, ThreadX, FileX, File System, FAT32

## Hardware and Software environment

  - This application runs on STM32H747xx/STM32H757xx devices.
  - This application has been tested with STMicroelectronics STM32H747I-DISCO boards
    and can be easily tailored to any other supported device and development board.

  - This application uses USART1 to display Cortex-M7 logs, the hyperterminal configuration is as follows:
      - BaudRate = 115200 baud
      - Word Length = 8 Bits
      - Stop Bit = 1
      - Parity = None
      - Flow control = None

## How to use it?

In order to make the program work, you must do the following:

 - Open your preferred toolchain
 - For each target configuration (STM32H747_DISCO_CM7 and STM32H747_DISCO_CM4):
      - Rebuild all files
	  - Load your image into target memory.
 - After loading the two images, you have to reset the board in order to boot (Cortex-M7) and CPU2 (Cortex-M4) at once.
 - Run the application
