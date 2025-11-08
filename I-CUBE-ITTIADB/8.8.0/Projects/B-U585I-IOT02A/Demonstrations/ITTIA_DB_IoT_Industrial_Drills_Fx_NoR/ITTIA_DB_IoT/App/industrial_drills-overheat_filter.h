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

/** @file industrial_drills-overheat_filter.h
 */

#ifndef INDUSTRIAL_DRILLS_OVERHEAT_FILTER_H
#define INDUSTRIAL_DRILLS_OVERHEAT_FILTER_H

/* ITTIA DB database file storage */
#include <ittia/db/db_iot_storage.h>
/* ITTIA DB tables */
#include <ittia/db/db_tables.h>
/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>


struct overheat_filter_t {
    /* Stream processing graph that implements the filter */
    db_stream_graph_t graph;

    /* Database connection for overheat_filter_handler */
    db_t db_conn;
    /* Cursor and rows used by overheat_filter_handler */
    db_cursor_t insert_cursor;
    db_row_t insert_row;
    /* Row values used by overheat_filter_handler */
    int32_t source_id;
    db_timestamp_usec_t event_time;
    uint8_t severity_code;
    char message[50];
};


int init_overheat_filter(struct overheat_filter_t * state, db_stream_environment_t stream_env, db_t db_conn, db_float32_t temperature_threshold);

void destroy_overheat_filter(struct overheat_filter_t * state);

#endif // INDUSTRIAL_DRILLS_OVERHEAT_FILTER_H
