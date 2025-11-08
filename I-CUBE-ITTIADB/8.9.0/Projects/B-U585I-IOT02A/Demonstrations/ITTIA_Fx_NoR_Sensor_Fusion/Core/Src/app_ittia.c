/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_ittia.c
  * @author  ITTIA L.L.C.
  * @brief   ITTIA DB application implementation file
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
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "app_ittia.h"
#include "stm32u5xx.h"

/* Private includes ----------------------------------------------------------*/
#include <string.h>
/* USER CODE BEGIN Includes */
#include <stdio.h>

#include "app_threadx.h"

/* Include ITTIA DB header for table storage */
#include <ittia/db/db_iot_storage.h>
/* Include ITTIA DB header for error descriptions */
#include "dbs_error_info.h"

#include "time_series_sensor_fusion_example.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DB_EXAMPLE_PAGE_SIZE       (4 * 1024)
#define DB_EXAMPLE_CACHE_SIZE      (152 * 1024)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN TX_Pool_Buffer */
/* USER CODE END TX_Pool_Buffer */
#if defined ( __ICCARM__ )
#pragma data_alignment=4
#endif
__ALIGN_BEGIN static unsigned char db_mem_seg_buffer[DB_APP_MEM_SEG_BUFFER_SIZE] __ALIGN_END;

/* USER CODE BEGIN PV */
static db_auth_info_t db_auth_info = { DB_CIPHER_NONE, NULL, 0, NULL, NULL };

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

  /**
  * @brief  MX_ITTIA_Init
  * @param  None
  * @retval None
  */
void MX_ITTIA_Init(void)
{
  /* USER CODE BEGIN  MX_ITTIA_Init_1 */

  /* USER CODE END  MX_ITTIA_Init_1 */

  db_memory_config_t memory_config;
  db_init_t init_config;

  memset(&init_config, 0, sizeof init_config);
  init_config.mem_config = &memory_config;

  memory_config.num_segs = 0;
  memory_config.block_size = DB_APP_MEM_BLOCK_SIZE;
  memory_config.mem_flags = 0;

  /* Provide one of up to eight possible memory segments. */
  memory_config.mem_seg[memory_config.num_segs].ptr = db_mem_seg_buffer;
  memory_config.mem_seg[memory_config.num_segs].size = DB_APP_MEM_SEG_BUFFER_SIZE;
  ++memory_config.num_segs;

  /* Initialize ITTIA DB SQL library. */
  dbstatus_t status;
  status = db_init_ex(DB_API_VER, &init_config);

  if (DB_FAILED(status)) {
    /* USER CODE BEGIN  db_init_ex_Error */
    while(1)
    {
    }
    /* USER CODE END  db_init_ex_Error */
  }

  /* USER CODE BEGIN  MX_ITTIA_Init_2 */

  /* USER CODE END  MX_ITTIA_Init_2 */
}

/* USER CODE BEGIN 1 */

void ITTIA_Open_Database(void)
{
    static uint64_t page_cache[DB_EXAMPLE_CACHE_SIZE / sizeof(uint64_t )];

    printf("\nITTIA DB IoT Time Series Sensor Fusion Example\n");
    printf("==============================================\n\n");

    printf("Using %d KiB page cache with %d byte page size\n",
          (int)DB_EXAMPLE_CACHE_SIZE/1024,
          (int)DB_EXAMPLE_PAGE_SIZE);

    printf("Create database file: %s\n", "example.ittiadb");
    dbstatus_t Status;
    while (true) {
        Status = db_open_iot_file_storage(
            "example.ittiadb",      /* file_name */
            "main",                 /* alias */
            DB_CREATE_OR_OVERWRITE, /* flags */
            DB_EXAMPLE_PAGE_SIZE,   /* page_size */
            page_cache,             /* storage_cache_segment */
            sizeof page_cache,      /* storage_cache_size */
            &db_auth_info           /* auth_info */
            );

        if (Status != DB_ESTATE) {
            break;
        }

        /* FileX media is not ready. */
        printf("Waiting for storage media...\n");
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND * 1u);

        /* Repeat until another thread calls db_set_filex_media(). */
    }

    if (DB_SUCCESS(Status)) {
        ULONG start_tick = tx_time_get();
        run_ittia_example();
        ULONG end_tick = tx_time_get();

        double elapsed_seconds = end_tick - start_tick;
        elapsed_seconds /= TX_TIMER_TICKS_PER_SECOND;
        printf("Time elapsed: seconds, %g\n", elapsed_seconds);

        Status = db_close_storage("example.ittiadb");
        if (DB_SUCCESS(Status)) {
            printf("Database file closed\n");
        }
        else {
            fprintf(stderr,
                "Failed to close database file: %s\n",
                dbs_get_error_info(Status).description);
        }
    }

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Database initialization error: %s\n",
            dbs_get_error_info(Status).description);
    }
}

void App_Set_DB_Crypt(void * hcryp)
{
	db_auth_info.cipher_type = DB_CIPHER_HARDWARE_AES_CTR;
	db_auth_info.cipher_data = hcryp;
	db_auth_info.cipher_data_size = sizeof(CRYP_HandleTypeDef);
}

/* USER CODE END 1 */
