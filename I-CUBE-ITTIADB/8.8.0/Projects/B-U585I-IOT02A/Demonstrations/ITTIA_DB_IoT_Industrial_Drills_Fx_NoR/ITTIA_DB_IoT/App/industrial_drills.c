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

/** @file industrial_drills.c
 *
 * Command-line example program demonstrating the ITTIA DB C API.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB tables */
#include <ittia/db/db_tables.h>
/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>
/* Error names and descriptions */
#include "dbs_error_info.h"

/* ITTIA portable multi-threading API */
#include <ittia/os/os_thread.h>

#include "industrial_drills-table-definitions.h"
#include "industrial_drills-drill_sensors.h"
#include "industrial_drills-downsample.h"
#include "industrial_drills-overheat_filter.h"

// Number of seconds to run the example main loop
static const int kExampleRunSeconds = 5;


static int print_drill_samples_table(db_t db_conn);

int run_ittia_example(db_t db_conn)
{
    /* Create tables */
    db_result_t result;

    for (int i = 0; i < DB_ARRAY_DIM(tables); ++i) {
        result = db_create_table(db_conn, tables[i].table_name, &tables[i], 0);
        for (int ii = 0; ii < tables[i].nindexes; ++ii) {
            if (DB_OK == result) {
                result = db_create_index(db_conn, tables[i].table_name, tables[i].indexes[ii].index_name, &tables[i].indexes[ii]);
            }
        }

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Create table %s failed: %s\n",
                tables[i].table_name,
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }
    printf("Created %d tables\n", (int)DB_ARRAY_DIM(tables));
    /*----------------------------------------------------------------*/

    /* Start an atomic write transaction */
    if (DB_FAIL == db_begin_tx(db_conn, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT)) {
        fprintf(stderr,
            "Error starting database transaction: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }
    printf("Started database transaction\n");

    {
        /* Insert 'drill_monitor' into `event_sources` table */
        db_cursor_t cursor = db_open_table_cursor(db_conn, "event_sources", NULL);
        if (NULL == cursor) {
            result = DB_FAIL;
        }

        if (DB_OK == result) {
            /* Associate each column with a local variable */
            int32_t source_id;
            char hostname[256+1];
            char service[256+1];
            uint8_t facility_code;

            db_bind_t binds[] = {
                DB_BIND_VAR(kEventSourcesSourceId,     DB_VARTYPE_SINT32,  source_id     ),
                DB_BIND_STR(kEventSourcesHostname,     DB_VARTYPE_ANSISTR, hostname      ),
                DB_BIND_STR(kEventSourcesService,      DB_VARTYPE_ANSISTR, service       ),
                DB_BIND_VAR(kEventSourcesFacilityCode, DB_VARTYPE_UINT8,   facility_code ),
            };
            db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

            source_id = 1;
            (void)strncpy(hostname, "localhost", sizeof hostname);
            (void)strncpy(service, "drill_monitor", sizeof service);
            facility_code = 1;

            result = db_insert(cursor, row, NULL, 0);
            (void)db_free_row(row);

            /* Release memory used to access the table */
            if (DB_FAIL == db_close_cursor(cursor)) {
                result = DB_FAIL;
            }
        }
        /*----------------------------------------------------------------*/

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Insert failed: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }

    {
        /* Insert into `event_log` table */
        db_cursor_t cursor = db_open_table_cursor(db_conn, "event_log", NULL);

        // Insert
        if (NULL == cursor) {
            result = DB_FAIL;
        }

        if (DB_OK == result) {
            /* Associate each column with a local variable */
            int32_t source_id = 1;
            db_timestamp_usec_t event_time = 0;
            uint8_t severity_code = 0;
            char message[400+1];

            db_bind_t binds[] = {
                DB_BIND_VAR(kEventLogSourceId,     DB_VARTYPE_SINT32,         source_id     ),
                DB_BIND_VAR(kEventLogEventTime,    DB_VARTYPE_TIMESTAMP_USEC, event_time    ),
                DB_BIND_VAR(kEventLogSeverityCode, DB_VARTYPE_UINT8,          severity_code ),
                DB_BIND_STR(kEventLogMessage,      DB_VARTYPE_ANSISTR,        message       ),
            };
            db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

            os_day_time_t current_time;
            os_day_time(&current_time);

            source_id = 1;
            event_time = current_time;
            severity_code = kSeverityInformational;
            (void)strncpy(message, "Starting drill 1", sizeof message);

            result = db_insert(cursor, row, NULL, 0);
            (void)db_free_row(row);

            /* Release memory used to access the table */
            if (DB_FAIL == db_close_cursor(cursor)) {
                result = DB_FAIL;
            }
        }
        /*----------------------------------------------------------------*/

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Insert failed: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }

    /* Atomically commit new table content */
    if (DB_FAIL == db_commit_tx(db_conn, DB_DEFAULT_COMPLETION)) {
        fprintf(stderr,
            "Error committing database transaction: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }
    printf("Committed database transaction\n");

    /* Initialize stream processing pipeline for this thread */
    db_stream_environment_t stream_env;
    struct drill_sensors_t drill_sensors;
    struct downsample_t downsample;
    struct overheat_filter_t overheat_filter;
    {
        dbstatus_t Status;
        Status = db_stream_create_environment(&stream_env);

        if (DB_FAILED(Status)) {
            fprintf(stderr,
                "Create stream environment failed: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }

        if (EXIT_SUCCESS != init_drill_sensors(&drill_sensors, stream_env)) {
            return EXIT_FAILURE;
        }
        if (EXIT_SUCCESS != init_downsample(&downsample, stream_env, db_conn)) {
            return EXIT_FAILURE;
        }
        /* Initialize `overheat_filter` real-time view */
        static const db_float32_t overheat_threshold = 75.0;
        if (EXIT_SUCCESS != init_overheat_filter(&overheat_filter, stream_env, db_conn, overheat_threshold)) {
            return EXIT_FAILURE;
        }
    }
    /*--------------------------------------------------------------------*/

    {
        /* Simulate, process, and query real-time sensor data */
        printf("Begin main processing loop\n");

        /* Prepare to query the `drill_state` table */

        dbstatus_t Status;
        size_t row_count = 0;

        /*
        * Bind the table fields created by the db_aggregate_field_t list
        * to a local struct array variable.
        */
        struct {
            uint32_t spindle_id;
            db_timestamp_usec_t sample_time;
            db_float32_t temperature_C;
            db_float32_t pressure_kPa;
        } rows[32];
        db_bind_t binds[] = {
            DB_BIND_VAR(kDownsampleSpindleId,    DB_VARTYPE_UINT32,  rows[0].spindle_id),
            DB_BIND_VAR(kDownsampleSampleTime,   DB_VARTYPE_TIMESTAMP_USEC, rows[0].sample_time),
            DB_BIND_VAR(kDownsampleTemperatureC, DB_VARTYPE_FLOAT32, rows[0].temperature_C),
            DB_BIND_VAR(kDownsamplePressure_kPa, DB_VARTYPE_FLOAT32, rows[0].pressure_kPa),
        };

        db_cursor_t drill_state_table;
        drill_state_table = db_open_table_cursor(db_conn, "drill_state", NULL);
        if (drill_state_table == NULL) {
            fprintf(stderr,
                "Cannot open table: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }

        /* Initialize table cursor with row-wise array bindings */
        if (DB_OK != db_bind_columns(drill_state_table, binds, DB_ARRAY_DIM(binds), DB_ARRAY_DIM(rows), sizeof(rows[0]), &row_count)) {
            fprintf(stderr,
                "Cannot bind columns: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
        /*----------------------------------------------------------------*/

        /* Process data for spindle IDs 1, 2 and 3 at a variable rate. */

        os_day_time_t current_time;
        os_day_time(&current_time);

        static const os_wait_time_t sensor_delay_max = WAIT_MILLISEC(500);
        static const os_wait_time_t sensor_delay_min = WAIT_MILLISEC(50);
        static const os_wait_time_t sensor_delay_step = WAIT_MILLISEC(10);
        uint32_t sensor_delay = sensor_delay_max;

        uint32_t spindle_id = 1;
        db_float32_t temperature_value_C = 65.00;
        db_float32_t pressure_value_kPa = 950.00;

        db_timestamp_usec_t start_time;
        db_timestamp_usec_t end_time = current_time;

        // Iterate until kExampleRunSeconds seconds have elapsed
        os_day_time_t stop_time = current_time + kExampleRunSeconds * OS_DAY_TIME_PREC;
        int sample_count = 0;
        while (true)
        {
            /* Set timestamps for stream processing */
            start_time = end_time;
            end_time += sensor_delay * 1000;

            /* Increase sample rate slightly */
            sensor_delay -= sensor_delay_step;
            if (sensor_delay < sensor_delay_min) {
                sensor_delay = sensor_delay_max;
            }

            /* Write data in stream...
            Insert data every 500 ms for Source Id = 1 only. */
            printf("Process Spindle: %lu - Value: %5.2f\n",
                   (unsigned long)spindle_id, temperature_value_C);
            fflush(stdout);

            /* Prepare and store data */
            db_stream_set_uint32(drill_sensors.input_node, kSpindleId, spindle_id);
            db_stream_set_timestamp_usec(drill_sensors.input_node, kStartTime, start_time);
            db_stream_set_timestamp_usec(drill_sensors.input_node, kEndTime, end_time);
            db_stream_set_float32(drill_sensors.input_node, kTemperatureC, temperature_value_C);
            db_stream_set_float32(drill_sensors.input_node, kPressure_kPa, pressure_value_kPa);
            Status = db_stream_process(drill_sensors.input_node);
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
            ++spindle_id;
            if (spindle_id > 3) {
                spindle_id = 1;
            }

            /* Process the `downsample` real-time view in this thread, without blocking */

            db_stream_finish_processing(downsample.graph);
            Status = db_stream_process_queued_input(downsample.graph);
            if (DB_FAILED(Status)) {
                fprintf(stderr,
                    "Cannot process stream queues: %s\n",
                    dbs_get_error_info(Status).description);
            }

            /* Process the `overheat_filter` real-time view in this thread, without blocking */

            db_stream_finish_processing(overheat_filter.graph);
            Status = db_stream_process_queued_input(overheat_filter.graph);
            if (DB_FAILED(Status)) {
                fprintf(stderr,
                    "Cannot process stream queues: %s\n",
                    dbs_get_error_info(Status).description);
            }

            /* Query the `drill_state` table */

            row_count = 0;

            (void)db_begin_tx(db_conn, 0);
            if (DB_OK != db_fetch_scroll(drill_state_table, DB_SEEK_FIRST, 0, NULL)) {
                Status = get_db_error();
                if (Status != DB_ENOMOREDATA) {
                    fprintf(stderr,
                        "Cannot fetch table data: %s\n",
                        dbs_get_error_info(Status).description);
                    return EXIT_FAILURE;
                }
            }
            (void)db_commit_tx(db_conn, 0);

            for (size_t i = 0; i < row_count; ++i) {
                db_timestamp_t timestamp;
                db_timestamp_from_usec(&timestamp, rows[i].sample_time);
                printf("Read Spindle: %lu - End Time: %d-%02u-%02u %02d:%02u:%02u.%06u - Average Temperature: %5.2f degrees C - Average Pressure: %5.2f kPa\n",
                    (unsigned long)rows[i].spindle_id,
                    (int)timestamp.datetime.date.year,
                    (unsigned)timestamp.datetime.date.month,
                    (unsigned)timestamp.datetime.date.day,
                    (unsigned)timestamp.datetime.time.hour,
                    (unsigned)timestamp.datetime.time.minute,
                    (unsigned)timestamp.datetime.time.second,
                    (unsigned)timestamp.microsec,
                    rows[i].temperature_C, rows[i].pressure_kPa);
            }
            fflush(stdout);

            // Run loop until stop time
            ++sample_count;
            if (sample_count % 100 == 0) {
                os_day_time(&current_time);
                if (current_time >= stop_time) {
                    break;
                }
            }
            /*------------------------------------------------------------*/
        }

        /* Close the table previously opened */
        (void)db_close_cursor(drill_state_table);

        printf("End main processing loop: %d samples processed\n", sample_count);
    }

    print_drill_samples_table(db_conn);

    {
        printf("Begin reading event log\n");

        /* Query `event_log` table */

        db_cursor_t cursor = db_open_table_cursor(db_conn, "event_log", NULL);

        // Insert
        if (NULL == cursor) {
            result = DB_FAIL;
        }

        if (DB_OK == result) {
            /* Associate each column with a local variable */
            int32_t source_id;
            db_timestamp_usec_t event_time;
            //char time_str[30];
            uint8_t severity_code;
            db_utf8_t message[400+1];
            db_len_t message_ind;

            db_bind_t binds[] = {
                DB_BIND_VAR    (kEventLogSourceId,     DB_VARTYPE_SINT32,         source_id                  ),
                DB_BIND_VAR    (kEventLogEventTime,    DB_VARTYPE_TIMESTAMP_USEC, event_time                 ),
                //DB_BIND_STR    (kEventLogEventTime,    DB_VARTYPE_ANSISTR,        time_str                   ),
                DB_BIND_VAR    (kEventLogSeverityCode, DB_VARTYPE_UINT8,          severity_code              ),
                DB_BIND_STR_IND(kEventLogMessage,      DB_VARTYPE_ANSISTR,        message,      &message_ind ),
            };

            result = db_bind_columns(
                cursor,               // Cursor handle
                binds,                // Column bindings array
                DB_ARRAY_DIM(binds),  // Evaluates to `4`
                1,                    // Use single-row binding
                0,                    // Ignored for single-row binding
                NULL);

            if (DB_OK == result) {
                result = db_set_position(cursor, DB_SEEK_BEFORE_FIRST, 0, NULL);
            }

            if (DB_OK == result) {
                /* Read query results, one row at a time */
                size_t rows_fetched = 0;
                while (DB_OK == db_fetch_scroll(cursor, DB_SEEK_NEXT, 0, NULL))
                {
                    db_timestamp_t timestamp;
                    db_timestamp_from_usec(&timestamp, event_time);
                    printf("source_id=%d, event_time=%d-%02u-%02u %02d:%02u:%02u.%06u, severity_code=%d, message=%*s\n",
                        (int)source_id,
                        (int)timestamp.datetime.date.year,
                        (unsigned)timestamp.datetime.date.month,
                        (unsigned)timestamp.datetime.date.day,
                        (unsigned)timestamp.datetime.time.hour,
                        (unsigned)timestamp.datetime.time.minute,
                        (unsigned)timestamp.datetime.time.second,
                        (unsigned)timestamp.microsec,
						(int)severity_code,
                        (size_t)message_ind, message);
                    ++rows_fetched;
                }
                (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
                printf("Query read %d rows\n", (int)rows_fetched);
            }

            /* Release memory used to access the table */
            if (DB_FAIL == db_close_cursor(cursor)) {
                result = DB_FAIL;
            }
        }
        /*----------------------------------------------------------------*/

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Read from event_log failed: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }

    {
        /* Stop running `overheat_filter` real-time view */
        destroy_overheat_filter(&overheat_filter);

        /* Stop running `drill_sensors` real-time view */
        destroy_drill_sensors(&drill_sensors);

        /* Release stream environment, only after all related graphs are destroyed */
        db_stream_free_environment(stream_env);

        /*----------------------------------------------------------------*/
    }

    return EXIT_SUCCESS;
}

int print_drill_samples_table(db_t db_conn)
{
    /* Read up to 10 rows from the `drill_samples` table. */
    db_cursor_t table_cursor;
    table_cursor = db_open_table_cursor(db_conn, "drill_samples", NULL);

    /* Destination arrays for spindle_id numbers and time series locator handles */
    #define kRowSetSize 10
    uint32_t         spindle_id_array   [kRowSetSize];
    db_time_series_t temperature_C_array[kRowSetSize];
    size_t           rows_fetched;

    db_result_t result;
    if (NULL == table_cursor) {
        result = DB_FAIL;
    }
    else {
        db_bind_t binds[] = {
            DB_BIND_VAR(kDownsampleSpindleId, DB_VARTYPE_UINT32, spindle_id_array[0]),
            DB_BIND_VAR(kDownsampleTemperatureC, DB_VARTYPE_TIME_SERIES, temperature_C_array[0]),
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

        /* Release memory used to access the table */
        if (DB_FAIL == db_close_cursor(table_cursor)) {
            result = DB_FAIL;
        }
    }
    /*----------------------------------------------------------------*/

    if (DB_FAIL == result) {
        fprintf(stderr,
            "Reading drill_samples table failed: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }

    if (DB_OK == result) {
        /* Read the latest value of each temperature_C time series */
        /* All temperature_C time series were previously read into:
         *
         * uint32_t         spindle_id_array   [rows_fetched];
         * db_time_series_t temperature_C_array[rows_fetched];
         */
        for (size_t i = 0; i < rows_fetched; ++i) {
            const uint32_t spindle_id = spindle_id_array[i];
            const db_time_series_t temperature_C = temperature_C_array[i];

            /* Read the number of timestamp/value pairs in the series. */
            dbstatus_t status;
            int64_t cardinality;
            status = db_time_series_get_cardinality(temperature_C, &cardinality);

            db_timestamp_usec_t timestamp;
            db_float32_t value;
            if (DB_SUCCESS(status) && cardinality > 0) {
                /* Read the current value of the series */
                status = db_time_series_get_float32(temperature_C, &timestamp, &value);
            }

            if (DB_SUCCESS(status) && cardinality > 0) {
                printf("spindle_id=%d, temperature_C[]=%g, cardinality(temperature_C)=%d\n",
                    (int)spindle_id,
                    (double)value,
                    (int)cardinality);
            }
            else if (DB_SUCCESS(status)) {
                printf("spindle_id=%d, temperature_C[]=null, cardinality(temperature_C)=%d\n", (int)spindle_id, (int)cardinality);
            }

            if (DB_FAILED(status)) {
                fprintf(stderr,
                    "Cannot read latest time series value: %s\n",
                    dbs_get_error_info(status).description);
                return EXIT_FAILURE;
            }
        }
        /*----------------------------------------------------------------*/

        /* Read all timestamp/value pairs of each temperature_C time series */
        /* All temperature_C time series were previously read into:
         *
         * uint32_t         spindle_id_array   [rows_fetched];
         * db_time_series_t temperature_C_array[rows_fetched];
         */
        for (size_t i = 0; i < rows_fetched; ++i) {
            const uint32_t spindle_id = spindle_id_array[i];
            const db_time_series_t temperature_C = temperature_C_array[i];

        #define kArraySize 10
            dbstatus_t value_count;
            db_timestamp_usec_t end_time = DB_MAX_TIMESTAMP_USEC;
            db_timestamp_usec_t next_begin_time = DB_MIN_TIMESTAMP_USEC;
            /* Read the latest new rows */
            do {
                db_timestamp_usec_t timestamp_array[kArraySize];
                db_float32_t        value_array[kArraySize];

                db_timestamp_usec_t begin_time = next_begin_time;
                // Read timestamp/value pairs between begin_time and end_time
                value_count = db_query_time_series_range_float32(
                    temperature_C,
                    begin_time,      // start timestamp, inclusive
                    end_time,        // end timestamp, exclusive
                    timestamp_array, // [out] destination for timestamp data
                    value_array,     // [out] destination for value data
                    kArraySize,      // maximum number of timestamp/value pairs to read
                    &next_begin_time // [out] start timestamp for next batch, if successful
                );

                // Print timestamp/value pairs
                for (int k = 0; k < value_count; ++k) {
                    db_timestamp_t timestamp;
                    db_timestamp_from_usec(&timestamp, timestamp_array[k]);
                    printf("spindle_id=%d, temperature_C[timestamp '%d-%02u-%02u %02d:%02u:%02u.%06u']=%g\n",
                        (int)spindle_id,
                        (int)timestamp.datetime.date.year,
                        (unsigned)timestamp.datetime.date.month,
                        (unsigned)timestamp.datetime.date.day,
                        (unsigned)timestamp.datetime.time.hour,
                        (unsigned)timestamp.datetime.time.minute,
                        (unsigned)timestamp.datetime.time.second,
                        (unsigned)timestamp.microsec,
                        (double)value_array[k]);
                }

                // Iterate to read next batch of timestamp/value pairs
            } while (DB_SUCCESS(value_count) && value_count == kArraySize);

            if (DB_FAILED(value_count)) {
                fprintf(stderr,
                    "Cannot read time series: %s\n",
                    dbs_get_error_info(value_count).description);
                return EXIT_FAILURE;
            }
        }
        /*----------------------------------------------------------------*/

        /* Close time series locator handles */
        /* All temperature_C time series were previously read into:
         *
         * db_time_series_t temperature_C_array[rows_fetched];
         */
        for (size_t i = 0; i < rows_fetched; ++i) {
            (void)db_close_time_series(temperature_C_array[i]);
            temperature_C_array[i] = NULL;
        }
        /*----------------------------------------------------------------*/
    }
    return EXIT_SUCCESS;
}
