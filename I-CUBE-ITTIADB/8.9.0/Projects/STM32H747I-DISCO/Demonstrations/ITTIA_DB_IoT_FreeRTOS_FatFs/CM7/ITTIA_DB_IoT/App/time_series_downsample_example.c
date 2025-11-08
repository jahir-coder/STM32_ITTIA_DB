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
/*  http://www.ittia.com                                                  */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

#include "time_series_downsample_example.h"


/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "semphr.h"


/* Include ITTIA DB header for real-time stream processing */
#include <ittia/db/db_stream.h>
/* Include ITTIA DB header for table storage */
#include <ittia/db/db_iot_storage.h>

#include <stdio.h>
#include <time.h>


/* Some delays and other defines (in ms)... */
#define DELAY_2000_MS               2000
#define DELAY_1000_MS               1000
#define DELAY_500_MS                500
#define DELAY_10_MS                 10

#define DATE_FMT_SIZE               30

/*-----------------------------------------------------------*/

/*
 * Example-specific defines and variables (ITTIA Real-Time Data Stream)
 */

#define STREAM_BUFFER_SIZE          (10 * 1024)

/* Data stream input fields */
enum {
    IN_SENSOR_ID,
    IN_TEMPERATURE,
    IN_HUMIDITY,
    IN_PRESSURE
};
const db_fielddef_t * InFields = NULL;

/* Data stream output fields */
enum {
    OUT_SENSOR_ID,
    OUT_AVG_TEMPERATURE,
    OUT_AVG_HUMIDITY,
    OUT_AVG_PRESSURE
};

/* Global stream information */
static db_stream_node_t StreamInputNode;

/*
 * Example-specific defines and variables for this example (ITTIA Database)
 */

#define IOT_FILENAME                "example.db"
#define IOT_CACHE_SIZE              (100 * 1024)
#define IOT_PAGE_SIZE               (2 * 1024)

#define MAX_ITEMS_SIZE              50


static db_auth_info_t db_auth_info = { DB_CIPHER_NONE, NULL, 0, NULL, NULL };
/*-----------------------------------------------------------*/



static const db_timestamp_t StartTime = { { { 2023, 02, 02}, { 0, 0, 0 } }, 0 };
// 2023-02-02 07:05:00
#define START_TIMESTAMP 1675350300
/*-----------------------------------------------------------*/


/*
 * Useful FreeRTOS objects...
 */
SemaphoreHandle_t StreamWriterASem;
SemaphoreHandle_t StreamWriterBSem;

SemaphoreHandle_t DbReaderSem;

SemaphoreHandle_t StreamWriterMutex;



static void DbWriterCallback(db_stream_node_t StreamNode, void* Arg);

static void WaitForMs(uint32_t NbMs);
static void FormatTimestamp(db_timestamp_usec_t DataTime, char* pFmtArea);

dbstatus_t db_stream_create_time_series_output(db_stream_node_t * output, db_t destination, db_stream_node_t input, db_fieldno_t key_field, uint32_t max_cardinality);

void Error_Handler(void);

void PrepareEnvironment(void)
{
    printf("ITTIA DB IoT Example\n");

    /* Create required semaphores for data stream... */
    StreamWriterASem = xSemaphoreCreateBinary();
    if (NULL == StreamWriterASem)
    {
        printf("Error creating semaphore between Database Writer and Stream Writer A\n");
        Error_Handler();
    }
    StreamWriterBSem = xSemaphoreCreateBinary();
    if (NULL == StreamWriterBSem)
    {
        printf("Error creating semaphore between Database Writer and Stream Writer B\n");
        Error_Handler();
    }
    StreamWriterMutex = xSemaphoreCreateMutex();
    if (NULL == StreamWriterMutex)
    {
        printf("Error mutex for stream writers\n");
        Error_Handler();
    }

    /* Create required semaphores for database accesses... */
    DbReaderSem = xSemaphoreCreateBinary();
    if (NULL == DbReaderSem)
    {
        printf("Error creating semaphore between Database Writer and Database Reader\n");
        Error_Handler();
    }

    return;
}


