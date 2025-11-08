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

#include "industrial_drills-overheat_filter.h"

#include "industrial_drills-table-definitions.h"

#include <stdio.h>
#include <stdlib.h>

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB tables */
#include <ittia/db/db_tables.h>
/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>
/* Error names and descriptions */
#include "dbs_error_info.h"

#include "industrial_drills-drill_sensors.h"

static void overheat_filter_handler(db_stream_node_t node, void * arg);

int init_overheat_filter(
    struct overheat_filter_t * state,
    db_stream_environment_t stream_env,
	db_t db_conn,
    db_float32_t temperature_threshold
    )
{
    state->graph = NULL;
    state->db_conn = db_conn;
    state->insert_cursor = NULL;
    state->insert_row = NULL;

    /* Initialize shared state for `event_filter` callback */
    {
        state->insert_cursor = db_open_table_cursor(state->db_conn, "event_log", NULL);

        /* Bind table fields to C variables */
        db_bind_t param_binds[] = {
            DB_BIND_VAR(kEventLogSourceId,     DB_VARTYPE_SINT32,         state->source_id ),
            DB_BIND_VAR(kEventLogEventTime,    DB_VARTYPE_TIMESTAMP_USEC, state->event_time),
            DB_BIND_VAR(kEventLogSeverityCode, DB_VARTYPE_UINT8,          state->severity_code),
            DB_BIND_STR(kEventLogMessage,      DB_VARTYPE_ANSISTR,        state->message),
        };
        state->insert_row = db_alloc_row(param_binds, DB_ARRAY_DIM(param_binds));

        if (NULL == state->insert_cursor ||
            NULL == state->insert_row)
        {
            fprintf(stderr,
                "Cannot initialize table cursor for overheat_filter: %s\n",
                dbs_get_error_info(get_db_error()).description);
            destroy_overheat_filter(state);
            return EXIT_FAILURE;
        }

        /* Use a constant source_id for this stream */
        state->source_id = 1;

        printf("Initialized table for overheat_filter\n");
    }

    /* Initialize real-time view named `overheat_filter` as a stream processing graph */
    dbstatus_t status;
    status = db_stream_create_graph(&state->graph, NULL, 0);

    /* The graph will read input from the `drill_sensors` stream */
    db_stream_node_t stream_input_node;
    if (DB_SUCCESS(status)) {
        status = db_stream_create_queued_input(&stream_input_node, state->graph, stream_env, "drill_sensors", 0, 100);
    }

    /* The graph will filter input only when `temperature_C` >= `temperature_threshold` */
    db_stream_node_t stream_filter_node;
    if (DB_SUCCESS(status)) {
        status = db_stream_create_filter_float32(&stream_filter_node, stream_input_node, kTemperatureC, DB_SEEK_GREATER_OR_EQUAL, temperature_threshold);
    }

    /* The graph will put filtered output into a new stream named `overheat_filter`.
     * Do this before any database writes to ensure real-time behavior.  */
    db_stream_node_t stream_register_node;
    if (DB_SUCCESS(status)) {
        status = db_stream_register_output(&stream_register_node, stream_filter_node, stream_env, "overheat_filter");
    }

    /* The graph will insert into the `event_log` table through all callback function. */
    db_stream_node_t stream_output_node;
    if (DB_SUCCESS(status)) {
        status = db_stream_create_row_output(&stream_output_node, stream_register_node, &overheat_filter_handler, state);
    }

    if (DB_FAILED(status)) {
        fprintf(stderr,
            "Cannot create real-time view `overheat_filter`: %s\n",
            dbs_get_error_info(status).description);
        destroy_overheat_filter(state);
        return EXIT_FAILURE;
    }

    printf("Initialized real-time view `overheat_filter`\n");
    return EXIT_SUCCESS;
}

void destroy_overheat_filter(struct overheat_filter_t * state)
{
    db_stream_free_graph(state->graph, NULL);
    state->graph = NULL;

    (void)db_close_cursor(state->insert_cursor);
    state->insert_cursor = NULL;
    (void)db_free_row(state->insert_row);
    state->insert_row = NULL;

    state->db_conn = NULL;
}

/* Callback function for db_stream_create_row_output. Since this function is a
 * performance hot-spot, SQL statements are already prepared. */
static void overheat_filter_handler(db_stream_node_t node, void * arg)
{
    struct overheat_filter_t * state = (struct overheat_filter_t *)arg;
    const char tag = db_stream_get_tag(node);

    /* Choose a prepared SQL statement based on the event tag */
    const uint32_t spindle_id = db_stream_get_uint32(node, kSpindleId);
    switch (tag) {
        case '+': {
            /* Log the first event that exceeds the overheat threshold for a given `source_id` */
            /* Alert = 1: action must be taken immediately */
            state->severity_code = kSeverityAlert;
            snprintf(state->message, DB_ARRAY_DIM(state->message), "Overheating begins for spindle %u", (unsigned)spindle_id);
            break;
        }
        case '-': {
            /* Log the last event that exceeded the overheat threshold for a given `source_id` */
            /* Notice = 5: normal but significant condition */
            state->severity_code = kSeverityNotice;
            snprintf(state->message, DB_ARRAY_DIM(state->message), "Overheating ends for spindle %u", (unsigned)spindle_id);
            break;
        }
        default: {
            /* Ignore events between the first and last to exceed the threshold */
            return;
        }
    }

    /* Copy end_time from the stream and execute the insert */
    state->event_time = db_stream_get_timestamp_usec(node, kEndTime);
    if (DB_OK == db_insert(state->insert_cursor, state->insert_row, NULL, 0)) {
        (void)db_commit_tx(state->db_conn, DB_DEFAULT_COMPLETION);
    }
}
