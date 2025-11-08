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

/** @file settings_table.h
 *
 * Table definitions for the `settings` table.
 */

/* ITTIA DB tables */
#include <ittia/db/db_tables.h>


/* Define `settings` table schema */

/* Each field definition describes a column in the `settings` table. */
enum {
    kSettingsSettingKey,
    kSettingsName,
    kSettingsOption,
};
static const db_fielddef_t settings_table_fields[] = {
    { kSettingsSettingKey, "setting_key", DB_COLTYPE_SINT32,   0, 0, DB_NOT_NULL, 0 },
    { kSettingsName,       "name",        DB_COLTYPE_ANSISTR, 64, 0, DB_NOT_NULL, 0 },
    { kSettingsOption,     "option",      DB_COLTYPE_BOOLEAN,  0, 0, DB_NOT_NULL, 0 },
};

/* The `PK` index on the `setting_key` column is used to search for rows in the `settings` table. */
static const db_indexfield_t settings_pk_index_fields[] =
{
    { kSettingsSettingKey, 0 },
};
static const db_indexdef_t settings_table_indexes[] =
{
    { DB_ALLOC_INITIALIZER(),       /* db_alloc */
      DB_INDEXTYPE_DEFAULT,         /* index_type */
      "PK",                         /* index_name */
      DB_PRIMARY_INDEX,             /* index_mode */
      DB_ARRAY_DIM(settings_pk_index_fields),    /* nfields */
      (db_indexfield_t*)settings_pk_index_fields /* fields */
    },
};

static const db_tabledef_t settings_tabledef =
{
    DB_ALLOC_INITIALIZER(),
    DB_TABLETYPE_DEFAULT,
    "settings",
    DB_ARRAY_DIM(settings_table_fields),
    (db_fielddef_t*)settings_table_fields,
    DB_ARRAY_DIM(settings_table_indexes),
    (db_indexdef_t*)settings_table_indexes,
    0, NULL
};

/*----------------------------------------------------------------*/


/* Interface for `settings` table */

/* Enumeration of key values for `settings` table rows */
enum setting_key_t {
    kFirstOption,
    kSecondOption,
    kThirdOption,
    kFourthOption,
    // Add new options above this line
    kSettingsRowCount
};

/* Names used to populate new `settings` rows */
static const char * settings_names_array[kSettingsRowCount] = {
    "first-option",
    "second-option",
    "third-option",
    "fourth-option",
};


/*----------------------------------------------------------------*/


int create_settings_table(db_t db_conn);
int insert_default_settings_rows(db_t db_conn);
int toggle_setting(db_t db_conn, enum setting_key_t which_setting);
