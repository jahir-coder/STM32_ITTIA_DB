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

/** @file access_control_tables_schema.h
 *
 * Table definitions for building access control.
 */

/* ITTIA DB tables */
#include <ittia/db/db_tables.h>


/* Define `person` table schema */

static const db_fieldno_t kPERSON_PERSON_ID = 0;
static const db_fieldno_t kPERSON_NAME = 1;
static const db_fieldno_t kPERSON_EMAIL = 2;

static const db_fielddef_t person_table_fields[] = {
    { kPERSON_PERSON_ID, "person_id", DB_COLTYPE_ANSISTR, 36, 0, DB_NOT_NULL, NULL, 0 },
    { kPERSON_NAME, "name", DB_COLTYPE_UTF8STR, 32, 0, DB_NOT_NULL, NULL, 0 },
    { kPERSON_EMAIL, "email", DB_COLTYPE_UTF8STR, 32, 0, DB_NULLABLE, NULL, 0 }
};
static const db_indexfield_t person_pk_index_fields[] = {
    { kPERSON_PERSON_ID, 0 }
};
static const db_indexfield_t person_ix1_index_fields[] = {
    { kPERSON_EMAIL, 0 }
};
static const db_indexdef_t person_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(person_pk_index_fields),
        (db_indexfield_t*)person_pk_index_fields,
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "IX1",
        DB_UNIQUE_INDEX,
        DB_ARRAY_DIM(person_ix1_index_fields),
		(db_indexfield_t*)person_ix1_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Define `zone` table schema */

static const db_fieldno_t kZONE_ZONE_ID = 0;
static const db_fieldno_t kZONE_NAME = 1;
static const db_fieldno_t kZONE_DESCRIPTION = 2;

