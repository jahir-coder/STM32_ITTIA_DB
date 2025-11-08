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

/** @file industrial_drills-downsample.c
 */

#include "industrial_drills-downsample.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB tables */
//#include <ittia/db/db_tables.h>
/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>

/* Error names and descriptions */
#include "dbs_error_info.h"

#include "industrial_drills-drill_sensors.h"

int init_downsample(
    struct downsample_t * state,
    db_stream_environment_t stream_env,
	db_t db_conn)
{
    state->graph = NULL;

    dbstatus_t Status;
    Status = db_stream_create_graph(&state->graph, NULL, 0);

    /* Get input from `drill_sensors`, ignoring the `source_id` key */
    db_stream_node_t DownsampleInputNode;
    Status = db_stream_create_queued_input(
        &DownsampleInputNode,   /* [out] node */
        state->graph,           /* graph */
        stream_env,             /* stream_env */
        "drill_sensors",        /* stream_name */
        DB_FOR_SYSTEM_TIME_ALL, /* flags */
        100);                   /* queue_row_count */

    db_stream_node_t StreamWindowNode;
    db_stream_node_t StreamAggregateNode;
    db_stream_node_t StreamTableOutputNode;
    db_stream_node_t StreamTimeSeriesColumnsOutputNode;

    if (DB_SUCCESS(Status)) {
        /*
        * Create a time window node with tumbling output: the most recent 1 second of data
        * is refreshed every 1 second.
        */
        static const db_interval_t window_usec = 1000 * 1000;
        Status = db_stream_create_time_interval_window(
            &StreamWindowNode,
            DownsampleInputNode,
            window_usec,
            window_usec,
            1000);
    }

    if (DB_SUCCESS(Status)) {
        /*
        * Create an aggregate node that calculates a running average for each sensor ID.
        * Averages are recalculated each time the tumbling window refreshes, which is once
        * per second per sensor ID in this example.
        *
        * Count and sum aggregates are also calculated for more verbose output. These could
        * be omitted to reduce the storage overhead.
        */

        // List of output fields for the Aggregate node
        db_aggregate_field_t aggr_fields[] = {
            // kDownsampleSpindleId: Group by Sensor ID
            { kSpindleId,    DB_AGGREGATE_GROUP_BY,      "spindle_id" },
            // kDownsampleSampleTime: Record the timestamp at the end of each tumbling window
            { -1,            DB_AGGREGATE_END_TIMESTAMP, "sample_time" },
            // kDownsampleTemperatureC: Calculate the average value over the current time window
            { kTemperatureC, DB_AGGREGATE_AVERAGE,       "temperature_C" },
            // kDownsamplePressure_kPa: Calculate the average value over the current time window
            { kPressure_kPa, DB_AGGREGATE_AVERAGE,       "pressure_kPa" },
        };

        Status = db_stream_create_aggregates(
            &StreamAggregateNode,
            StreamWindowNode,
            aggr_fields,
            DB_ARRAY_DIM(aggr_fields));
    }

    /*
    * Record aggregate calculation results into a database table named "sensor_state".
    * Choose a policy to control how the results are saved.
    */

    db_table_output_policy_t policy;
    memset(&policy, 0, sizeof policy);

    /* With refresh policy, the `drill_state` table will contain one row per
     * active spindle_id. A spindle's row is deleted if it stops producing data
     * for more than 1 second. */
    policy.materialization_policy = DB_MATERIALIZE_REFRESH;

    if (DB_SUCCESS(Status)) {
        Status = db_stream_create_table_output(
            &StreamTableOutputNode,
            StreamAggregateNode,
            db_conn,
            "drill_state",
            DB_CREATE_OR_OVERWRITE,
            &policy,
            10);
    }

    /* With time series policy, the `drill_samples` table will contain one row
     * per sensor. The `sample_value` column will contain the lastest 10000
     * downsampled values for each spindle_id. */
    policy.materialization_policy = DB_MATERIALIZE_TIME_SERIES;
    policy.time_series_size = 10000;

    if (DB_SUCCESS(Status)) {
        Status = db_stream_create_table_output(
            &StreamTimeSeriesColumnsOutputNode,
            StreamTableOutputNode,
            db_conn,
            "drill_samples",
            DB_CREATE_OR_OVERWRITE,
            &policy,
            10);
    }

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot create `downsample` materialized view: %s\n",
            dbs_get_error_info(Status).description);
        destroy_downsample(state);
        return EXIT_FAILURE;
    }

    printf("Created `downsample` materialized view\n");
    return EXIT_SUCCESS;
}

void destroy_downsample(struct downsample_t * state)
{
    db_stream_free_graph(state->graph, NULL);
    state->graph = NULL;
}
