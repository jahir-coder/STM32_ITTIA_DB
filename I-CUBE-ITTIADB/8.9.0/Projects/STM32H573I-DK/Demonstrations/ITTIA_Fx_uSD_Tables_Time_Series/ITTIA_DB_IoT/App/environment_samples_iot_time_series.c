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

/** @file environment_samples_iot_time_series.c
 *
 * Example program demonstrating the ITTIA DB C API.
 * 
 * This example shows how to:
 * 
 * - Create a new database file and open a connection
 * - Create the `environment_samples` table with time series columns
 * - Start an atomic write transaction
 *     - Insert into `environment_samples` table
 *     - Atomically commit new table content
 * - Read up to 10 rows from the `environment_samples` table
 *     - Update each time series column for source_id=1 at the current time
 *     - Update temperature_C time series column for source_id=2 at specific timestamps
 *     - Read the latest value of each temperature_C time series
 *     - Read all timestamp/value pairs from every time series
 */

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB tables */
#include <ittia/db/db_tables.h>

/* Error names and descriptions */
#include "dbs_error_info.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "environment_samples_iot_time_series.h"


/* Data structure for the `environment_samples` table */
typedef struct environment_samples_row_s {
    int32_t source_id;
    db_time_series_t temperature_C;
    db_time_series_t pressure_kPa;
    db_time_series_t humidity_gm3;
} environment_samples_row_t;
/*----------------------------------------------------------------*/

/* Define `environment_samples` table schema */

enum {
    kEnvironmentSamplesSourceId,
    kEnvironmentSamplesTemperatureC,
    kEnvironmentSamplesPressure_kPa,
    kEnvironmentSamplesHumidity_gm3,
};

static const db_fielddef_t environment_samples_table_fields[] = {
    { kEnvironmentSamplesSourceId,     "source_id",     DB_COLTYPE_SINT32,    0, 0, DB_NOT_NULL, 0 },
    { kEnvironmentSamplesTemperatureC, "temperature_C", DB_COLTYPE_TIME_SERIES,  1000, 0, DB_NULLABLE, 0 },
    { kEnvironmentSamplesPressure_kPa, "pressure_kPa",  DB_COLTYPE_TIME_SERIES, 90000, 0, DB_NULLABLE, 0 },
    { kEnvironmentSamplesHumidity_gm3, "humidity_gm3",  DB_COLTYPE_TIME_SERIES,    50, 0, DB_NULLABLE, 0 },
};

static const db_tabledef_t environment_samples_tabledef =
{
    DB_ALLOC_INITIALIZER(),
    DB_TABLETYPE_DEFAULT,
    "environment_samples",
    DB_ARRAY_DIM(environment_samples_table_fields),
    (db_fielddef_t*)environment_samples_table_fields,
    0, NULL,
    0, NULL
};
/*----------------------------------------------------------------*/

