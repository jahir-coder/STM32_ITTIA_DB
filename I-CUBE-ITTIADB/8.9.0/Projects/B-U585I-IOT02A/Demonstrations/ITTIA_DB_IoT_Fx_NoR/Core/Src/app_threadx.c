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
#include "main.h"
#include "stm32u5xx_hal_cryp.h"
#include <stdio.h>
#include <time.h>

/* Include ITTIA DB header for real-time stream processing */
#include "ittia/db/db_stream.h"
/* Include ITTIA DB header for table storage */
#include "ittia/db/db_iot_storage.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/*
 * Useful structures for queue exchanges...
 */
typedef enum {
	SOURCE_ID_1 = 1,
	SOURCE_ID_2,
	SOURCE_ID_MAX
} SOURCE_ID_ENUM;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Priorities at which the tasks are created. */
#define STREAM_WRITER_TASK_PRIORITY		1
#define	DB_WRITER_TASK_PRIORITY			1
#define DB_READER_TASK_PRIORITY		    1
#define DB_UPDATER_TASK_PRIORITY		1
/*-----------------------------------------------------------*/

#define     DEMO_STACK_SIZE         (8 * 1024)

/* Some delays and other defines (in ms)... */
#define DELAY_REMOVAL               17300
#define DELAY_2000_MS               2000
#define DELAY_1000_MS               1000
#define DELAY_500_MS                500
#define DELAY_10_MS                 10

#define DATE_FMT_SIZE               30

#define INFO_FIELD_SIZE             17
#define INFO_STREAM_WRITERA         "[Sensor A]       "
#define INFO_STREAM_WRITERB         "[Sensor B]       "
#define INFO_STREAM_WRITER_EITHER   "[Aggr. Results]  "
#define INFO_DB_READER              "[DB IoT Reader]  "
/*-----------------------------------------------------------*/


/*
 * Specific defines and variables for this example
 * (data stream)
 */
#define STREAM_BUFFER_SIZE          (10 * 1024)


 /* The data streams are composed of 2 fields :
    - Source identifier (UINT64),
    - Source data value (FLOAT32).
    2 devices max*/
#define SOURCE_ID                   0
#define SOURCE_VALUE                1

/*
 * Specific defines and variables for this example
 * (ITTIA Databases)
 */
#define IOT_FILENAME				"MyIot.ittiadb"
#define IOT_CACHE_SIZE				(160 * 1024)
#define IOT_PAGE_SIZE				(4 * 1024)

#define SOURCE1_SERIE_NAME			"SOURCE_1"
#define SOURCE2_SERIE_NAME			"SOURCE_2"

#define MAX_ITEMS_SIZE				50

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
TX_THREAD               thread_StreamWriterA;
TX_THREAD               thread_StreamWriterB;
TX_THREAD               thread_DbWriter;
TX_THREAD               thread_DbReader;
TX_THREAD               thread_DbUpdater;

TX_SEMAPHORE StreamWriterASem;
TX_SEMAPHORE StreamWriterBSem;

TX_SEMAPHORE DbReaderSem;
TX_MUTEX StreamWriterMutex;

static const db_fielddef_t StreamFields[] = {
    { SOURCE_ID,    "source_id",    DB_COLTYPE_UINT64,    0, 0, DB_NOT_NULL, NULL, 0 },
    { SOURCE_VALUE, "source_value", DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 }
};
static size_t StreamFieldsNumber = DB_ARRAY_DIM(StreamFields);
static uint32_t StreamBuffer[STREAM_BUFFER_SIZE];

static db_auth_info_t db_auth_info = { DB_CIPHER_NONE, NULL, 0, NULL, NULL };
/*-----------------------------------------------------------*/

/* Global stream information */
static db_stream_node_t StreamInputNode;

static db_timestamp_t StartTime = { { { 2022, 04, 04}, { 0, 0, 0 } }, 0 };
// 2022-07-15 07:00:00
#define START_TIMESTAMP 1655276400
/*-----------------------------------------------------------*/

static const int32_t IotPageSize = IOT_PAGE_SIZE;
static uint32_t IotPageCache[IOT_CACHE_SIZE / sizeof(uint32_t)];


db_time_series_t Source1Serie;
db_time_series_t Source2Serie;


enum {
	OUT_SENSOR_ID,
	OUT_SAMPLE_TIME,
	OUT_SAMPLE_VALUE,
	OUT_SAMPLE_COUNT,
	OUT_SOURCE_VALUE
};

