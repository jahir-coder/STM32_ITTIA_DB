/**
  ******************************************************************************
  * @file    ITTIA_DB_IoT_FreeRTOS/CM4/Src/main.c
  * @author  ITTIA L.L.C.
  *          This is the main program for Cortex-M4 
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2005-2023 by ITTIA L.L.C. All rights reserved.
  *
  * This software is copyrighted by and is the sole property of ITTIA
  * L.L.C.  All rights, title, ownership, or other interests in the
  * software remain the property of ITTIA L.L.C.  This software may only
  * be used in accordance with the corresponding license agreement.  Any
  * unauthorized use, duplication, transmission, distribution, or
  * disclosure of this software is expressly forbidden.
  *
  * This Copyright notice may not be removed or modified without prior
  * written consent of ITTIA L.L.C.
  *
  * ITTIA L.L.C. reserves the right to modify this software without
  * notice.
  *
  * info@ittia.com
  * http://www.ittia.com
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* Standard includes. */
#include "stdio.h"
#include "string.h"

/* ITTIA includes. */
#include "app_ittia.h"

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "message_buffer.h"
#include "MessageBufferAMP.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define HSEM_ID_0 (0U) /* HW semaphore 0*/

#define IOT_FILENAME				"MyIot.ittiadb"
#define IOT_CACHE_SIZE				(64 * 1024)
#define IOT_PAGE_SIZE				(1 * 1024)

#define DEMO_STACK_SIZE             ((8 * 1024) / sizeof( StackType_t ))

// 2022-07-15 07:00:00
#define START_TIMESTAMP 1655276400

/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/

/* Set to pdFALSE if any errors are detected.  Used to inform the check task
that something might be wrong. */
BaseType_t xDemoStatus = pdPASS;

static const int32_t IotPageSize = IOT_PAGE_SIZE;
static uint32_t IotPageCache[IOT_CACHE_SIZE / sizeof(uint32_t)];

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/
static void Error_Handler(void);
static void prvCore2Tasks( void *pvParameters );
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, uint32_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
 /*HW semaphore Clock enable*/
  __HAL_RCC_HSEM_CLK_ENABLE();
 
 /* Activate HSEM notification for Cortex-M4*/
  HAL_HSEM_ActivateNotification(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));
  
  /* 
    Domain D2 goes to STOP mode (Cortex-M4 in deep-sleep) waiting for Cortex-M7 to
    perform system initialization (system clock config, external memory configuration.. )   
  */
  HAL_PWREx_ClearPendingEvent();
  HAL_PWREx_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFE, PWR_D2_DOMAIN);

  /* Clear HSEM flag */
  __HAL_HSEM_CLEAR_FLAG(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));

 /* STM32H7xx HAL library initialization:
       - Systick timer is configured by default as source of time base, but user 
         can eventually implement his proper time base source (a general purpose 
         timer for example or other time source), keeping in mind that Time base 
         duration should be kept 1ms since PPP_TIMEOUT_VALUEs are defined and 
         handled in milliseconds basis.
       - Set NVIC Group Priority to 4
       - Low Level Initialization
     */
  HAL_Init();

  /* Initialize database library. */
  MX_ITTIA_Init();

  /* Pass the loop counter into the created task using the task's
  parameter.  The task then uses the value as an index into the
  ulCycleCounters and xDataMessageBuffers arrays. */
  xTaskCreate( prvCore2Tasks,
              "AMPCore2",
              DEMO_STACK_SIZE,
              NULL,
              tskIDLE_PRIORITY + 1,
              NULL );
   
  /* Start scheduler */
  vTaskStartScheduler();

  /* We should never get here as control is now taken by the scheduler */
  for (;;);
}

static void prvCore2Tasks( void *pvParameters )
{
  const TickType_t xDelay = pdMS_TO_TICKS( 250 );

  /* Remove warning about unused parameters. */
  ( void ) pvParameters;

  dbstatus_t Status;
  Status = db_open_iot_file_storage(IOT_FILENAME, NULL, DB_CREATE_OR_OVERWRITE, IotPageSize, IotPageCache, sizeof IotPageCache, NULL);
  if (Status != DB_NOERROR) {
    Error_Handler();
  }
  
  for( ;; )
  {
    /* Delay before repeating */
    vTaskDelay( xDelay );
  }
}

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
int _gettimeofday( struct timeval *tv, void *tzvp )
{
    tv->tv_sec = START_TIMESTAMP;
    tv->tv_usec = 0;
    return 0;
}
#endif

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
static void Error_Handler(void)
{
  /* User may add here some code to deal with this error */
  while(1)
  {
  }
}
/* configUSE_STATIC_ALLOCATION is set to 1, so the application must provide an
implementation of vApplicationGetIdleTaskMemory() to provide the memory that is
used by the Idle task. */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, uint32_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  /* If the buffers to be provided to the Idle task are declared inside this
  function then they must be declared static - otherwise they will be allocated on
  the stack and so not exists after this function exits. */
  static StaticTask_t xIdleTaskTCB;
  static uint32_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

      /* Pass out a pointer to the StaticTask_t structure in which the Idle task's
      state will be stored. */
      *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;

      /* Pass out the array that will be used as the Idle task's stack. */
      *ppxIdleTaskStackBuffer = uxIdleTaskStack;

      /* Pass out the size of the array pointed to by *ppxIdleTaskStackBuffer.
      Note that, as the array is necessarily of type StackType_t,
      configMINIMAL_STACK_SIZE is specified in words, not bytes. */
      *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}


#ifdef  USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {
  }
}
#endif

/**
  * @}
  */

/**
  * @}
  */