void StreamWriterATask( void * pvParameters )
{
    dbstatus_t Status;
    db_stream_graph_t Stream;

    db_t DbHandleWriter;

    pvParameters = pvParameters;

    /* Create the empty data stream.
       This task is considered as the master for this creation. */
    static uint32_t StreamBuffer[STREAM_BUFFER_SIZE];
    Status = db_stream_create_graph(&Stream, StreamBuffer, sizeof StreamBuffer);
    if (Status != DB_NOERROR) {
        printf("Error creating data stream : %d\n",
                 Status);
        Error_Handler();
    }
    printf("Empty data stream created\n");

    /*
     * Create a real-time input stream with two fields: SENSOR_ID and SENSOR_VALUE.
     * Input will be timestamped by the system clock at time of ingestion.
     * Since no key field is specified, ingested value will never be overwritten before analysis.
     */

    static const db_fielddef_t StreamFields[] = {
        { IN_SENSOR_ID,   "sensor_id",    DB_COLTYPE_UINT64,    0, 0, DB_NOT_NULL, NULL, 0 },
        { IN_TEMPERATURE, "temperature",  DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
        { IN_HUMIDITY,    "humidity",     DB_COLTYPE_FLOAT32,   0, 0, DB_NULLABLE, NULL, 0 },
        { IN_PRESSURE,    "pressure",     DB_COLTYPE_FLOAT32,   0, 0, DB_NULLABLE, NULL, 0 },
    };
    static db_len_t StreamFieldsNumber = DB_ARRAY_DIM(StreamFields);
    InFields = StreamFields;

    /* Now, create the input node */
    Status = db_stream_create_row_input(&StreamInputNode, Stream, StreamFields, StreamFieldsNumber, -1, -1);
    if (Status != DB_NOERROR) {
        printf("Error creating stream Input node : %d\n",
                 Status);
        Error_Handler();
    }
    printf("Data stream Input Node created\n");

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
        printf("Error creating stream Window node : %d\n",
                 Status);
        Error_Handler();
    }
    printf("Data stream Window node created\n");

    /*
     * Create an aggregate node that calculates a running average for each sensor ID.
     * Averages are recalculated each time the tumbling window refreshes, which is once
     * per second per sensor ID in this example.
     *
     * Count and sum aggregates are also calculated for more verbose output. These could
     * be omitted to reduce the storage overhead.
     */

    // List of output fields for the Aggregate node
    static const db_aggregate_field_t aggr_fields[] = {
        // Group by Sensor ID
        { IN_SENSOR_ID,   DB_AGGREGATE_GROUP_BY,      "sensor_id" },
        // Calculate the average value over the current time window
        { IN_TEMPERATURE, DB_AGGREGATE_AVERAGE,       "avg_temperature" },
        // Calculate the average value over the current time window
        { IN_HUMIDITY,    DB_AGGREGATE_AVERAGE,       "avg_humidity" },
        // Calculate the average value over the current time window
        { IN_PRESSURE,    DB_AGGREGATE_AVERAGE,       "avg_pressure" },
    };

    Status = db_stream_create_aggregates(
        &StreamAggregateNode,
        StreamWindowNode,
        aggr_fields,
        DB_ARRAY_DIM(aggr_fields));
    if (Status != DB_NOERROR) {
        printf("Error creating stream Aggregate node : %d\n",
                 Status);
        Error_Handler();
    }
    printf("Data stream Aggregate node created\n");

    /*
     * Create an IoT database file in which to capture calculation results.
     * Other tasks will read from the time series entities created here.
     */

    static uint32_t IotPageCache[IOT_CACHE_SIZE / sizeof(uint32_t)];
    Status = db_open_iot_file_storage(IOT_FILENAME, NULL, DB_CREATE_OR_OVERWRITE, IOT_PAGE_SIZE, IotPageCache, sizeof IotPageCache, &db_auth_info);
    if (Status != DB_NOERROR) {
        printf("Error creating file for IoT database [%s] : %d\n",
                 IOT_FILENAME, Status);
        Error_Handler();
    }
    printf("IoT Database file [%s] created\n",
            IOT_FILENAME);

    /* Connect to database for this task */
    Status = db_connect(&DbHandleWriter, IOT_FILENAME, NULL, NULL, NULL);
    if (Status != DB_NOERROR) {
        printf("Error connecting to the IoT database [%s] : %d\n",
                 IOT_FILENAME, Status);
        Error_Handler();
    }
    printf("Connected to the IoT Database [%s]\n",
            IOT_FILENAME);

    /*
     * Store aggregated output into the IoT database file as time series
     * entities. Create one time series per aggregate column for up to three
     * distinct sensor IDs.
     */
    Status = db_stream_create_time_series_output(&StreamOutputNode, DbHandleWriter, StreamAggregateNode, OUT_SENSOR_ID, 3);
    if (Status != DB_NOERROR) {
        printf("Error creating time series output: %d\n",
                 Status);
        Error_Handler();
    }
    printf("Time series output created\n");

    /* Inform the DB Reader task that the IoT database is created. */
    xSemaphoreGive(DbReaderSem);

    /* Inform other stream writer task that the input node is ready to process data. */
    xSemaphoreGive(StreamWriterBSem);

    /* Process data for sensor ID 0 at a fixed rate. */
    db_float32_t InfoValue = 0.00;

    for (;; )
    {
        /* Poll sensors twice per second. */
        TickType_t xTicksToWait = pdMS_TO_TICKS( DELAY_500_MS );
        TimeOut_t xTimeOut;

        vTaskSetTimeOutState( &xTimeOut );

        /* Capture, process, and store sensor instance 0 data */
        const uint32_t SensorInstance = 0;

        printf("Id: %u - Value: %5.2f\n",
               (unsigned)SensorInstance, (double)InfoValue);
        fflush(stdout);

        xSemaphoreTake(StreamWriterMutex, portMAX_DELAY);
        db_stream_set_uint64(StreamInputNode, IN_SENSOR_ID, SensorInstance);
        /* Sensor instance 0 has temperature and humidity functions */
        db_stream_set_float32(StreamInputNode, IN_TEMPERATURE, InfoValue);
        db_stream_set_float32(StreamInputNode, IN_HUMIDITY, InfoValue);
        db_stream_set_null(StreamInputNode, IN_PRESSURE);

        db_stream_process(StreamInputNode);
        xSemaphoreGive(StreamWriterMutex);

        /* Adjust remaining tick count */
        if( xTaskCheckForTimeOut( &xTimeOut, &xTicksToWait ) == pdFALSE )
        {
            /* Wait until its time to poll the sensors again */
            vTaskDelay( xTicksToWait );
        }

        InfoValue += 10.00;
    }
}