// List of output fields for the Aggregate node
db_aggregate_field_t aggr_fields[] = {
    // Group by Sensor ID
    { SOURCE_ID,    DB_AGGREGATE_GROUP_BY,      "sensor_id" },
    // Record the timestamp at the end of each tumbling window
    { -1,           DB_AGGREGATE_END_TIMESTAMP, "sample_time" },
    // Calculate the average value over the current time window
    { SOURCE_VALUE, DB_AGGREGATE_AVERAGE,       "sample_value" },
    // Count the number of values used to compute the average (optional)
    { SOURCE_VALUE, DB_AGGREGATE_COUNT,         "sample_count" },
    // Sum the values used to compute the average (optional)
    { SOURCE_VALUE, DB_AGGREGATE_SUM,           "sample_sum" },
};


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
static void PrepareEnvironment(void);

static void StreamWriterATask(ULONG pParameters);
static void StreamWriterBTask(ULONG pParameters);

static void DbWriterCallback(db_stream_node_t StreamNode, void* Arg);

static void DbReaderTask(ULONG pParameters);

static void WaitForMs(uint32_t NbMs);
static void FormatTimestamp(db_timestamp_usec_t DataTime, char* pFmtArea);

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
  /* USER CODE END App_ThreadX_MEM_POOL */
  /* USER CODE BEGIN App_ThreadX_Init */
    VOID * pointer = TX_NULL;

    printf("\nDownsample into Time Series Example\n");
    printf("===================================\n\n");

    /* Prepare needed environment */
    PrepareEnvironment();

    /* Allocate the stack for a thread. */
    ret = tx_byte_allocate(memory_ptr, &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    if (ret != TX_SUCCESS)
    {
        Error_Handler();
    }

    /* For data stream writers... */
    ret = tx_thread_create(&thread_StreamWriterA, "StreamWriterA", StreamWriterATask, 0,
            pointer, DEMO_STACK_SIZE,
            STREAM_WRITER_TASK_PRIORITY, STREAM_WRITER_TASK_PRIORITY,
            TX_NO_TIME_SLICE, TX_AUTO_START);
    if (ret != TX_SUCCESS)
    {
        Error_Handler();
    }

    /* Allocate the stack for a thread. */
    ret = tx_byte_allocate(memory_ptr, &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    if (ret != TX_SUCCESS)
    {
        Error_Handler();
    }

    /* For data stream writers... */
    ret = tx_thread_create(&thread_StreamWriterB, "StreamWriterB", StreamWriterBTask, 0,
            pointer, DEMO_STACK_SIZE,
            STREAM_WRITER_TASK_PRIORITY, STREAM_WRITER_TASK_PRIORITY,
            TX_NO_TIME_SLICE, TX_AUTO_START);
    if (ret != TX_SUCCESS)
    {
        Error_Handler();
    }

    /* Allocate the stack for a thread. */
    ret = tx_byte_allocate(memory_ptr, &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    if (ret != TX_SUCCESS)
    {
        Error_Handler();
    }

    /* For IoT database accesses... */
    ret = tx_thread_create(&thread_DbReader, "DbReader", DbReaderTask, 0,
            pointer, DEMO_STACK_SIZE,
            DB_READER_TASK_PRIORITY, DB_READER_TASK_PRIORITY,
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

static void PrepareEnvironment(void)
{
	UINT ret;
	/* Create required semaphores for data stream... */
	ret = tx_semaphore_create(&StreamWriterASem, "StreamWriterASem", 0);
	if (ret != TX_SUCCESS)
	{
		printf("Error creating semaphore between Database Writer and Stream Writer A\n");
		Error_Handler();
	}
	ret = tx_semaphore_create(&StreamWriterBSem, "StreamWriterBSem", 0);
	if (ret != TX_SUCCESS)
	{
		printf("Error creating semaphore between Database Writer and Stream Writer B\n");
		Error_Handler();
	}

	/* Create required semaphores for database accesses... */
	ret = tx_mutex_create(&StreamWriterMutex, "StreamWriterMutex", TX_NO_INHERIT);
	if (ret != TX_SUCCESS)
	{
		printf("Error creating semaphore between Stream Writers and Database Writer\n");
		Error_Handler();
	}
	ret = tx_semaphore_create(&DbReaderSem, "DbReaderSem", 0);
	if (ret != TX_SUCCESS)
	{
		printf("Error creating semaphore between Database Writer and Database Reader\n");
		Error_Handler();
	}

	return;
}



static void StreamWriterATask(ULONG pParameters)
{
    static const char* INFO_TAG = INFO_STREAM_WRITERA;

    uint64_t SourceId = SOURCE_ID_1;
    db_float32_t InfoValue = 1000.00;
    dbstatus_t Status;
    db_stream_graph_t Stream;

    db_t DbHandleWriter;

    /* Create the empty data stream.
       This task is considered as the master for this creation. */
    Status = db_stream_create_graph(&Stream, StreamBuffer, sizeof StreamBuffer);
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating data stream : %d\n",
                    INFO_FIELD_SIZE, INFO_TAG, Status);
        Error_Handler();
    }
    printf("%-*s -> Empty data stream created\n",
                INFO_FIELD_SIZE, INFO_TAG);

    /*
     * Create a real-time input stream with two fields: SENSOR_ID and SENSOR_VALUE.
     * Input will be timestamped by the system clock at time of ingestion.
     * Since no key field is specified, ingested value will never be overwritten before analysis.
     */

    /* Now, create the input node */
    Status = db_stream_create_row_input(&StreamInputNode, Stream, StreamFields, StreamFieldsNumber, -1, -1);
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating stream Input node : %d\n",
                    INFO_FIELD_SIZE, INFO_TAG, Status);
        Error_Handler();
    }
    printf("%-*s -> Data stream Input Node created\n",
                INFO_FIELD_SIZE, INFO_TAG);

    db_stream_node_t StreamWindowNode;
    db_stream_node_t StreamAggregateNode;
    db_stream_node_t StreamOutputNode;

    /*
     * Create a time window node with tumbling output: the most recent 1 second of data
     * is refreshed every 1 second.
     */

    static const db_interval_t window_usec = 1000 * 1000;

    Status = db_stream_create_time_interval_window(
        &StreamWindowNode,
        StreamInputNode,
        window_usec,
        window_usec,
        1000);
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating stream Window node : %d\n",
            INFO_FIELD_SIZE, INFO_TAG, Status);
        Error_Handler();
    }
    printf("%-*s -> Data stream Window node created\n",
        INFO_FIELD_SIZE, INFO_TAG);

    /*
     * Create an aggregate node that calculates a running average for each sensor ID.
     * Averages are recalculated each time the tumbling window refreshes, which is once
     * per second per sensor ID in this example.
     *
     * Count and sum aggregates are also calculated for more verbose output. These could
     * be omitted to reduce the storage overhead.
     */

    Status = db_stream_create_aggregates(
        &StreamAggregateNode,
        StreamWindowNode,
        aggr_fields,
        DB_ARRAY_DIM(aggr_fields));
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating stream Aggregate node : %d\n",
            INFO_FIELD_SIZE, INFO_TAG, Status);
        Error_Handler();
    }
    printf("%-*s -> Data stream Aggregate node created\n",
        INFO_FIELD_SIZE, INFO_TAG);

    /*
     * Create an IoT database file in which to capture calculation results.
     * Other tasks will read from the time series entities created here.
     */
	while (true) {
		Status = db_open_iot_file_storage(IOT_FILENAME, NULL, DB_CREATE_OR_OVERWRITE, IotPageSize, IotPageCache, sizeof IotPageCache, &db_auth_info);
		if (Status != DB_ESTATE) {
			break;
		}

		/* FileX media is not ready. */
		tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND * 1u);

		/* Repeat until another thread calls db_set_filex_media(). */
	}

	if (Status != DB_NOERROR) {
		printf("%-*s -> Error creating file for IoT database [%s] : %d\n",
					INFO_FIELD_SIZE, INFO_TAG, IOT_FILENAME, Status);
		Error_Handler();
	}
	printf("%-*s -> IOT Database file [%s] created\n",
				INFO_FIELD_SIZE, INFO_TAG, IOT_FILENAME);

	/* Connect to database for this task */
	Status = db_connect(&DbHandleWriter, IOT_FILENAME, NULL, NULL, NULL);
	if (Status != DB_NOERROR) {
		printf("%-*s -> Error connecting to the IoT database [%s] : %d\n",
					INFO_FIELD_SIZE, INFO_TAG, IOT_FILENAME, Status);
		Error_Handler();
	}
	printf("%-*s -> Connected to the IoT Database [%s]\n",
				INFO_FIELD_SIZE, INFO_TAG, IOT_FILENAME);

	/* Open a serie handle for Source 1 */
	Status = db_open_time_series(&Source1Serie, DbHandleWriter, SOURCE1_SERIE_NAME, DB_COLTYPE_FLOAT32);
	if (Status != DB_NOERROR) {
		printf("%-*s -> Error creating time series for Source 1 : %d\n",
					INFO_FIELD_SIZE, INFO_TAG, Status);
		Error_Handler();
	}
	printf("%-*s -> Time series for Source 1 created\n",
				INFO_FIELD_SIZE, INFO_TAG);

	/* And another one for Source 2 */
	Status = db_open_time_series(&Source2Serie, DbHandleWriter, SOURCE2_SERIE_NAME, DB_COLTYPE_FLOAT32);
	if (Status != DB_NOERROR) {
		printf("%-*s -> Error creating time series for Source 2 : %d\n",
			INFO_FIELD_SIZE, INFO_TAG, Status);
		Error_Handler();
	}
	printf("%-*s -> Time series for Source 2 created\n",
		INFO_FIELD_SIZE, INFO_TAG);


	/* Create the Output node */
	Status = db_stream_create_row_output(&StreamOutputNode, StreamAggregateNode, &DbWriterCallback, NULL);
	if (Status != DB_NOERROR) {
		printf("%-*s -> Error creating stream Filter node : %d\n",
					INFO_FIELD_SIZE, INFO_TAG, Status);
		Error_Handler();
	}
	printf("%-*s -> Data stream Output Node created\n",
				INFO_FIELD_SIZE, INFO_TAG);


    /* Inform the DB Reader task that the IoT database is created. */
    tx_semaphore_put(&DbReaderSem);

    /* Inform other stream writer task that the input node is ready to process data. */
    tx_semaphore_put(&StreamWriterBSem);

    /* Process data for sensor ID 1 at an approximate fixed rate. */

    for (;; )
    {
        /* Wait for 1 s. */
        WaitForMs(DELAY_500_MS);

        /* Write data in stream 1...
           Insert data every 1 second for Source Id = 1 only */
        printf("%-*s -> Id: %u - Value: %5.2f\n",
                    INFO_FIELD_SIZE, INFO_TAG,
                    (unsigned)SourceId, (double)InfoValue);
        fflush(stdout);

        /* Prepare and store data */
        tx_mutex_get(&StreamWriterMutex, TX_WAIT_FOREVER);
        db_stream_set_uint64(StreamInputNode, SOURCE_ID, SourceId);
        db_stream_set_float32(StreamInputNode, SOURCE_VALUE, InfoValue);
        db_stream_process(StreamInputNode);
        tx_mutex_put(&StreamWriterMutex);

        /* Update cyclically data */
        InfoValue += 10.00;
    }
}



