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

/** @file settings_table.c
 *
 * Access the `settings` table.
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

#include "settings_table.h"


int create_settings_table(db_t db_conn)
{
    /* Create the `settings` table and indexes */
    db_result_t result;

    result = db_create_table(
        db_conn,
        settings_tabledef.table_name,
        &settings_tabledef,
        0);

    if (DB_FAIL == result) {
        if (get_db_error() == DB_ETABLEEXISTS) {
            printf("Using existing `settings` table\n");
        }
        else {
            fprintf(stderr,
                "Create table %s failed: %s\n",
                settings_tabledef.table_name,
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
    }
    else {
        result = db_create_index(
            db_conn,
            settings_tabledef.table_name,
            settings_table_indexes[0].index_name,
            &settings_table_indexes[0]);
        
        if (DB_FAIL == result) {
            fprintf(stderr,
                "Create index %s.%s failed: %s\n",
                settings_tabledef.table_name,
                settings_table_indexes[0].index_name,
                dbs_get_error_info(get_db_error()).description);
            return EXIT_FAILURE;
        }
        
        printf("Created the `settings` table\n");
    }
    /*----------------------------------------------------------------*/

    return EXIT_SUCCESS;
}

// Add a row for each key listed in the enum setting_key_t, without overwriting
// settings that already exist.
int insert_default_settings_rows(db_t db_conn)
{
    /* Insert into `settings` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "settings", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    int new_row_count = 0;
    if (DB_OK == result) {
        int32_t setting_key;
        char name[64+1];
        db_len_t name_ind;
        // Set each option to false by default
        db_boolean_t option = false;
        db_bind_t binds[] = {
            DB_BIND_VAR    (kSettingsSettingKey, DB_VARTYPE_SINT32,  setting_key),
            DB_BIND_STR_IND(kSettingsName,       DB_VARTYPE_ANSISTR, name, &name_ind),
            DB_BIND_VAR    (kSettingsOption,     DB_VARTYPE_BOOLEAN, option),
        };
        db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));

        for (setting_key = 0; setting_key < kSettingsRowCount; ++setting_key) {
            // Copy name from settings_names_array, if provided
            if (settings_names_array[setting_key] != NULL) {
                strcpy(name, settings_names_array[setting_key]);
                name_ind = DB_NTS;
            }
            else {
                // Set the name field to null.
                // Note: this demonstrates the database's ability to check
                // DB_NOT_NULL constraints. The insert will fail with error
                // code DB_ENULLFIELD.
                name_ind = DB_FIELD_NULL;
            }
            result = db_insert(cursor, row, NULL, 0);
            if (DB_OK == result) {
                ++new_row_count;
            }
            else {
                if (get_db_error() == DB_EDUPLICATE) {
                    // Ignore insert error for settings that already exist in the table
                    result = DB_OK;
                }
                else {
                    if (get_db_error() == DB_ENULLFIELD) {
                        printf("Error: settings_names_array must contain %d strings\n", kSettingsRowCount);
                    }
                    break;
                }
            }
        }
        (void)db_free_row(row);

        /* Release memory used to access the table */
        if (DB_FAIL == db_close_cursor(cursor)) {
            result = DB_FAIL;
        }
        
        printf("Assigned default values to %d new settings\n", new_row_count);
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

int toggle_setting(db_t db_conn, enum setting_key_t which_setting)
{
    /* select setting_key, name, option from settings where setting_key = ? */
    const int32_t setting_key = which_setting;

    /* Open the `settings` table */
    db_result_t result = DB_OK;

    /* The `PK` index on the `setting_key` column is used to search for rows in the `settings` table. */
    static const db_table_cursor_t pk_cursor = {"PK", 0x10C, 0};
    db_cursor_t cursor = db_open_table_cursor(db_conn, "settings", &pk_cursor);
    if (NULL == cursor) {
        result = DB_FAIL;
    }
    /*----------------------------------------------------------------*/

    if (DB_OK == result) {
        /* Bind `setting_key`, `name`, and `option` */
        char name[64+1];
        db_boolean_t option;
        db_bind_t binds[] = {
            DB_BIND_VAR(kSettingsSettingKey, DB_VARTYPE_SINT32,  setting_key),
            DB_BIND_STR(kSettingsName,       DB_VARTYPE_ANSISTR, name),
            DB_BIND_VAR(kSettingsOption,     DB_VARTYPE_BOOLEAN, option),
        };
        db_row_t row = db_alloc_row(binds, DB_ARRAY_DIM(binds));
        /*----------------------------------------------------------------*/

        /* Search `settings` table on the value currently assigned to `setting_key` */
        result = db_fetch_seek(
            cursor,        /* cursor */
            DB_SEEK_EQUAL, /* seek mode */
            row,           /* search key */
            NULL,          /* unused */
            1,             /* number of key columns to match */
            row,           /* destination variable bindings */
            NULL,          /* unused */
            0);            /* flags */
        if (DB_OK == result) {
            printf("Read setting %s = %s\n", name, option ? "true" : "false");
        }

        (void)db_free_row(row);
        /*----------------------------------------------------------------*/
        
        if (DB_OK == result) {
            /* update settings set option = !option where setting_key = kSecondOption */
            
            /* Toggle option and write the new value back to the table */
            db_boolean_t update_option = !option;
            /* Only table fields listed in the update_binds array will be updated */
            db_bind_t update_binds[] = {
                DB_BIND_VAR(kSettingsOption, DB_VARTYPE_BOOLEAN, update_option),
            };
            db_row_t update_row = db_alloc_row(update_binds, DB_ARRAY_DIM(update_binds));
            /* Update the row that was located by db_fetch_seek above. */
            result = db_update_flags(
                cursor,     /* cursor positioned on a row */
                update_row, /* source variable bindings */
                NULL,
                0);
            if (DB_OK == result) {
                printf("Updated setting %s = %s\n", name, update_option ? "true" : "false");
            }
            
            (void)db_free_row(update_row);
            /*----------------------------------------------------------------*/
        }

        /* Release memory used to search the table */
        if (DB_FAIL == db_close_cursor(cursor)) {
            result = DB_FAIL;
        }
        /*----------------------------------------------------------------*/
    }

    if (DB_FAIL == result) {
        fprintf(stderr,
            "Read failed: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
