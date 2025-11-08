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

#include "table_downsample_example.h"

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB table storage */
#include <ittia/db/db_tables.h>
/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>

#include "dbs_error_info.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ittia/os/os_wait_time.h>


static int print_sensor_state_table(db_t db_conn);

/* Fields of the `sensors` real-time stream */
enum {
    kSensorsSensorId,      // uint32
    kSensorsTemperatureC,  // float32
    kSensorsPressure_kPa   // float32
};
/*----------------------------------------------------------------*/

/* Fields of the `downsample` real-time materialized view */
enum {
    kDownsampleSensorId,      // uint32
    kDownsampleSampleTime,    // timestamp
    kDownsampleTemperatureC,  // float32
    kDownsamplePressure_kPa   // float32
};
/*----------------------------------------------------------------*/

/* Global environment for IoT Streams, shared by all tasks. */
static db_stream_environment_t stream_env;

/* Global reference to an actively processing stream graph. */
static db_stream_graph_t processing_graph = NULL;

/** Initialize the example's global state.
 *
 * Call `example_init` before starting either task.
 */
int example_init(void)
{
    dbstatus_t Status;
    Status = db_init_ex(DB_API_VER, NULL);

    if (DB_SUCCESS(Status)) {
        Status = db_stream_create_environment(&stream_env);
    }

    Status = db_open_iot_file_storage(
        "example.ittiadb",      /* file_name */
        "main",                 /* alias */
        DB_CREATE_OR_OVERWRITE, /* flags */
        DB_DEF_PAGE_SIZE,       /* page_size */
        NULL,                   /* storage_cache_segment */
        256 * 1024,             /* storage_cache_size */
        NULL                    /* auth_info */
        );

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot initialize stream processing environment: %s\n",
            dbs_get_error_info(Status).description);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int example_ingestion_task(void)
{
    /* Create a stream processing graph for the data ingestion task */
    dbstatus_t Status;
    db_stream_graph_t graph;
    Status = db_stream_create_graph(&graph, NULL, 0);

    db_stream_node_t input_node;
    db_stream_node_t registration_node;
    /*----------------------------------------------------------------*/

    if (DB_SUCCESS(Status)) {
        /* Create an input node for the `sensors` stream */
        static const db_fielddef_t fields[] = {
            { kSensorsSensorId,     "sensor_id",     DB_COLTYPE_UINT32,    0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorsTemperatureC, "temperature_C", DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorsPressure_kPa, "pressure_kPa",  DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 }
        };
        Status = db_stream_create_row_input(
            &input_node,          /* [out] output */
            graph,                /* graph */
            fields,               /* field_list */
            DB_ARRAY_DIM(fields), /* field_count */
            -1,                   /* timestamp_field */
            kSensorsSensorId      /* key_field */
            );
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Register output to create the "sensors" real-time view */
        Status = db_stream_register_output(&registration_node, input_node, stream_env, "sensors");
        /*----------------------------------------------------------------*/
    }

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot create `sensors` real-time stream: %s\n",
            dbs_get_error_info(Status).description);
        db_stream_free_graph(graph, NULL);
        return EXIT_FAILURE;
    }

    /* Process data for sensor IDs 1 through 10 at a fixed rate. */

    static const int kExampleRunSeconds = 5;
    static const os_wait_time_t kSampleRateHz = 60;

    uint32_t sensor_id = 1;
    db_float32_t temperature_value_C = 65.00;
    db_float32_t pressure_value_kPa = 950.00;

    // Iterate until kExampleRunSeconds seconds have elapsed
    for (int sample_count = 0;
         sample_count < kExampleRunSeconds * kSampleRateHz;
         ++sample_count)
    {
        /* Write data in stream...
        Insert data every 500 ms for Source Id = 1 only. */
        printf("Process Sensor: %2lu - Value: %5.2f\n",
                (unsigned long)sensor_id, temperature_value_C);
        fflush(stdout);

        /* Prepare and store data */
        db_stream_set_uint32(input_node, kSensorsSensorId, sensor_id);
        db_stream_set_float32(input_node, kSensorsTemperatureC, temperature_value_C);
        db_stream_set_float32(input_node, kSensorsPressure_kPa, pressure_value_kPa);
        Status = db_stream_process(input_node);
        if (DB_FAILED(Status)) {
            fprintf(stderr,
                "Cannot process stream input: %s\n",
                dbs_get_error_info(Status).description);
        }

        /* Simulate data updates cyclically */
        temperature_value_C += 1.00;
        pressure_value_kPa += 10.00;
        if (temperature_value_C > 90.0) {
            temperature_value_C = 60.0;
        }
        ++sensor_id;
        if (sensor_id > 10) {
            if (sample_count < kExampleRunSeconds * kSampleRateHz / 2) {
                sensor_id = 1;
            }
            else {
                sensor_id = 4;
            }
        }

        os_sleep(WAIT_MILLISEC(1000)/kSampleRateHz);
    }
    /*------------------------------------------------------------*/

    /* End the ingestion task */
    db_stream_free_graph(graph, NULL);
    db_stream_finish_processing(processing_graph);
    /*------------------------------------------------------------*/

    return EXIT_SUCCESS;
}

