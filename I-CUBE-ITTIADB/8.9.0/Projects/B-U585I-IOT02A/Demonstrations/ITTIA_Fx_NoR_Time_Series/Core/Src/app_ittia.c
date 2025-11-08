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

/* Include ITTIA DB header for table storage */
#include <ittia/db/db_iot_storage.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define kMaxReadCount 100

#define DB_EXAMPLE_PAGE_SIZE       (4 * 1024)
#define DB_EXAMPLE_CACHE_SIZE      (80 * 1024)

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
    dbstatus_t status;
    static uint64_t page_cache[DB_EXAMPLE_CACHE_SIZE / sizeof(uint64_t )];

    printf("\nITTIA DB IoT Time Series Example\n");
    printf("================================\n\n");

    printf("Using %d KiB page cache with %d byte page size\n",
          (int)DB_EXAMPLE_CACHE_SIZE/1024,
          (int)DB_EXAMPLE_PAGE_SIZE);

    /* Create or open a database stored as file */
    status = db_open_iot_file_storage(
        "example.ittiadb", /* file_name */
        "main",            /* alias */
        DB_OPEN_OR_CREATE, /* flags */
        DB_DEF_PAGE_SIZE,  /* page_size */
        page_cache,        /* storage_cache_segment */
        sizeof page_cache, /* storage_cache_size */
        &db_auth_info);    /* auth_info */

    /* Connect to the database */
    db_t db_conn = NULL;
    status = db_connect(&db_conn, "main", NULL, NULL, NULL);

    /* Open a time series entity by name */
    db_time_series_t series = NULL;
    status = db_open_time_series(&series, db_conn, "temperature", DB_COLTYPE_FLOAT32);

    /* Assign the initial timestamp to a specific date and time */
    static const db_timestamp_t kStartTime = { { { 2020, 12, 1 }, { 0, 1, 0 } }, 0 };
    db_timestamp_usec_t sample_time_usec;
    db_timestamp_to_usec(&sample_time_usec, &kStartTime);

    /* Ingest time series into storage */
    db_float32_t value = 123.4;
    for(int i = 0; i < kMaxReadCount*10; i++){
        status = db_time_series_put_float32(series, sample_time_usec++, value++);
    }

    /* Define a start(optional) and stop time(optional) for a time-series query */
    dbstatus_t value_count;
    static const db_timestamp_t kStopTime = { { { 2020, 12, 1 }, { 0, 2, 0 } }, 0 };
    db_timestamp_usec_t begin_time, end_time;
    db_timestamp_to_usec(&begin_time, &kStartTime);
    db_timestamp_to_usec(&end_time, &kStopTime);

    /* Query a time series */
    do {
        db_timestamp_usec_t timestamp_array[kMaxReadCount];
        db_float32_t value_array[kMaxReadCount];
        db_timestamp_usec_t next_begin_time;
        value_count = db_query_time_series_range_float32(series, begin_time, end_time,
                            timestamp_array, value_array, kMaxReadCount, &next_begin_time);
        for (int i = 0; i < value_count; ++i) {
            db_timestamp_t timestamp;
            db_timestamp_from_usec(&timestamp, timestamp_array[i]);
            printf(
                "temperature: \t"
                "Timestamp: %d-%02u-%02u %02d:%02u:%02u.%06u\t"
                "Value: %g\n",
                (int)timestamp.datetime.date.year,
                (unsigned)timestamp.datetime.date.month,
                (unsigned)timestamp.datetime.date.day,
                (unsigned)timestamp.datetime.time.hour,
                (unsigned)timestamp.datetime.time.minute,
                (unsigned)timestamp.datetime.time.second,
                (unsigned)timestamp.microsec,
                value_array[i]);
        }
        begin_time = next_begin_time;
    } while (value_count == kMaxReadCount);

    /* Clean up database resources */
    (void)db_close_time_series(series);
    (void)db_disconnect(db_conn);
    (void)db_close_storage("example.ittiadb");
}

void App_Set_DB_Crypt(void * hcryp)
{
	db_auth_info.cipher_type = DB_CIPHER_HARDWARE_AES_CTR;
	db_auth_info.cipher_data = hcryp;
	db_auth_info.cipher_data_size = sizeof(CRYP_HandleTypeDef);
}

/* USER CODE END 1 */
