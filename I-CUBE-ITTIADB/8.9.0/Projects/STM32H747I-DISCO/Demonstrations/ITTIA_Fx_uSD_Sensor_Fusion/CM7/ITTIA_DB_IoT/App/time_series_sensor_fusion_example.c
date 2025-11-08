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

#include "time_series_sensor_fusion_example.h"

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

#include "random_uint32.h"

/* Sensor Configuration */

static const int kExampleRunSeconds = 60;
static const os_wait_time_t kSampleRateHz = 5000;

/* Number of distinct sensors sampled */
#define kSensorCardinality 4

struct sensor_t {
    uint32_t measure_id;
    uint32_t sensor_id;
    os_wait_time_t sample_rate_Hz;
    float32_t standard_deviation;
    float32_t inverse_variance;
};

enum {
    kMeasureFrontDistance = 1,
    kMeasureBackDistance  = 2,
};

static struct sensor_t sensors[kSensorCardinality] = {
    /*           measure_id  sensor_id    Hz  standard_deviation */
    { kMeasureFrontDistance,         1, 5000,               10.0 }, /* lower precision, higher sample rate */
    { kMeasureFrontDistance,         2, 1000,                2.0 }, /* higher precision, lower sample rate */
    { kMeasureBackDistance,          3, 2000,                5.0 }, /* lower precision, higher sample rate */
    { kMeasureBackDistance,          4,  500,                3.0 }, /* higher precision, lower sample rate */
};


/* Stream Processing Configuration */

/* Process samples in batches to improve performance */
static const size_t kSampleRateToProcessRateRatio = 10;

static const db_interval_t window_size_usec = 100 * 1000;
static const db_interval_t window_slide_usec = 5 * 1000;
static const db_interval_t max_rows_per_window = 3000;



static int init_data_processing_query(db_stream_graph_t graph, db_t * graph_conn);
dbstatus_t db_stream_create_time_series_output(db_stream_node_t * output, db_stream_node_t input, db_t destination, db_fieldno_t key_field, uint32_t max_cardinality);
void samples_writer_callback(db_stream_node_t node, void * pArg);

/* Fields of the `sensor_samples` real-time stream */
enum {
    kSensorSamplesMeasureId,          // uint32
    kSensorSamplesSensorId,           // uint32
    kSensorSamplesSampleTime,         // timestamp
    kSensorSamplesDistance_m,         // float32
    kSensorSamplesWeightedDistance_m, // float32
    kSensorSamplesInverseVariance     // float32
};
/*----------------------------------------------------------------*/

/*----------------------------------------------------------------*/
/* Fields of the `inverse_variance_weighting` real-time materialized view */
enum {
    kInverseVarianceWeightingMeasureId,
    kInverseVarianceWeightingSampleTime,
    kInverseVarianceWeightingCombinedDistance_m,
    kInverseVarianceWeightingCombinedVariance,
};
/*----------------------------------------------------------------*/

/* Global environment for IoT Streams, shared by all tasks. */
static db_stream_environment_t stream_env;


int run_ittia_example(void)
{
    dbstatus_t Status;

    Status = db_stream_create_environment(&stream_env);

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot initialize stream processing environment: %s\n",
            dbs_get_error_info(Status).description);
        return EXIT_FAILURE;
    }

    /* Create a stream processing graph for the data ingestion task */
    db_stream_graph_t graph;
#if false
    Status = db_stream_create_graph(&graph, NULL, 0);
#else
    static uint32_t stream_heap[128 * 1024 / sizeof(uint32_t)];

    /* Create a stream processing graph for the data processing task */
    Status = db_stream_create_graph(&graph, &stream_heap, sizeof stream_heap);
