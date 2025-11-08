/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_threadx.c
  * @author  ITTIA
  * @brief   Example ITTIA DB IoT application
  ******************************************************************************
  */
/**************************************************************************/
/*                                                                        */
/*      Copyright (c) 2005-2023 by ITTIA L.L.C. All rights reserved.      */
/*                                                                        */
/*  This software is copyrighted by and is the sole property of ITTIA     */
/*  L.L.C.  All rights, title, ownership, or other interests in the       */
/*  software remain the property of ITTIA L.L.C.  This software may only  */
/*  be used in accordance with the corresponding license agreement.  Any  */
/*  unauthorized use, duplication, transmission, distribution, or         */
/*  disclosure of this software is expressly forbidden.                   */
/*                                                                        */
/*  This Copyright notice may not be removed or modified without prior    */
/*  written consent of ITTIA L.L.C.                                       */
/*                                                                        */
/*  ITTIA L.L.C. reserves the right to modify this software without       */
/*  notice.                                                               */
/*                                                                        */
/*  info@ittia.com                                                        */
/*  https://www.ittia.com                                                 */
/*                                                                        */
/*                                                                        */
/**************************************************************************/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_threadx.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_threadx.h"
#include "main.h"
#include "stm32u5xx_hal_cryp.h"
#include <stdio.h>
#include <time.h>

/* Include ITTIA DB header for table storage */
#include "ittia/db/db_iot_storage.h"

#include "dbs_error_info.h"


int run_ittia_example(db_t db);


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */


/* Priorities at which the tasks are created. */
#define EXAMPLE_TASK_PRIORITY   1

#define DEMO_STACK_SIZE         (8 * 1024)
#define kPageSize               (4 * 1024)
#define kCacheSize              (160 * 1024)

// 2022-07-15 07:00:00
#define START_TIMESTAMP         1655276400

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

TX_THREAD thread_Example;

static db_auth_info_t db_auth_info = { DB_CIPHER_NONE, NULL, 0, NULL, NULL };

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

static void ExampleTask(ULONG pParameters);

/* USER CODE END PFP */

/**
  * @brief  Application ThreadX Initialization.
  * @param memory_ptr: memory pointer
  * @retval int
  */
UINT App_ThreadX_Init(VOID *memory_ptr)
{
  UINT ret = TX_SUCCESS;
  /* USER CODE BEGIN App_ThreadX_MEM_POOL */

  TX_BYTE_POOL *byte_pool = (TX_BYTE_POOL*)memory_ptr;

  /* USER CODE END App_ThreadX_MEM_POOL */
  /* USER CODE BEGIN App_ThreadX_Init */
  CHAR * pointer = TX_NULL;

  /* Allocate the stack for a thread. */
  ret = tx_byte_allocate(byte_pool, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS)
  {
      Error_Handler();
  }

  /* For data stream writers... */
  ret = tx_thread_create(&thread_Example, "Example", ExampleTask, 0,
          pointer, DEMO_STACK_SIZE,
          EXAMPLE_TASK_PRIORITY, EXAMPLE_TASK_PRIORITY,
          TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS)
  {
      Error_Handler();
  }

  /* USER CODE END App_ThreadX_Init */

  return ret;
}

  /**
  * @brief  MX_ThreadX_Init
  * @param  None
  * @retval None
  */
void MX_ThreadX_Init(void)
{
  /* USER CODE BEGIN  Before_Kernel_Start */

  /* USER CODE END  Before_Kernel_Start */

  tx_kernel_enter();

  /* USER CODE BEGIN  Kernel_Start_Error */

  /* USER CODE END  Kernel_Start_Error */
}

/* USER CODE BEGIN 1 */

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
int _gettimeofday( struct timeval *tv, void *tzvp )
{
  ULONG tx_ticks = tx_time_get();

  tv->tv_sec = START_TIMESTAMP + tx_ticks / TX_TIMER_TICKS_PER_SECOND;
  tv->tv_usec = (tx_ticks % TX_TIMER_TICKS_PER_SECOND) * (TX_TIMER_TICKS_PER_SECOND / 1000000ull);
  return 0;
}
#endif

static void ExampleTask(ULONG pParameters)
{
  static uint64_t page_cache[kCacheSize / sizeof(uint64_t )];

  printf("\nITTIA DB IoT Example\n");
  printf("====================\n\n");

  printf("Using %d KiB page cache with %d byte page size\n",
        (int)kCacheSize/1024,
        (int)kPageSize);

  static const uint32_t file_mode = DB_CREATE_OR_OVERWRITE;

  const char * dbfile = "example.ittiadb";

  printf("Create IoT file storage:\n");
  /*
   * Create an IoT database file in which to capture calculation results.
   * Other tasks will read from the time series entities created here.
   */
  dbstatus_t Status;
  while (true) {
    Status = db_open_iot_file_storage(dbfile, NULL, file_mode, kPageSize, page_cache, sizeof page_cache, &db_auth_info);

    if (Status != DB_ESTATE) {
      break;
    }

    /* FileX media is not ready. */
    printf("Waiting for storage media...\n");
    tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND * 1u);

    /* Repeat until another thread calls db_set_filex_media(). */
  }

  if (DB_SUCCESS(Status)) {
    db_t db;
    Status = db_connect(&db, dbfile, NULL, NULL, NULL);

    if (DB_SUCCESS(Status)) {
      run_ittia_example(db);

      printf("Closing database storage\n");

      // Release database handle and finalize transactions
      db_disconnect(db);
    }
    db_close_storage(dbfile);
  }

  if (DB_FAILED(Status)) {
	printf("Database initialization error: %s\n", dbs_get_error_info(Status).description);
  }

  if (DB_FAILED(db_done_ex(NULL))) {
    printf("Failed in db_done_ex\n");
  }
  else {
	  printf("End of example\n");
  }
}


void App_Set_DB_Crypt(void * hcryp)
{
	db_auth_info.cipher_type = DB_CIPHER_HARDWARE_AES_CTR;
	db_auth_info.cipher_data = hcryp;
	db_auth_info.cipher_data_size = sizeof(CRYP_HandleTypeDef);
}

/* USER CODE END 1 */