int example_data_processing_task(void)
{
    /* Create a stream processing graph for the data processing task */
    dbstatus_t Status;
    db_stream_graph_t graph;
    Status = db_stream_create_graph(&graph, NULL, 0);

    db_stream_node_t input_node;
    db_stream_node_t window_node;
    db_stream_node_t aggregate_node;
    db_stream_node_t registration_node;
    db_stream_node_t stream_table_output_node;
    /*----------------------------------------------------------------*/

    /* Get input from `sensors`, ignoring the `source_id` key */
    do {
        Status = db_stream_create_queued_input(
            &input_node,            /* [out] node */
            graph,                  /* graph */
            stream_env,             /* stream_env */
            "sensors",              /* stream_name */
            DB_FOR_SYSTEM_TIME_ALL, /* flags */
            1000);                  /* queue_row_count */
        /* Repeat until "sensors" is registered by the ingestion task. */
    } while (Status == DB_ENOTABLE);
    /*----------------------------------------------------------------*/


    if (DB_SUCCESS(Status)) {
        /* Create a time window node with tumbling output: the most recent 1
         * second of data is refreshed every 1 second. */
        static const db_interval_t window_usec = 1000 * 1000;
        Status = db_stream_create_time_interval_window(
            &window_node,
            input_node,
            window_usec,
            window_usec,
            1000);
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Create an aggregate node that calculates a running average for each
         * sensor ID.  Averages are recalculated each time the tumbling window
         * refreshes, which is once per second per sensor ID in this example.
         */

        // List of output fields for the Aggregate node
        db_aggregate_field_t aggr_fields[] = {
            // kDownsampleSensorId: Group by Sensor ID
            { kSensorsSensorId,     DB_AGGREGATE_GROUP_BY,      "sensor_id" },
            // kDownsampleSampleTime: Record the timestamp at the end of each tumbling window
            { -1,                   DB_AGGREGATE_END_TIMESTAMP, "sample_time" },
            // kDownsampleTemperatureC: Calculate the average value over the current time window
            { kSensorsTemperatureC, DB_AGGREGATE_AVERAGE,       "temperature_C" },
            // kDownsamplePressure_kPa: Calculate the average value over the current time window
            { kSensorsPressure_kPa, DB_AGGREGATE_AVERAGE,       "pressure_kPa" },
        };

        Status = db_stream_create_aggregates(
            &aggregate_node,
            window_node,
            aggr_fields,
            DB_ARRAY_DIM(aggr_fields));
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Register output to create the "downsample" real-time view */
        Status = db_stream_register_output(
            &registration_node,
            aggregate_node,
            stream_env,
            "downsample"
            );
        /*----------------------------------------------------------------*/
    }

    db_t db_conn;
    if (DB_SUCCESS(Status)) {
        /* Connect to the "main" database for table output */
        Status = db_connect(&db_conn, "main", NULL, NULL, NULL);
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Record aggregate calculation results into a database table named
         * "sensor_state". Choose a policy to control how the results are saved.
         */
        db_table_output_policy_t policy;
        memset(&policy, 0, sizeof policy);

        /* With refresh policy, the "sensor_state" table will contain one row per
         * active sensor_id. A sensor's row is deleted if it stops producing
         * data for more than 1 second. */
        policy.materialization_policy = DB_MATERIALIZE_REFRESH;

        Status = db_stream_create_table_output(
            &stream_table_output_node,
            registration_node,
            db_conn,
            "sensor_state",
            DB_CREATE_OR_OVERWRITE,
            &policy,
            100);
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Process queued input until `db_stream_finish_processing` is called at
         * the end of the ingestion task. */
        processing_graph = graph;
        Status = db_stream_process_queued_input(graph);
        processing_graph = NULL;
        /*----------------------------------------------------------------*/
    }

    /* Print final table state */
    (void)print_sensor_state_table(db_conn);

    /* End the data processing task */
    db_stream_free_graph(graph, NULL);
    /*------------------------------------------------------------*/

    return EXIT_SUCCESS;
}