static void StreamWriterBTask(ULONG pParameters)
{
    /* Process data for sensor ID 2 at a variable rate. */

    static const uint32_t sensor_delay_max = DELAY_500_MS;
    static const uint32_t sensor_delay_min = DELAY_10_MS;
    static const uint32_t sensor_delay_step = DELAY_10_MS;
    uint32_t sensor_delay = sensor_delay_max;

    uint64_t SourceId = 2;
    db_float32_t InfoValue = 0.00;

    /* Wait for Stream Reader (<=> Db Writer) ready */
    tx_semaphore_get(&StreamWriterBSem, TX_WAIT_FOREVER);
    printf("%-*s -> Task initialized - Start treatment...\n",
                INFO_FIELD_SIZE, INFO_STREAM_WRITERB);

    for (;; )
    {
        /* Wait for some time between 10 ms and 500 ms. */
        WaitForMs(sensor_delay);

        /* Increase sample rate slightly */
        sensor_delay -= sensor_delay_step;
        if (sensor_delay < sensor_delay_min) {
            sensor_delay = sensor_delay_max;
        }

        /* Write data in stream...
           Insert data every 500 ms for Source Id = 2 only. */
        printf("%-*s -> Id: %u - Value: %5.2f\n",
                    INFO_FIELD_SIZE, INFO_STREAM_WRITERB,
                    (unsigned)SourceId, (double)InfoValue);
        fflush(stdout);

        /* Prepare and store data */
        tx_mutex_get(&StreamWriterMutex, TX_WAIT_FOREVER);
        db_stream_set_uint64(StreamInputNode, SOURCE_ID, SourceId);
        db_stream_set_float32(StreamInputNode, SOURCE_VALUE, InfoValue);
        db_stream_process(StreamInputNode);
        tx_mutex_put(&StreamWriterMutex);

        /* Update cyclically data */
        InfoValue += 100.00;
    }
}



