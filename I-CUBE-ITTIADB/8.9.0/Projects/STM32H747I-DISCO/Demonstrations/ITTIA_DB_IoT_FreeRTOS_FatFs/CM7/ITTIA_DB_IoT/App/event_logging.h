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

/** @file industrial_drills-table-definitions.c
 *
 * Table definitions for the ITTIA industrial drills example.
 */

/* ITTIA DB tables */
#include <ittia/db/db_tables.h>


/* Data structure for the `event_sources` table */
typedef struct event_sources_row_s {
    int32_t source_id;
    char hostname[256+1];
    char service[256+1];
    uint8_t facility_code;
} event_sources_row_t;
/*----------------------------------------------------------------*/

/* Define `event_sources` table schema */

enum {
    kEventSourcesSourceId,
    kEventSourcesHostname,
    kEventSourcesService,
    kEventSourcesFacilityCode,
};

static const db_fielddef_t event_sources_table_fields[] = {
    { kEventSourcesSourceId,     "source_id",     DB_COLTYPE_SINT32,    0, 0, DB_NOT_NULL, 0 },
    { kEventSourcesHostname,     "hostname",      DB_COLTYPE_ANSISTR, 256, 0, DB_NOT_NULL, 0 },
    { kEventSourcesService,      "service",       DB_COLTYPE_ANSISTR, 256, 0, DB_NOT_NULL, 0 },
    { kEventSourcesFacilityCode, "facility_code", DB_COLTYPE_UINT8,     0, 0, DB_NOT_NULL, 0 },
};

static const db_indexfield_t event_sources_pk_index_fields[] =
{
    { kEventSourcesSourceId, 0 },
};

static const db_indexfield_t event_sources_ix1_index_fields[] =
{
    { kEventSourcesHostname, 0 },
    { kEventSourcesService, 0 },
};

static const db_indexdef_t event_sources_table_indexes[] =
{
    { DB_ALLOC_INITIALIZER(),       /* db_alloc */
      DB_INDEXTYPE_DEFAULT,         /* index_type */
      "PK",                         /* index_name */
      DB_PRIMARY_INDEX,             /* index_mode */
      DB_ARRAY_DIM(event_sources_pk_index_fields),    /* nfields */
      (db_indexfield_t*)event_sources_pk_index_fields /* fields */
    },
    { DB_ALLOC_INITIALIZER(),       /* db_alloc */
      DB_INDEXTYPE_DEFAULT,         /* index_type */
      "IX1",                        /* index_name */
      DB_UNIQUE_INDEX,              /* index_mode */
      DB_ARRAY_DIM(event_sources_pk_index_fields),    /* nfields */
      (db_indexfield_t*)event_sources_ix1_index_fields /* fields */
    },
};
/*----------------------------------------------------------------*/

/* Data structure for the `event_log` table */
typedef struct event_log_row_s {
    int32_t source_id;
    db_timestamp_usec_t event_time;
    uint8_t severity_code;
    char message[400+1];
} event_log_row_t;
/*----------------------------------------------------------------*/

/* Define `event_log` table schema */

enum {
    kEventLogSourceId,
    kEventLogEventTime,
    kEventLogSeverityCode,
    kEventLogMessage,
};

static const db_fielddef_t event_log_table_fields[] = {
    { kEventLogSourceId,     "source_id",     DB_COLTYPE_SINT32,      0, 0, DB_NOT_NULL, 0 },
    { kEventLogEventTime,    "event_time",    DB_COLTYPE_TIMESTAMP,   0, 0, DB_NOT_NULL, 0 },
    { kEventLogSeverityCode, "severity_code", DB_COLTYPE_UINT8,       0, 0, DB_NOT_NULL, 0 },
    { kEventLogMessage,      "message",       DB_COLTYPE_ANSISTR,   400, 0, DB_NOT_NULL, 0 },
};

/* RFC5424 severity levels */
enum {
    kSeverityEmergency = 0,     /* system is unusable */
    kSeverityAlert = 1,         /* action must be taken immediately */
    kSeverityCritical = 2,      /* critical conditions */
    kSeverityError = 3,         /* error conditions */
    kSeverityWarning = 4,       /* warning conditions */
    kSeverityNotice = 5,        /* normal but significant condition */
    kSeverityInformational = 6, /* informational messages */
    kSeverityDebug = 7,         /* debug-level messages */
};


static const db_indexfield_t event_log_pk_index_fields[] =
{
    { kEventLogSourceId, 0 },
    { kEventLogEventTime, 0 },
};

static const db_indexdef_t event_log_table_indexes[] =
{
    { DB_ALLOC_INITIALIZER(),       /* db_alloc */
      DB_INDEXTYPE_DEFAULT,         /* index_type */
      "PK",                         /* index_name */
      DB_PRIMARY_INDEX,             /* index_mode */
      DB_ARRAY_DIM(event_log_pk_index_fields),    /* nfields */
      (db_indexfield_t*)event_log_pk_index_fields /* fields */
    },
};
/*----------------------------------------------------------------*/

/* Table definitions array. */

static const db_tabledef_t event_logging_tables[] =
{
    { DB_ALLOC_INITIALIZER(),
      DB_TABLETYPE_DEFAULT,
      "event_sources",
      DB_ARRAY_DIM(event_sources_table_fields),
      (db_fielddef_t*)event_sources_table_fields,
      DB_ARRAY_DIM(event_sources_table_indexes),
      (db_indexdef_t*)event_sources_table_indexes,
      0, NULL
    },
    { DB_ALLOC_INITIALIZER(),
      DB_TABLETYPE_DEFAULT,
      "event_log",
      DB_ARRAY_DIM(event_log_table_fields),
      (db_fielddef_t*)event_log_table_fields,
      DB_ARRAY_DIM(event_log_table_indexes),
      (db_indexdef_t*)event_log_table_indexes,
      0, NULL
    },
};
/*----------------------------------------------------------------*/

int create_event_logging_tables(db_t db_conn);
int insert_event_sources_row(db_t db_conn, event_sources_row_t * data);
int insert_event_log_row(db_t db_conn, event_log_row_t * data);
int print_event_log_table(db_t db_conn);