static int print_sensor_state_table(db_t db_conn)
{
    /* Read up to 10 rows from the "sensor_state" table. */
    db_cursor_t table_cursor;
    table_cursor = db_open_table_cursor(db_conn, "sensor_state", NULL);

    /* Destination arrays for `sensor_id` and other table columns */
    #define kRowSetSize 10
    uint32_t       sensor_id_array    [kRowSetSize];
    db_timestamp_t sample_time_array  [kRowSetSize];
    db_float32_t   temperature_C_array[kRowSetSize];
    db_float32_t   pressure_kPa_array [kRowSetSize];
    size_t         rows_fetched;

    db_result_t result;
    if (NULL == table_cursor) {
        result = DB_FAIL;
    }
    else {
        db_bind_t binds[] = {
            DB_BIND_VAR(kDownsampleSensorId,     DB_VARTYPE_UINT32,    sensor_id_array[0]),
            DB_BIND_VAR(kDownsampleSampleTime,   DB_VARTYPE_TIMESTAMP, sample_time_array[0]),
            DB_BIND_VAR(kDownsampleTemperatureC, DB_VARTYPE_FLOAT32,   temperature_C_array[0]),
            DB_BIND_VAR(kDownsamplePressure_kPa, DB_VARTYPE_FLOAT32,   pressure_kPa_array[0]),
        };

        result = db_bind_columns(
            table_cursor,          // Cursor handle
            binds,                 // Column bindings array
            DB_ARRAY_DIM(binds),   // Evaluates to `2`
            kRowSetSize,           // Number of array elements
            DB_ROW_BIND_BY_COLUMN, // Bind each column independently
            &rows_fetched);        // Destination for number of rows fetched

        if (DB_OK == result) {
            /* Read up to kRowSetSize rows into local arrays */
            result = db_fetch_scroll(table_cursor, DB_SEEK_NEXT, 0, NULL);
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
        }

        if (DB_OK == result) {
            for (int i = 0; i < rows_fetched; ++i) {
                printf(
                    "sensor_id=%2d, "
                    "sample_time=%d-%02u-%02u %02d:%02u:%02u.%06u, "
                    "temperature_C=%g, "
                    "pressure_kPa=%g\n",
                    (int)sensor_id_array[i],
                    (int)sample_time_array[i].datetime.date.year,
                    (unsigned)sample_time_array[i].datetime.date.month,
                    (unsigned)sample_time_array[i].datetime.date.day,
                    (unsigned)sample_time_array[i].datetime.time.hour,
                    (unsigned)sample_time_array[i].datetime.time.minute,
                    (unsigned)sample_time_array[i].datetime.time.second,
                    (unsigned)sample_time_array[i].microsec,
                    temperature_C_array[i],
                    pressure_kPa_array[i]);
            }
        }

        /* Release memory used to access the table */
        if (DB_FAIL == db_close_cursor(table_cursor)) {
            result = DB_FAIL;
        }
    }
    /*----------------------------------------------------------------*/

    if (DB_FAIL == result) {
        fprintf(stderr,
            "Reading sensor_state table failed: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