static const db_fielddef_t zone_table_fields[] = {
    { kZONE_ZONE_ID, "zone_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kZONE_NAME, "name", DB_COLTYPE_UTF8STR, 32, 0, DB_NOT_NULL, NULL, 0 },
    { kZONE_DESCRIPTION, "description", DB_COLTYPE_ANSISTR, 128, 0, DB_NULLABLE, NULL, 0 }
};
static const db_indexfield_t zone_pk_index_fields[] = {
    { kZONE_ZONE_ID, 0 }
};
static const db_indexdef_t zone_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(zone_pk_index_fields),
		(db_indexfield_t*)zone_pk_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Define `access_rule` table schema */

static const db_fieldno_t kACCESS_RULE_PERSON_ID = 0;
static const db_fieldno_t kACCESS_RULE_ZONE_ID = 1;
static const db_fieldno_t kACCESS_RULE_RULE_NUMBER = 2;
static const db_fieldno_t kACCESS_RULE_VALID_NOT_BEFORE = 3;
static const db_fieldno_t kACCESS_RULE_VALID_NOT_AFTER = 4;
static const db_fieldno_t kACCESS_RULE_ALLOW_ACCESS = 5;

static const db_fielddef_t access_rule_table_fields[] = {
    { kACCESS_RULE_PERSON_ID, "person_id", DB_COLTYPE_ANSISTR, 36, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_RULE_ZONE_ID, "zone_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_RULE_RULE_NUMBER, "rule_number", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_RULE_VALID_NOT_BEFORE, "valid_not_before", DB_COLTYPE_DATETIME, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_RULE_VALID_NOT_AFTER, "valid_not_after", DB_COLTYPE_DATETIME, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_RULE_ALLOW_ACCESS, "allow_access", DB_COLTYPE_BOOLEAN, 0, 0, DB_NOT_NULL, NULL, 0 }
};
static const db_indexfield_t access_rule_pk_index_fields[] = {
    { kACCESS_RULE_PERSON_ID, 0 },
    { kACCESS_RULE_ZONE_ID, 0 },
    { kACCESS_RULE_RULE_NUMBER, 0 }
};
static const db_indexdef_t access_rule_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(access_rule_pk_index_fields),
		(db_indexfield_t*)access_rule_pk_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Define `portal_types` table schema */

static const db_fieldno_t kPORTAL_TYPES_PORTAL_TYPE_ID = 0;
static const db_fieldno_t kPORTAL_TYPES_NAME = 1;

static const db_fielddef_t portal_types_table_fields[] = {
    { kPORTAL_TYPES_PORTAL_TYPE_ID, "portal_type_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kPORTAL_TYPES_NAME, "name", DB_COLTYPE_UTF8STR, 32, 0, DB_NOT_NULL, NULL, 0 }
};
static const db_indexfield_t portal_types_pk_index_fields[] = {
    { kPORTAL_TYPES_PORTAL_TYPE_ID, 0 }
};
static const db_indexdef_t portal_types_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(portal_types_pk_index_fields),
        (db_indexfield_t*)portal_types_pk_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Define `portal` table schema */

static const db_fieldno_t kPORTAL_ZONE_ID = 0;
static const db_fieldno_t kPORTAL_PORTAL_NUMBER = 1;
static const db_fieldno_t kPORTAL_PORTAL_TYPE_ID = 2;
static const db_fieldno_t kPORTAL_PORTAL_LOCATION_GEOMETRY = 3;

static const db_fielddef_t portal_table_fields[] = {
    { kPORTAL_ZONE_ID, "zone_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kPORTAL_PORTAL_NUMBER, "portal_number", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kPORTAL_PORTAL_TYPE_ID, "portal_type_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kPORTAL_PORTAL_LOCATION_GEOMETRY, "portal_location_geometry", DB_COLTYPE_BINARY, 1200, 0, DB_NULLABLE, NULL, 0 }
};
static const db_indexfield_t portal_pk_index_fields[] = {
    { kPORTAL_ZONE_ID, 0 },
    { kPORTAL_PORTAL_NUMBER, 0 }
};
static const db_indexdef_t portal_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(portal_pk_index_fields),
        (db_indexfield_t*)portal_pk_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Define `access_event` table schema */

static const db_fieldno_t kACCESS_EVENT_PERSON_ID = 0;
static const db_fieldno_t kACCESS_EVENT_ZONE_ID = 1;
static const db_fieldno_t kACCESS_EVENT_RULE_NUMBER = 2;
static const db_fieldno_t kACCESS_EVENT_ACCESS_EVENT_ID = 3;
static const db_fieldno_t kACCESS_EVENT_ENTRY_DATE_TIME = 4;
static const db_fieldno_t kACCESS_EVENT_ENTRY_PORTAL_NUMBER = 5;
static const db_fieldno_t kACCESS_EVENT_ACCESS_DURATION = 6;
static const db_fieldno_t kACCESS_EVENT_PHOTO_IMAGE_PNG = 7;

static const db_fielddef_t access_event_table_fields[] = {
    { kACCESS_EVENT_PERSON_ID, "person_id", DB_COLTYPE_ANSISTR, 36, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_ZONE_ID, "zone_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_RULE_NUMBER, "rule_number", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_ACCESS_EVENT_ID, "access_event_id", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_ENTRY_DATE_TIME, "entry_date_time", DB_COLTYPE_DATETIME, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_ENTRY_PORTAL_NUMBER, "entry_portal_number", DB_COLTYPE_SINT32, 0, 0, DB_NOT_NULL, NULL, 0 },
    { kACCESS_EVENT_ACCESS_DURATION, "access_duration", DB_COLTYPE_INTERVAL_DAY_TO_SECOND, 6, 0, DB_NULLABLE, NULL, 0 },
    { kACCESS_EVENT_PHOTO_IMAGE_PNG, "photo_image_PNG", DB_COLTYPE_BLOB, 0, 0, DB_NULLABLE, NULL, 0 }
};
static const db_indexfield_t access_event_pk_index_fields[] = {
    { kACCESS_EVENT_PERSON_ID, 0 },
    { kACCESS_EVENT_ZONE_ID, 0 },
    { kACCESS_EVENT_RULE_NUMBER, 0 },
    { kACCESS_EVENT_ACCESS_EVENT_ID, 0 }
};
static const db_indexfield_t access_event_ix1_index_fields[] = {
    { kACCESS_EVENT_ZONE_ID, 0 },
    { kACCESS_EVENT_ENTRY_DATE_TIME, 0 }
};
static const db_indexdef_t access_event_table_indexes[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "PK",
        DB_PRIMARY_INDEX,
        DB_ARRAY_DIM(access_event_pk_index_fields),
        (db_indexfield_t*)access_event_pk_index_fields,
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_INDEXTYPE_DEFAULT,
        "ZONE_ID_ENTRY_DATE_TIME",
        DB_MULTISET_INDEX,
        DB_ARRAY_DIM(access_event_ix1_index_fields),
        (db_indexfield_t*)access_event_ix1_index_fields,
    },
};
/*----------------------------------------------------------------*/


/* Table definitions array. */

static const db_tabledef_t event_logging_tables[] =
{
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "person",
        DB_ARRAY_DIM(person_table_fields),
        (db_fielddef_t*)person_table_fields,
        DB_ARRAY_DIM(person_table_indexes),
        (db_indexdef_t*)person_table_indexes,
        0, NULL
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "zone",
        DB_ARRAY_DIM(zone_table_fields),
        (db_fielddef_t*)zone_table_fields,
        DB_ARRAY_DIM(zone_table_indexes),
        (db_indexdef_t*)zone_table_indexes,
        0, NULL
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "access_rule",
        DB_ARRAY_DIM(access_rule_table_fields),
        (db_fielddef_t*)access_rule_table_fields,
        DB_ARRAY_DIM(access_rule_table_indexes),
        (db_indexdef_t*)access_rule_table_indexes,
        0, NULL
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "portal_types",
        DB_ARRAY_DIM(portal_types_table_fields),
        (db_fielddef_t*)portal_types_table_fields,
        DB_ARRAY_DIM(portal_types_table_indexes),
        (db_indexdef_t*)portal_types_table_indexes,
        0, NULL
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "portal",
        DB_ARRAY_DIM(portal_table_fields),
        (db_fielddef_t*)portal_table_fields,
        DB_ARRAY_DIM(portal_table_indexes),
        (db_indexdef_t*)portal_table_indexes,
        0, NULL
    },
    {
        DB_ALLOC_INITIALIZER(),
        DB_TABLETYPE_DEFAULT,
        "access_event",
        DB_ARRAY_DIM(access_event_table_fields),
        (db_fielddef_t*)access_event_table_fields,
        DB_ARRAY_DIM(access_event_table_indexes),
        (db_indexdef_t*)access_event_table_indexes,
        0, NULL
    },
};
/*----------------------------------------------------------------*/

