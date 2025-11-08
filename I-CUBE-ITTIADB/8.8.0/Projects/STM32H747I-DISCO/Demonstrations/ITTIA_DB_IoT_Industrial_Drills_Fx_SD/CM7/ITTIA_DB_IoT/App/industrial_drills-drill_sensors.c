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

/** @file industrial_drills-drill_sensors.c
 */

#include "industrial_drills-drill_sensors.h"

#include <stdio.h>
#include <stdlib.h>

/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>
/* Error names and descriptions */
#include "dbs_error_info.h"

int init_drill_sensors(
    struct drill_sensors_t * state,
    db_stream_environment_t stream_env)
{
    state->graph = NULL;
    dbstatus_t Status;
    Status = db_stream_create_graph(&state->graph, NULL, 0);

    if (DB_SUCCESS(Status)) {
        /* Create an input node for the `drill_sensors` stream */
        static const db_fielddef_t fields[] = {
            { kSpindleId,    "spindle_id",    DB_COLTYPE_UINT32,    0, 0, DB_NOT_NULL, NULL, 0 },
            { kStartTime,    "start_time",    DB_COLTYPE_TIMESTAMP, 0, 0, DB_NOT_NULL, NULL, 0 },
            { kEndTime,      "end_time",      DB_COLTYPE_TIMESTAMP, 0, 0, DB_NOT_NULL, NULL, 0 },
            { kTemperatureC, "temperature_C", DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 },
            { kPressure_kPa, "pressure_kPa",  DB_COLTYPE_FLOAT32,   0, 0, DB_NOT_NULL, NULL, 0 }
        };
        Status = db_stream_create_row_input(&state->input_node, state->graph, fields, DB_ARRAY_DIM(fields), kEndTime, kSpindleId);
        /*----------------------------------------------------------------*/
    }

    if (DB_SUCCESS(Status)) {
        /* Register output to create a real-time view */
        db_stream_node_t registration_node;
        Status = db_stream_register_output(&registration_node, state->input_node, stream_env, "drill_sensors");
    }
    /*----------------------------------------------------------------*/

    if (DB_FAILED(Status)) {
        fprintf(stderr,
            "Cannot create `drill_sensors` real-time stream: %s\n",
            dbs_get_error_info(Status).description);
        destroy_drill_sensors(state);
        return EXIT_FAILURE;
    }

    printf("Created `drill_sensors` real-time stream\n");
    return EXIT_SUCCESS;
}

void destroy_drill_sensors(struct drill_sensors_t * state)
{
    db_stream_free_graph(state->graph, NULL);
    state->graph = NULL;
}