void StreamWriterBTask( void * pvParameters )
{
    /* Process data for sensor ID 1 at a variable rate. */
    db_float32_t InfoValue = 0.00;

    static const uint32_t sensor_delay_max = DELAY_500_MS;
    static const uint32_t sensor_delay_min = DELAY_10_MS;
    static const uint32_t sensor_delay_step = DELAY_10_MS;
    uint32_t sensor_delay = sensor_delay_max;

    pvParameters = pvParameters;

    /* Wait for Stream Writer A ready */
    xSemaphoreTake(StreamWriterBSem, portMAX_DELAY);
    printf("Task initialized - Start sensor data capture...\n");

    for (;; )
    {
        /* Poll sensors up to 10 times per second. */
        TickType_t xTicksToWait = pdMS_TO_TICKS( sensor_delay );
        TimeOut_t xTimeOut;

        vTaskSetTimeOutState( &xTimeOut );

        /* Capture, process, and store sensor instance 1 data */
        const uint32_t SensorInstance = 1;

        printf("Id: %u - Value: %5.2f\n",
               (unsigned)SensorInstance, (double)InfoValue);
        fflush(stdout);

        xSemaphoreTake(StreamWriterMutex, portMAX_DELAY);
        db_stream_set_uint64(StreamInputNode, IN_SENSOR_ID, SensorInstance);
        /* Sensor instance 1 has temperature and barometric pressure functions */
        db_stream_set_float32(StreamInputNode, IN_TEMPERATURE, InfoValue);
        db_stream_set_null(StreamInputNode, IN_HUMIDITY);
        db_stream_set_float32(StreamInputNode, IN_PRESSURE, InfoValue);
        db_stream_process(StreamInputNode);
        xSemaphoreGive(StreamWriterMutex);

        /* Adjust remaining tick count */
        if( xTaskCheckForTimeOut( &xTimeOut, &xTicksToWait ) == pdFALSE )
        {
            /* Wait until its time to poll the sensors again */
            vTaskDelay( xTicksToWait );
        }

        /* Increase sample rate slightly */
        sensor_delay -= sensor_delay_step;
        if (sensor_delay < sensor_delay_min) {
            sensor_delay = sensor_delay_max;
        }

        InfoValue += 100.00;
    }
}