#endif

    db_stream_node_t input_node;
    db_stream_node_t registration_node;
    /*----------------------------------------------------------------*/

    if (DB_SUCCESS(Status)) {
        /* Create an input node for the `sensor_samples` stream */
        static const db_fielddef_t fields[] = {
            { kSensorSamplesMeasureId,          "measure_id",          DB_COLTYPE_UINT32,    0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorSamplesSensorId,           "sensor_id",           DB_COLTYPE_UINT32,    0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorSamplesSampleTime,         "sample_time",         DB_COLTYPE_TIMESTAMP, 0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorSamplesDistance_m,         "distance_m",          DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorSamplesWeightedDistance_m, "weighted_distance_m", DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
            { kSensorSamplesInverseVariance,    "inv_variance",        DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
        };
        Status = db_stream_create_row_input(
            &input_node,              /* [out] output */
            graph,                    /* graph */
            fields,                   /* field_list */
            DB_ARRAY_DIM(fields),     /* field_count */
            kSensorSamplesSampleTime, /* timestamp_field */
            kSensorSamplesSensorId    /* key_field */
            );
        /*----------------------------------------------------------------*/

        printf("Register stream: %s\n", "sensor_samples");
        for (size_t i = 0; i < DB_ARRAY_DIM(fields); ++i) {
            printf("  %s\n", fields[i].field_name);
        }
    }

    if (DB_SUCCESS(Status)) {
        /* Register output to create the "sensor_samples" real-time view */
        Status = db_stream_register_output(&registration_node, input_node, stream_env, "sensor_samples");
        /*----------------------------------------------------------------*/
    }

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot create `sensor_samples` real-time stream: %s\n",
            dbs_get_error_info(Status).description);
        db_stream_free_graph(graph, NULL);
        return EXIT_FAILURE;
    }
    
    /* Add data processing query to the same graph */
    db_t db_conn;
    init_data_processing_query(graph, &db_conn);

    /* Process data for sensor IDs 1 through 2 at a fixed rate. */

    db_timestamp_usec_t sample_time = 0;
    db_float32_t distance_value_m[] = { 65.0, 80.0 };
    static const db_float32_t low_value = 60.0;
    static const db_float32_t high_value = 90.0;
    db_float32_t delta[] = { 50.0 / kSampleRateHz, 17.0 / kSampleRateHz };

    /* Pre-calculate sensor inverse variance values */
    for (size_t i = 0; i < kSensorCardinality; ++i) {
        sensors[i].inverse_variance = 1 / (sensors[i].standard_deviation * sensors[i].standard_deviation);
    }

    static const int kRandomSeed = 0;
    uint32_t random_state = random_uint32_init(kRandomSeed);

    printf("Begin ingesting and processing sensor samples\n");

    /* Iterate until kExampleRunSeconds seconds have elapsed */
    for (int sample_count = 0;
         sample_count < kExampleRunSeconds * kSampleRateHz;
         ++sample_count)
    {
        /* Write data in stream... */

        for (size_t i = 0; i < kSensorCardinality; ++i) {
            const struct sensor_t * sensor = &sensors[i];
            if (0 != (sample_count % (kSampleRateHz / sensor->sample_rate_Hz))) {
                // Skip sample based on sensor sample rate
                continue;
            }

            /* Apply random jitter relative to sensor accuracy */
            db_float32_t jitter = ((random_uint32(&random_state) % 65536) * sensor->standard_deviation) / 65536;
            db_float32_t sample_distance_value_m = distance_value_m[sensor->measure_id-1] + jitter;

#if false
            printf("Process Sensor: %2lu - Value: %5.2f\n",
                    (unsigned long)sensor_id, sample_distance_value_m);
            fflush(stdout);
#endif

            /* Prepare and store data */
            db_stream_set_uint32(input_node, kSensorSamplesMeasureId, sensor->measure_id);
            db_stream_set_uint32(input_node, kSensorSamplesSensorId, sensor->sensor_id);
            db_stream_set_timestamp_usec(input_node, kSensorSamplesSampleTime, sample_time);
            db_stream_set_float32(input_node, kSensorSamplesDistance_m, sample_distance_value_m);
            db_stream_set_float32(input_node, kSensorSamplesWeightedDistance_m, sample_distance_value_m * sensor->inverse_variance);
            db_stream_set_float32(input_node, kSensorSamplesInverseVariance, sensor->inverse_variance);
            Status = db_stream_process(input_node);
            if (DB_FAILED(Status)) {
                fprintf(stderr,
                    "Cannot process stream input: %s\n",
                    dbs_get_error_info(Status).description);
            }
        }

        /* Simulate data updates cyclically */
        for (size_t i = 0; i < DB_ARRAY_DIM(distance_value_m); ++i) {
            if (distance_value_m[i] + delta[i] > high_value || distance_value_m[i] + delta[i] < low_value) {
                delta[i] = -delta[i];
            }
            else {
                distance_value_m[i] += delta[i];
            }
        }

        /* Process queued input without blocking. */
        if (0 == (sample_count % kSampleRateToProcessRateRatio)) {
            db_stream_finish_processing(graph);
            Status = db_stream_process_queued_input(graph);
        }
        /*----------------------------------------------------------------*/
        
        if (DB_FAILED(Status)) {
            fprintf(stderr,
                "Cannot process stream queues: %s\n",
                dbs_get_error_info(Status).description);
        }

        /* Simulate a delay at the configured sample rate. */
        sample_time += 1000000 / kSampleRateHz;
    }
    /*------------------------------------------------------------*/
    
    printf("End ingesting and processing sensor samples\n");

    /* End the ingestion task */
    size_t peak_memory_size;
    db_stream_free_graph(graph, &peak_memory_size);

    printf("Stream memory used: bytes, %d\n", (int)peak_memory_size);
    /*------------------------------------------------------------*/
    
    (void)db_disconnect(db_conn);

    return EXIT_SUCCESS;
}

