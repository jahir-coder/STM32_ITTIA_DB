
## ITTIA_DB_IoT_FreeRTOS_FatFs Application Description

This application demonstrates ITTIA DB IoT with FreeRTOS on STM32H747I-DISCO
board (Cortex-M7 core). It demonstrates how to process and store local data on
a FAT file system on the MicroSD flash using FatFs.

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

### FatFs usage hints

The FatFs file system cannot be accessed until the FreeRTOS kernel is started.
In this example, mounting the file system is deferred until first access.

## Keywords

RTOS, FreeRTOS, FatFS, File System, FAT32, Database, ITTIA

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


## How the Example Project was Created

The following steps describe how to create a new project based on the
ITTIA_DB_IoT_FreeRTOS_FatFs project:

 1. In the STM32CubeIDE *File* menu, choose *New* then *STM32 Project From
    Existing STM32CubeMX Configuration File (.ioc)*.

    - Press *Browse...* and select `ITTIA_DB_IoT_FreeRTOS_FatFs.ioc`.
    - Set *Targeted Language* to *C++*.
    - Press *Finish*.

 2. Copy ITTIA example headers into the `CM7/Core/Inc` folder.

    Copy ITTIA example sources into the `CM7/ITTIA_DB_IoT/App` folder.

 3. Edit `CM7/Core/Src/main.c`.

    After `USER CODE BEGIN Includes`, add:
        
        #include "app_ittia.h"
        #include "ittia_example_task.h"
        #include "time_series_downsample_example.h"

    After `USER CODE BEGIN 2`, add:

        MX_ITTIA_Init();

    After `USER CODE BEGIN PFP`, add:

        #if defined ( __GNUC__) && !defined(__clang__)
        #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
        #else
        #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
        #endif

    After `USER CODE BEGIN 4`, add:

        PUTCHAR_PROTOTYPE
        {
          HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
          return ch;
        }


 4. Edit `CM7/Core/Src/stm32h7xx_it.c`.

    After `USER CODE BEGIN TIM6_DAC_IRQn 0`, add:

        HAL_TIM_IRQHandler(&htim6);

 5. Edit `CM7/FATFS/App/fatfs.c`.

    After `USER CODE BEGIN Init`, add:

        if (retSD == 0) {
          BSP_SD_Init();
      
          if(BSP_SD_IsDetected())
          {
            f_mount(&SDFatFS, (TCHAR const*)SDPath, 0);
          }
        }

 6. In the STM32CubeIDE *Project Explorer*, select the
    *ITTIA_DB_IoT_FreeRTOS_FatFs_CM7* project, then choose *Properties* from
    the *Project* menu.

    - Expand *C/C++ Build*, then choose *Settings*.
    - Select *[All configurations]* from the *Configuration* drop-down list.
    - In the *Tool Settings* tab, choose *MCU Settings*.
    - Check *Use float with printf from newlib-nano*.
    - Press the *Apply and Close* button.

 7. In the STM32CubeIDE *Project Explorer*, select the
    *ITTIA_DB_IoT_FreeRTOS_FatFs_CM7* project, then choose *Properties* from
    the *Project* menu.

    - Expand *C/C++ General*, then choose *Paths and Symbols*.
    - Select *[All configurations]* from the *Configuration* drop-down list.
    - In the *Symbols* tab, choose the *GNU C* language.
    - Press the *Add...* button.
    - Enter the name `HAVE_FATFS_FILE` and press *OK*.
    - Press the *Apply and Close* button.

To run the Industrial Drills example:

 1. Edit `CM7/Core/Src/main.c`.

    After `USER CODE BEGIN Includes`, add:
        
        #include "ittia_example_task.h"

    After `USER CODE BEGIN RTOS_THREADS`, add:

        /* Run ITTIA DB IoT Industrial Drills example.
         *
         * Use with the following ITTIA_DB_IoT_FreeRTOS_FatFs.ioc settings:
         * - FreeRTOS TOTAL_HEAP_SIZE:     16152
         * - ITTIA DB Memory Segment Size: (315 * 1024)
         */
      
        BaseType_t xResult;
      
        xResult = xTaskCreate( IttiaExampleTask, "Example", 2048, NULL, 5, NULL );
        configASSERT( xResult == pdTRUE );

To run the Time Series Downsample example:

 1. Edit `CM7/Core/Src/main.c`.

    After `USER CODE BEGIN Includes`, add:
        
        #include "time_series_downsample_example.h"

    After `USER CODE BEGIN RTOS_THREADS`, add:

        /* Run ITTIA DB Stream to Time Series example
         *
         * Use with the following ITTIA_DB_IoT_FreeRTOS_FatFs.ioc settings:
         * - FreeRTOS TOTAL_HEAP_SIZE:     32536
         * - ITTIA DB Memory Segment Size: (64 * 1024)
         */
      
        BaseType_t xResult;
      
        PrepareEnvironment();
      
        xResult = xTaskCreate( StreamWriterATask, "EnvSense0", 2048, NULL, 5, NULL );
        configASSERT( xResult == pdTRUE );
      
        xResult = xTaskCreate( StreamWriterBTask, "EnvSense1", 2048, NULL, 5, NULL );
        configASSERT( xResult == pdTRUE );
      
        xResult = xTaskCreate( DbReaderTask, "DbReader", 2048, NULL, 5, NULL );
        configASSERT( xResult == pdTRUE );