int run_ittia_example(db_t db_conn)
{
    {
        /* Create the `environment_samples` table with time series columns */
        db_result_t result;

        result = db_create_table(
            db_conn,
            environment_samples_tabledef.table_name,
            &environment_samples_tabledef,
            0);
        /*----------------------------------------------------------------*/

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Create table %s failed: %s\n",
                environment_samples_tabledef.table_name,
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }

        printf("Created the `environment_samples` table\n");
    }

    /* Start an atomic write transaction */
    if (DB_FAIL == db_begin_tx(db_conn, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT)) {
        fprintf(stderr,
            "Error starting database transaction: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }
    /*----------------------------------------------------------------*/
    printf("Started database transaction\n");

    {
        /* Insert into `environment_samples` table */
        db_result_t result = DB_OK;
        db_cursor_t cursor = db_open_table_cursor(db_conn, "environment_samples", NULL);
        if (NULL == cursor) {
            result = DB_FAIL;
        }

        if (DB_OK == result) {
            int32_t source_id;
            /* Associate each tag column with a local variable */
            db_bind_t binds[] = {
                DB_BIND_VAR(kEnvironmentSamplesSourceId, DB_VARTYPE_SINT32, source_id),
            };
            db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

            for (source_id = 1; source_id <= 3; ++source_id) {
                result = db_insert(cursor, row, NULL, 0);
                if (DB_FAIL == result) {
                    break;
                }
            }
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
    /*----------------------------------------------------------------*/
    printf("Committed database transaction\n");

    {
        /* Read up to 10 rows from the `environment_samples` table. */
        db_cursor_t table_cursor;
        table_cursor = db_open_table_cursor(db_conn, "environment_samples", NULL);

        /* Destination arrays for source_id numbers and time series locator handles */
        #define kRowSetSize 10
        int32_t          source_id_array    [kRowSetSize];
        db_time_series_t temperature_C_array[kRowSetSize];
        db_time_series_t pressure_kPa_array [kRowSetSize];
        db_time_series_t humidity_gm3_array [kRowSetSize];
        size_t           rows_fetched;

        db_result_t result;
        if (NULL == table_cursor) {
            result = DB_FAIL;
        }
        else {
            db_bind_t binds[] = {
                DB_BIND_VAR(kEnvironmentSamplesSourceId, DB_VARTYPE_SINT32, source_id_array[0]),
                DB_BIND_VAR(kEnvironmentSamplesTemperatureC, DB_VARTYPE_TIME_SERIES, temperature_C_array[0]),
                DB_BIND_VAR(kEnvironmentSamplesPressure_kPa, DB_VARTYPE_TIME_SERIES, pressure_kPa_array[0]),
                DB_BIND_VAR(kEnvironmentSamplesHumidity_gm3, DB_VARTYPE_TIME_SERIES, humidity_gm3_array[0]),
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
                "Reading environment_samples table failed: %s\n",
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }

        if (DB_OK == result) {
            /* Update each time series column for source_id=1 at the current time */
            /* All temperature_C time series were previously read into:
             *
             * int32_t          source_id_array    [rows_fetched];
             * db_time_series_t temperature_C_array[rows_fetched];
             */
            for (size_t i = 0; i < rows_fetched; ++i) {
                const int32_t source_id = source_id_array[i];
                const db_time_series_t temperature_C = temperature_C_array[i];
                const db_time_series_t pressure_kPa = pressure_kPa_array[i];
                const db_time_series_t humidity_gm3 = humidity_gm3_array[i];

                if (source_id != 1) {
                    continue;
                }

                // Add 1 minute to the base time
                os_day_time_t current_time;
                os_day_time(&current_time);
                db_timestamp_usec_t usec = current_time;

                dbstatus_t status;
                status = db_time_series_put_float32(temperature_C, usec, 20.8);
                if (DB_SUCCESS(status)) {
                    status = db_time_series_put_float32(pressure_kPa, usec, 101.2);
                }
                if (DB_SUCCESS(status)) {
                    status = db_time_series_put_float32(humidity_gm3, usec, 13.8);
                }

                if (DB_SUCCESS(status)) {
                    printf("Put a value into each time series at source_id=1\n");
                }

                if (DB_FAILED(status)) {
                    fprintf(stderr,
                        "Cannot put into time series: %s\n",
                        dbs_get_error_info(status).description);
                    return EXIT_FAILURE;
                }
            }
            /*----------------------------------------------------------------*/
        }

        if (DB_OK == result) {
            /* Update temperature_C time series column for source_id=2 at specific timestamps */
            /* All temperature_C time series were previously read into:
             *
             * int32_t          source_id_array    [rows_fetched];
             * db_time_series_t temperature_C_array[rows_fetched];
             */
            for (size_t i = 0; i < rows_fetched; ++i) {
                const int32_t source_id = source_id_array[i];
                const db_time_series_t temperature_C = temperature_C_array[i];

                if (source_id != 2) {
                    continue;
                }

                /* Start with timestamp '2022-01-01 00:00:00.000000' */
                static const db_timestamp_t kBaseTime = { { { 2022, 1, 1}, { 0, 0, 0 } }, 0 };

                // Add 1 minute to the base time
                db_timestamp_usec_t usec;
                db_timestamp_to_usec(&usec, &kBaseTime);

                dbstatus_t status;
                status = db_time_series_put_float32(temperature_C, usec + 1 * 1000000, 19.3);
                if (DB_SUCCESS(status)) {
                    status = db_time_series_put_float32(temperature_C, usec + 4 * 1000000, 20.1);
                }
                if (DB_SUCCESS(status)) {
                    status = db_time_series_put_float32(temperature_C, usec + 8 * 1000000, 22.4);
                }

                if (DB_SUCCESS(status)) {
                    printf("Put 3 values into temperature_C time series at source_id=2\n");
                }

                if (DB_FAILED(status)) {
                    fprintf(stderr,
                        "Cannot put into time series: %s\n",
                        dbs_get_error_info(status).description);
                    return EXIT_FAILURE;
                }
            }
            /*----------------------------------------------------------------*/
        }

        if (DB_OK == result) {
            /* Read the latest value of each temperature_C time series */
            /* All temperature_C time series were previously read into:
            *
            * sint32_t         source_id_array    [rows_fetched];
            * db_time_series_t temperature_C_array[rows_fetched];
            */
            printf("Latest values stored in each temperature_C time series:\n");
            for (size_t i = 0; i < rows_fetched; ++i) {
                const int32_t source_id = source_id_array[i];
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
                    printf("source_id=%d, temperature_C[]=%g, cardinality(temperature_C)=%d\n",
                        (int)source_id,
                        (double)value,
                        (int)cardinality);
                }
                else if (DB_SUCCESS(status)) {
                    printf("source_id=%d, temperature_C[]=null, cardinality(temperature_C)=%d\n", (int)source_id, (int)cardinality);
                }

                if (DB_FAILED(status)) {
                    fprintf(stderr,
                        "Cannot read latest time series value: %s\n",
                        dbs_get_error_info(status).description);
                    return EXIT_FAILURE;
                }
            }
            /*----------------------------------------------------------------*/
        }

        if (DB_OK == result) {
            /* Read all timestamp/value pairs from every time series */
            /* All temperature_C time series were previously read into:
            *
            * sint32_t         source_id_array    [rows_fetched];
            * db_time_series_t temperature_C_array[rows_fetched];
            * db_time_series_t pressure_kPa_array [rows_fetched];
            * db_time_series_t humidity_gm3_array [rows_fetched];
            */
            printf("All values stored in every time series:\n");
            for (size_t i = 0; i < rows_fetched; ++i) {
                const int32_t source_id = source_id_array[i];
                struct {
                    db_time_series_t handle;
                    const char * name;
                } time_series_list[] = {
                    { temperature_C_array[i], "temperature_C" },
                    { pressure_kPa_array[i], "pressure_kPa" },
                    { humidity_gm3_array[i], "humidity_gm3" },
                };

                for (size_t ii = 0; ii < DB_ARRAY_DIM(time_series_list); ++ii) {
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
                            time_series_list[ii].handle,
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
                            printf("source_id=%d, %s[timestamp '%d-%02u-%02u %02d:%02u:%02u.%06u']=%g\n",
                                (int)source_id,
                                time_series_list[ii].name,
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
            }
            /*----------------------------------------------------------------*/

            /* Close time series locator handles */
            /* All temperature_C time series were previously read into:
            *
            * db_time_series_t temperature_C_array[rows_fetched];
            * db_time_series_t pressure_kPa_array [rows_fetched];
            * db_time_series_t humidity_gm3_array [rows_fetched];
            */
            for (size_t i = 0; i < rows_fetched; ++i) {
                (void)db_close_time_series(temperature_C_array[i]);
                (void)db_close_time_series(pressure_kPa_array[i]);
                (void)db_close_time_series(humidity_gm3_array[i]);
                temperature_C_array[i] = NULL;
                pressure_kPa_array[i] = NULL;
                humidity_gm3_array[i] = NULL;
            }
            /*----------------------------------------------------------------*/
        }
    }

    return EXIT_SUCCESS;
}