void DbReaderTask( void * pvParameters )
{
    db_timestamp_usec_t BeginTime = 0;
    db_timestamp_usec_t EndTime = 0;
    dbstatus_t Status;
    db_t DbHandle;

    db_time_series_t TemperatureSeries;

    pvParameters = pvParameters;

    /* Wait for IoT database to be created by Stream Writer A task... */
    xSemaphoreTake(DbReaderSem, portMAX_DELAY);

    /* Connect to database for this task */
    Status = db_connect(&DbHandle, IOT_FILENAME, NULL, NULL, NULL);
    if (Status != DB_NOERROR) {
        printf("Error connecting to the IoT database [%s] : %d\n",
                 IOT_FILENAME, Status);
        Error_Handler();
    }
    printf("Connected to the IoT Database [%s]\n",
            IOT_FILENAME);

    /* Open each time series by name */
    Status = db_open_time_series(&TemperatureSeries, DbHandle, "avg_temperature", DB_COLTYPE_FLOAT32);
    if (Status != DB_NOERROR) {
        printf("Error opening time series for temperature : %d\n",
                 Status);
        Error_Handler();
    }

    /* Database query task loop... */
    for (;;)
    {
        int32_t TotalValueCount = 0;
        dbstatus_t ReadValueCount;

        db_float32_t NewestValue = 0.0;

        /* Wait for 2 seconds before executing the query... */
        WaitForMs(DELAY_2000_MS);

        /* Set the start and end timestamps for the next query. */
        db_timestamp_to_usec(&BeginTime, &StartTime);
        EndTime = DB_MAX_TIMESTAMP_USEC;

        /* Here, we compute the total number of records currently present in the
           IoT database for a source id, alternatively for the source id 1 and 2. */
        printf("Search for temperature records in IoT database...\n");

        /* Read all records concerned for the current source identifier.
           We need to iterate according to our tables size... */
        do
        {
            /*
             * Read up to MAX_ITEMS_SIZE timestamp/value pairs from the time
             * series over a specified time range.
             */
            static db_timestamp_usec_t TimestampsArray[MAX_ITEMS_SIZE];
            static db_float32_t ValuesArray[MAX_ITEMS_SIZE];
            ReadValueCount = db_query_time_series_range_float32(
                    TemperatureSeries,
                    BeginTime, EndTime,
                    TimestampsArray, ValuesArray,
                    MAX_ITEMS_SIZE, &BeginTime);
            if (DB_FAILED(ReadValueCount)) {
                printf("Error reading from temperature time series\n");
                Error_Handler();
            }
            else if (ReadValueCount > 0)
            {
                /* Note: temperature values are available in ValuesArray. */
                /* Note: corresponding timestamps are available in TimestampsArray. */
                /* Count the number of values read so far from the time series. */
                TotalValueCount += ReadValueCount;
                /* Remember the newest value read so far for printf. */
                NewestValue = ValuesArray[ReadValueCount - 1];
            }
        } while (ReadValueCount == MAX_ITEMS_SIZE);

        printf("Queried --> Temperature: %5.2f - Newest of %d timestamp/value pairs\n",
                (double)NewestValue,
                (unsigned)TotalValueCount);
    }
}