static void DbReaderTask(ULONG pParameters)
{
	uint32_t CurrentSourceType = SOURCE_ID_1;
	uint32_t RecordsNumber = 0;
	db_timestamp_usec_t BeginTime = 0;
	db_timestamp_usec_t EndTime = 0;
	db_timestamp_usec_t NextTime;
	dbstatus_t Status;
	dbstatus_t ValuesNumber;
	db_t DbHandle;
	db_time_series_t Serie1;
	db_time_series_t Serie2;
	static db_timestamp_usec_t TimestampsTable[MAX_ITEMS_SIZE];
	static db_float32_t ValuesTable[MAX_ITEMS_SIZE];


	/* Wait for IOT database to be created by Db Writer task... */
	tx_semaphore_get(&DbReaderSem, TX_WAIT_FOREVER);

	/* Connect to database for this task */
	Status = db_connect(&DbHandle, IOT_FILENAME, NULL, NULL, NULL);
	if (Status != DB_NOERROR) {
		printf("%-*s -> Error connecting to the IoT database [%s] : %d\n",
					INFO_FIELD_SIZE, INFO_DB_READER, IOT_FILENAME, Status);
		Error_Handler();
	}
	printf("%-*s -> Connected to the IOT Database [%s]\n",
				INFO_FIELD_SIZE, INFO_DB_READER, IOT_FILENAME);

	printf("%-*s -> Task initialized - Start treatment...\n",
				INFO_FIELD_SIZE, INFO_DB_READER);

    /* Open each time series by name */
    Status = db_open_time_series(&Serie1, DbHandle, SOURCE1_SERIE_NAME, DB_COLTYPE_FLOAT32);
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating time series for Source %d : %d\n",
                    INFO_FIELD_SIZE, INFO_DB_READER, SOURCE_ID_1, Status);
		Error_Handler();
    }

    /* Open each time series by name */
    Status = db_open_time_series(&Serie2, DbHandle, SOURCE2_SERIE_NAME, DB_COLTYPE_FLOAT32);
    if (Status != DB_NOERROR) {
        printf("%-*s -> Error creating time series for Source %d : %d\n",
                    INFO_FIELD_SIZE, INFO_DB_READER, SOURCE_ID_2, Status);
		Error_Handler();
    }

	/* And here we go... */
	for (;; )
	{
        db_time_series_t ConcernedSerie;
        db_float32_t NewestValue = 0.0;

		/* Wait for 2 seconds before executing the query... */
		WaitForMs(DELAY_2000_MS);

        /* Choose the concerned source id */
        ConcernedSerie = (SOURCE_ID_1 == CurrentSourceType) ? Serie1 : Serie2;

		/* Set the start and end timestamps for queries.
		   End time = Begin time + 1 day */
		db_timestamp_to_usec(&BeginTime, &StartTime);
		EndTime = BeginTime + ((db_timestamp_usec_t) 86400) * 1000000;
		BeginTime = DB_MIN_TIMESTAMP_USEC;
		EndTime = DB_MAX_TIMESTAMP_USEC;

		/* Here, we compute the total number of records currently present in the
		   IoT database for a source id, alternatively for the source id 1 and 2. */
		printf("%-*s -> Search for records in IoT database for Source Id %u...\n",
					INFO_FIELD_SIZE, INFO_DB_READER, (unsigned)CurrentSourceType);
		RecordsNumber = 0;

		/* Read all records concerned for the current source identifier.
		   We need to iterate according to our tables size... */
		do
		{
			/* Proceed to the IOT database reading */
			ValuesNumber = db_query_time_series_range_float32(ConcernedSerie,
															  BeginTime, EndTime,
															  TimestampsTable, ValuesTable,
															  MAX_ITEMS_SIZE, &NextTime);
			if (DB_FAILED(ValuesNumber)) {
				printf("%-*s -> Error reading time series for Source %u : %d\n",
					INFO_FIELD_SIZE, INFO_DB_READER, (unsigned)CurrentSourceType, (int)ValuesNumber);
                Error_Handler();
			}
			else if (ValuesNumber > 0)
			{
				/* We only add the number of records read, here.
				   No more treatment is done on read fields. */
				RecordsNumber += ValuesNumber;

				/* Iterate for next timestamp/value pairs... */
				BeginTime = NextTime;

                /* Remember the newest value read so far. */
                NewestValue = ValuesTable[ValuesNumber - 1];
			}
		} while (ValuesNumber != 0);

		printf("%-*s -> Newest of %u values read from Source Id %u : %5.2f \n",
					INFO_FIELD_SIZE, INFO_DB_READER, (unsigned)RecordsNumber, (unsigned)CurrentSourceType, (double)NewestValue);

		/* Change the concerned source id for next query... */
		CurrentSourceType = (SOURCE_ID_1 == CurrentSourceType) ? SOURCE_ID_2 : SOURCE_ID_1;
	}

    /* The loop above makes this code unreachable */
