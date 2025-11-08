
## ITTIA_DB_IoT_Fx_SD Application Description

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

In this package, the following patch was applied to
`Middlewares/ST/filex/common/drivers/fx_stm32_sd_driver.c` from the
X-CUBE-AZRTOS-H7 package version 3.1.0:

```
@@ -75,7 +75,10 @@ VOID  fx_stm32_sd_driver(FX_MEDIA *media_ptr)
     }
   }
 
-#if (FX_STM32_SD_DMA_API == 1)
+#if 1
+  // ITTIA workaround for CPU cache invalidation bug
+  unaligned_buffer = 1;
+#elif (FX_STM32_SD_DMA_API == 1)
   /* the SD DMA requires a 4-byte aligned buffers */
   unaligned_buffer = (UINT)(media_ptr->fx_media_driver_buffer) & 0x3;
 #else
```

If the above patch is not applied, unexpected behavior can occur in the
database library.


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