static int init_data_processing_query(db_stream_graph_t graph, db_t * graph_conn)
{
    dbstatus_t Status = DB_NOERROR;

    db_stream_node_t input_node1;
    db_stream_node_t window_node1;
    db_stream_node_t aggregate_node1;

    db_stream_node_t registration_node;
    db_stream_node_t stream_table_output_node;
    /*----------------------------------------------------------------*/

    printf("Initializing stream processing pipeline\n");


    /* Each queue must be large enough to keep up with the ingestion rate for all sensor samples. */
    static const size_t queue_row_count = 4 + kSensorCardinality * kSampleRateToProcessRateRatio;

    /* Get input from `sensor_samples` */
    do {
        Status = db_stream_create_queued_input(
            &input_node1,           /* [out] node */
            graph,                  /* graph */
            stream_env,             /* stream_env */
            "sensor_samples",       /* stream_name */
            DB_FOR_SYSTEM_TIME_ALL, /* flags */
            queue_row_count);       /* queue_row_count */
        /* Repeat until "sensor_samples" is registered by the ingestion task. */
    } while (Status == DB_ENOTABLE);
    /*----------------------------------------------------------------*/
    printf("  Create queued input from: %s\n", "sensor_samples");


    db_t db_conn = NULL;
    if (DB_SUCCESS(Status)) {
        /* Connect to the "main" database for time series output */
        Status = db_connect(&db_conn, "main", NULL, NULL, NULL);
        /*----------------------------------------------------------------*/
    }

    /* Output all samples for sensor 1 to a time series */
    if (DB_SUCCESS(Status)) {
        db_time_series_t samples_series;
        Status = db_open_time_series(&samples_series, db_conn, "sensor_samples", DB_COLTYPE_FLOAT32);

        if (DB_SUCCESS(Status)) {
            Status = db_stream_create_row_output(&input_node1, input_node1, &samples_writer_callback, samples_series);
        }
    }

    if (DB_SUCCESS(Status)) {
        /* Create a time window node with tumbling output: the most recent 1
         * second of data is refreshed every 1 second. */
        Status = db_stream_create_time_interval_window(
            &window_node1,
            input_node1,
            window_size_usec,
            window_slide_usec,
            max_rows_per_window);
        /*----------------------------------------------------------------*/

        printf("  Create window interval '%g' seconds\n"
               "          slide interval '%g' seconds\n",
               window_size_usec / 1000000.0,
               window_slide_usec / 1000000.0);
    }

    if (DB_SUCCESS(Status)) {
        /* Create an aggregate node that calculates a running average for each
         * measure ID.  Averages are recalculated each time the tumbling window
         * refreshes, which is 200 times per second per measure ID in this example.
         */

        // List of output fields for the Aggregate node
        static const db_aggregate_field_t aggr_fields[] = {
            // kInverseVarianceWeightingMeasureId: Group sensors for each physical measure
            { kSensorSamplesMeasureId,          DB_AGGREGATE_GROUP_BY,      "measure_id" },
            // kInverseVarianceWeightingSampleTime: Record the timestamp at the end of each tumbling window
            { -1,                               DB_AGGREGATE_END_TIMESTAMP, "sample_time" },
            // kInverseVarianceWeightingCombinedDistance_m: Calculate the sum over the current time window
            { kSensorSamplesWeightedDistance_m, DB_AGGREGATE_SUM,           "combined_distance_m" },
            // kInverseVarianceWeightingCombinedVariance: Calculate the sum over the current time window
            { kSensorSamplesInverseVariance,    DB_AGGREGATE_SUM,           "combined_variance" },
        };

        Status = db_stream_create_aggregates(
            &aggregate_node1,
            window_node1,
            aggr_fields,
            DB_ARRAY_DIM(aggr_fields));
        /*----------------------------------------------------------------*/

        printf("  Create aggregate: end_timestamp as sample_time,\n"
               "                    sum(distance_m * inverse_variance) as combined_distance_m\n"
               "                    sum(inverse_variance) as combined_variance\n"
               "                    group by measure_id\n");
    }

    if (DB_SUCCESS(Status)) {
        /* Register output to create the "inverse_variance_weighting" real-time view */
        Status = db_stream_register_output(
            &registration_node,
            aggregate_node1,
            stream_env,
            "inverse_variance_weighting"
            );
        /*----------------------------------------------------------------*/

        printf("  Register output: %s\n", "inverse_variance_weighting");
    }

    if (DB_SUCCESS(Status)) {
        Status = db_stream_create_time_series_output(
            &stream_table_output_node,
            registration_node,
            db_conn,
            kInverseVarianceWeightingMeasureId, /* key_field */
            100);                     /* max_cardinality */

        printf("  Create time series output\n");
    }

    if (DB_SUCCESS(Status)) {
        printf("Stream processing pipeline initialized\n");
    }
    else {
        fprintf(stderr,
            "Stream processing pipeline initialization failed: %s\n",
            dbs_get_error_info(Status).description);
    }

    *graph_conn = db_conn;

    return EXIT_SUCCESS;
}

