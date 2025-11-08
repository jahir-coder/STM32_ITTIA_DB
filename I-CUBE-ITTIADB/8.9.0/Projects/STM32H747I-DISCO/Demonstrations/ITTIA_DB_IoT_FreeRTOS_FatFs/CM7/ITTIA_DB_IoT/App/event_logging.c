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

/** @file event_log.c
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
/* Error names and descriptions */
#include "dbs_error_info.h"

#include "event_logging.h"


int create_event_logging_tables(db_t db_conn)
{
    /* Create tables */
    db_result_t result;

    for (int i = 0; i < DB_ARRAY_DIM(event_logging_tables); ++i) {
        result = db_create_table(
            db_conn,
            event_logging_tables[i].table_name,
            &event_logging_tables[i],
            0);
        for (int ii = 0; ii < event_logging_tables[i].nindexes; ++ii) {
            if (DB_OK == result) {
                result = db_create_index(
                    db_conn,
                    event_logging_tables[i].table_name,
                    event_logging_tables[i].indexes[ii].index_name,
                    &event_logging_tables[i].indexes[ii]);
            }
        }

        if (DB_FAIL == result) {
            fprintf(stderr,
                "Create table %s failed: %s\n",
                event_logging_tables[i].table_name,
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }
    printf("Created %d tables\n", (int)DB_ARRAY_DIM(event_logging_tables));
    /*----------------------------------------------------------------*/

    return EXIT_SUCCESS;
}

int insert_event_sources_row(db_t db_conn, event_sources_row_t * data)
{
    /* Insert a row into `event_sources` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "event_sources", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kEventSourcesSourceId,     DB_VARTYPE_SINT32,  data->source_id     ),
            DB_BIND_STR(kEventSourcesHostname,     DB_VARTYPE_ANSISTR, data->hostname      ),
            DB_BIND_STR(kEventSourcesService,      DB_VARTYPE_ANSISTR, data->service       ),
            DB_BIND_VAR(kEventSourcesFacilityCode, DB_VARTYPE_UINT8,   data->facility_code ),
        };
        db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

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

    return EXIT_SUCCESS;
}

int insert_event_log_row(db_t db_conn, event_log_row_t * data)
{
    /* Insert into `event_log` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "event_log", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kEventLogSourceId,     DB_VARTYPE_SINT32,         data->source_id     ),
            DB_BIND_VAR(kEventLogEventTime,    DB_VARTYPE_TIMESTAMP_USEC, data->event_time    ),
            DB_BIND_VAR(kEventLogSeverityCode, DB_VARTYPE_UINT8,          data->severity_code ),
            DB_BIND_STR(kEventLogMessage,      DB_VARTYPE_ANSISTR,        data->message       ),
        };
        db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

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

    return EXIT_SUCCESS;
}

int print_event_log_table(db_t db_conn)
{
    printf("Begin reading event log\n");

    /* Query `event_log` table */

    /* Open `event_log` table cursor */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "event_log", NULL);
    /*----------------------------------------------------------------*/
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Bind each `event_log` column to a local variable */
        int32_t source_id;
        db_timestamp_usec_t event_time;
        uint8_t severity_code;
        db_utf8_t message[400+1];
        db_len_t message_ind;

        db_bind_t binds[] = {
            DB_BIND_VAR    (kEventLogSourceId,     DB_VARTYPE_SINT32,         source_id                  ),
            DB_BIND_VAR    (kEventLogEventTime,    DB_VARTYPE_TIMESTAMP_USEC, event_time                 ),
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
        /*----------------------------------------------------------------*/

        if (DB_OK == result) {
            /* Position cursor before fetching rows */
            result = db_set_position(cursor, DB_SEEK_BEFORE_FIRST, 0, NULL);
            /*----------------------------------------------------------------*/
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
            /*----------------------------------------------------------------*/
            /* Commit the read transaction */
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
            /*----------------------------------------------------------------*/
            printf("Query read %d rows\n", (int)rows_fetched);
        }

        /* Release memory used to query the table */
        if (DB_FAIL == db_close_cursor(cursor)) {
            result = DB_FAIL;
        }
        /*----------------------------------------------------------------*/
    }

    if (DB_FAIL == result) {
        fprintf(stderr,
            "Read from event_log failed: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
