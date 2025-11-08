
## ITTIA_DB_IoT_FreeRTOS Application Description

This application demonstrates ITTIA DB IoT with FreeRTOS on STM32H745I-DISCO
board. It demonstrates how to create a database to store local data.

For questions about this package, please contact ITTIA by email at:

info@ittia.com


## Configuration for ITTIA DB IoT with FreeRTOS

The example projects are configured as follows:

Defines:

- OS_FREERTOS

Include paths, relative to the package root directory:

- Middlewares/Third_Party/ITTIA_DB_IoT/inc/
- Middlewares/Third_Party/ITTIA_DB_IoT/src

Add all C and C++ source files from the following folder and its subfolders:

- Middlewares/Third_Party/ITTIA_DB_IoT/src

Add the library from the following folder that corresponds to your, operating
system, MCU core, and compiler:

- Middlewares/Third_Party/ITTIA_DB_IoT/lib

For example, to target FreeRTOS on a Cortex-M7 core with the IAR compiler, add
the library:

- Middlewares/Third_Party/ITTIA_DB_IoT/lib/libittia_db_iot_FreeRTOS_CM7_IAR.a

See the package release notes for more information about project configuration.