#if 0
    /* Close the time series previously opened */
    (void)db_close_time_series(Serie1);
    (void)db_close_time_series(Serie2);
#endif
}



void DbWriterCallback(db_stream_node_t StreamNode, void * pArg)
{
    static const char* INFO_TAG = INFO_STREAM_WRITER_EITHER;

	if (db_stream_get_tag(StreamNode) == '-') {
		// Ignore delete events
		return;
	}

	static uint32_t RecordId = 0;
	dbstatus_t Status;
	db_time_series_t ConcernedSerie;
	char FmtArea[DATE_FMT_SIZE];

	/* pArg not used, here... */
	pArg = pArg;

	/* Get useful information from stream */
	db_timestamp_usec_t InfoTime = db_stream_get_transaction_timestamp(StreamNode);
	uint64_t SourceId = db_stream_get_uint64(StreamNode, OUT_SENSOR_ID);
	float32_t InfoValue = db_stream_get_float32(StreamNode, OUT_SAMPLE_VALUE);

	FormatTimestamp(InfoTime, FmtArea);
	printf("%-*s -> Id: %u - Time: %s - Value: %5.2f\n",
				INFO_FIELD_SIZE, INFO_TAG,
				(unsigned)SourceId, FmtArea, (double)InfoValue);
	fflush(stdout);

	/* And put the value into the concerned time series for this task */
	if ((SOURCE_ID_1 == SourceId) || (SOURCE_ID_2 == SourceId))
	{
		/* One more record treated... */
		RecordId++;

		/* Set the concerned time series according to source id and
		   store information in the IOT database. */
	ConcernedSerie = (SOURCE_ID_1 == SourceId) ? Source1Serie : Source2Serie;
		Status = db_time_series_put_float32(ConcernedSerie, InfoTime, InfoValue);
		if (DB_FAILED(Status)) {
			printf("%-*s -> Record [%u] - Error inserting value in Source %u Time series: %d\n",
						INFO_FIELD_SIZE, INFO_TAG, (unsigned)RecordId, (unsigned)SourceId, Status);
            Error_Handler();
		}
		else {
			printf("%-*s -> Record [%u] - Put into Source %u Time series\n",
						INFO_FIELD_SIZE, INFO_TAG, (unsigned)RecordId, (unsigned)SourceId);
		}
	}
}