#define kSeriesCount 4
static const char * time_series_names[kSeriesCount] = {
    "front_estimate_distance_m",
    "front_estimate_variance",
    "back_estimate_distance_m",
    "back_estimate_variance",
};

static db_time_series_t time_series_map[kSeriesCount] = { NULL };

void samples_writer_callback(db_stream_node_t node, void * pArg)
{
    db_time_series_t series = (db_time_series_t)pArg;

    const db_timestamp_usec_t event_time = db_stream_get_transaction_timestamp(node);

    if (event_time > 3 * 1000 * 1000) {
        return;
    }

    const float32_t distance_m = db_stream_get_float32(node, kSensorSamplesDistance_m);
    const uint32_t sensor_id = db_stream_get_float32(node, kSensorSamplesSensorId);

    if (sensor_id == 1) {
        db_time_series_put_float32(series, event_time, distance_m);
    }
}

void DbWriterCallback(db_stream_node_t node, void * pArg)
{
    const char tag = db_stream_get_tag(node);
    if (tag == '-') {
        // Ignore delete events
        return;
    }

    dbstatus_t Status = DB_NOERROR;
#if false
#define DATE_FMT_SIZE               30
    char FmtArea[DATE_FMT_SIZE];
#endif

    /* pArg not used, here... */
    pArg = pArg;

    /* Get useful information from stream */
    const db_timestamp_usec_t event_time = db_stream_get_transaction_timestamp(node);

    if (DB_SUCCESS(Status)) {
        const uint32_t measure_id = db_stream_get_uint32(node, kInverseVarianceWeightingMeasureId);
        const float32_t combined_distance_m = db_stream_get_float32(node, kInverseVarianceWeightingCombinedDistance_m);
        const float32_t combined_variance = db_stream_get_float32(node, kInverseVarianceWeightingCombinedVariance);

        const float32_t estimate_distance_m = combined_distance_m / combined_variance;
        const float32_t estimate_variance = 1 / combined_variance;
        if (measure_id == kMeasureFrontDistance) {
            Status = db_time_series_put_float32(time_series_map[0], event_time, estimate_distance_m);
            Status = db_time_series_put_float32(time_series_map[1], event_time, estimate_variance);
        }
        else {
            Status = db_time_series_put_float32(time_series_map[2], event_time, estimate_distance_m);
            Status = db_time_series_put_float32(time_series_map[3], event_time, estimate_variance);
        }

        db_timestamp_t timestamp;
        db_timestamp_from_usec(&timestamp, event_time);

#if false
        printf(
            "%c: "
            "measure_id=%2d, "
            "time=%d-%02u-%02u %02d:%02u:%02u.%06u, "
            "left estimate distance (m)=%g,"
            "left combined distance (m)=%g,"
            "left combined variance=%g\n",
            (char)tag,
            (int)measure_id,
            (int)timestamp.datetime.date.year,
            (unsigned)timestamp.datetime.date.month,
            (unsigned)timestamp.datetime.date.day,
            (unsigned)timestamp.datetime.time.hour,
            (unsigned)timestamp.datetime.time.minute,
            (unsigned)timestamp.datetime.time.second,
            (unsigned)timestamp.microsec,
            (double)estimate_distance_m,
            (double)combined_distance_m,
            (double)combined_variance);
#endif
    }
}


dbstatus_t db_stream_create_time_series_output(db_stream_node_t * output, db_stream_node_t input, db_t destination, db_fieldno_t key_field, uint32_t max_cardinality)
{
    dbstatus_t status;

    key_field = key_field;
    max_cardinality = max_cardinality;

    /* Open a series handle for each column. */
    for (size_t i = 0; i < kSeriesCount; ++i) {
        status = db_open_time_series(&time_series_map[i], destination, time_series_names[i], DB_COLTYPE_FLOAT32);
        if (DB_FAILED(status)) {
            break;
        }
    }

    /* Create the Output node */
    if (DB_SUCCESS(status)) {
        status = db_stream_create_row_output(output, input, &DbWriterCallback, NULL);
    }

    return status;
}

