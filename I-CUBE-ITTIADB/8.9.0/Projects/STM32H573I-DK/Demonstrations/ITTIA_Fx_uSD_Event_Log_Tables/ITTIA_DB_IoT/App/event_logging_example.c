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

/** @file event_logging_example.c
 *
 * Example program demonstrating the ITTIA DB C API.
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

#include "event_logging_example.h"
#include "event_logging.h"

int run_ittia_example(db_t db_conn)
{
    int result;

    result = create_event_logging_tables(db_conn);
    if (result != EXIT_SUCCESS) {
        return result;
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
        /* Initialize an event_sources row data structure */
        event_sources_row_t event_source;
        event_sources_row_t * data = &event_source;
        data->source_id = 1;
        (void)strncpy(data->hostname, "localhost", sizeof data->hostname);
        (void)strncpy(data->service, "service1", sizeof data->service);
        data->facility_code = 1;
        /*----------------------------------------------------------------*/

        result = insert_event_sources_row(db_conn, data);
        if (result != EXIT_SUCCESS) {
            return result;
        }
    }

    {
        /* Initialize an event_log row data structure */
        os_day_time_t current_time;
        os_day_time(&current_time);
        event_log_row_t event_log;
        event_log_row_t * data = &event_log;
        data->source_id = 1;
        data->event_time = current_time;
        data->severity_code = kSeverityInformational;
        (void)strncpy(data->message, "Starting service1", sizeof data->message);
        /*----------------------------------------------------------------*/

        result = insert_event_log_row(db_conn, data);
        if (result != EXIT_SUCCESS) {
            return result;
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

    print_event_log_table(db_conn);

    return EXIT_SUCCESS;
}