static void WaitForMs(uint32_t NbMs)
{
	/* Wait for NbMs milliseconds */
	ULONG delayTicks = TX_TIMER_TICKS_PER_SECOND * NbMs / 1000;
	tx_thread_sleep(delayTicks == 0 ? 1 : delayTicks);
}



static void FormatTimestamp(db_timestamp_usec_t DataTime, char * pFmtArea)
{
	db_timestamp_t Timestamp;

	/* Security test... */
	if (pFmtArea != (char*)NULL)
	{
		db_timestamp_from_usec(&Timestamp, DataTime);
		sprintf(pFmtArea, "%04d-%02u-%02u %02d:%02u:%02u.%03u",
			(int)Timestamp.datetime.date.year,
			(unsigned)Timestamp.datetime.date.month,
			(unsigned)Timestamp.datetime.date.day,
			(unsigned)Timestamp.datetime.time.hour,
			(unsigned)Timestamp.datetime.time.minute,
			(unsigned)Timestamp.datetime.time.second,
			(unsigned)Timestamp.microsec/1000);
	}
}

void App_Set_DB_Crypt(void * hcryp)
{
	db_auth_info.cipher_type = DB_CIPHER_HARDWARE_AES_CTR;
	db_auth_info.cipher_data = hcryp;
	db_auth_info.cipher_data_size = sizeof(CRYP_HandleTypeDef);
}

/* USER CODE END 1 */