static void WaitForMs(uint32_t NbMs)
{
    /* Wait for NbMs milliseconds */
    TickType_t xDelay = NbMs / portTICK_PERIOD_MS;
    vTaskDelay(xDelay);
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


#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
int _gettimeofday( struct timeval *tv, void *tzvp )
{
    tzvp = tzvp;
    tv->tv_sec = START_TIMESTAMP;
    tv->tv_usec = 0;
    return 0;
}
#endif



#define OUT_FIELD_COUNT (OUT_AVG_PRESSURE + 1)
static db_time_series_t time_series_map[OUT_FIELD_COUNT] = { NULL };

void DbWriterCallback(db_stream_node_t StreamNode, void * pArg)
{
    if (db_stream_get_tag(StreamNode) == '-') {
        // Ignore delete events
        return;
    }

    dbstatus_t Status = DB_NOERROR;
    char FmtArea[DATE_FMT_SIZE];

    /* pArg not used, here... */
    pArg = pArg;

    /* Get useful information from stream */
    db_timestamp_usec_t lInfoTime = db_stream_get_transaction_timestamp(StreamNode);

    for (int i = 0; i < OUT_FIELD_COUNT; ++i) {
        db_time_series_t series = time_series_map[i];
        if (series != NULL) {
            float32_t lValue = db_stream_get_float32(StreamNode, i);
            Status = db_time_series_put_float32(series, lInfoTime, lValue);
        }
    }

    if (DB_SUCCESS(Status)) {
        uint64_t SourceId = db_stream_get_uint64(StreamNode, OUT_SENSOR_ID);
        float32_t TemperatureValue = db_stream_get_float32(StreamNode, OUT_AVG_TEMPERATURE);
        float32_t HumidityValue = db_stream_get_float32(StreamNode, OUT_AVG_HUMIDITY);
        float32_t PressureValue = db_stream_get_float32(StreamNode, OUT_AVG_PRESSURE);

        FormatTimestamp(lInfoTime, FmtArea);
        printf("Stored <-- Id: %u - Time: %s - Temperature: %5.2f - Humidity: %5.2f - Pressure: %5.2f\n",
                (unsigned)SourceId, FmtArea, (double)TemperatureValue, (double)HumidityValue, (double)PressureValue);
    }
}


dbstatus_t db_stream_create_time_series_output(db_stream_node_t * output, db_t destination, db_stream_node_t input, db_fieldno_t key_field, uint32_t max_cardinality)
{
    dbstatus_t Status;

    key_field = key_field;
    max_cardinality = max_cardinality;

    /* Open a series handle for each column. */
    Status = db_open_time_series(&time_series_map[OUT_AVG_TEMPERATURE], destination, "avg_temperature", DB_COLTYPE_FLOAT32);

    if (DB_SUCCESS(Status)) {
        Status = db_open_time_series(&time_series_map[OUT_AVG_HUMIDITY], destination, "avg_humidity", DB_COLTYPE_FLOAT32);
    }
    if (DB_SUCCESS(Status)) {
        Status = db_open_time_series(&time_series_map[OUT_AVG_PRESSURE], destination, "avg_pressure", DB_COLTYPE_FLOAT32);
    }

    /* Create the Output node */
    if (DB_SUCCESS(Status)) {
        Status = db_stream_create_row_output(output, input, &DbWriterCallback, NULL);
    }

    return Status;
}

