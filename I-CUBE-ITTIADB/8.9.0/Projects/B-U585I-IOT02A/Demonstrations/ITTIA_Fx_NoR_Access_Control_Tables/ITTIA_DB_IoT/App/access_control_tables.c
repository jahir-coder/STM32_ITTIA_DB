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

/** @file access_control_tables.c
 *
 * Access the building access control tables.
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

#include "access_control_tables.h"
#include "access_control_tables_schema.h"


int create_access_control_tables(db_t db_conn)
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


int insert_person_row(db_t db_conn, const person_row_t * data)
{
    /* Insert a row into `person` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "person", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_STR_IND(kPERSON_PERSON_ID, DB_VARTYPE_ANSISTR, data->person_id, &data->person_id_ind),
            DB_BIND_STR_IND(kPERSON_NAME, DB_VARTYPE_UTF8STR, data->name, &data->name_ind),
            DB_BIND_STR_IND(kPERSON_EMAIL, DB_VARTYPE_UTF8STR, data->email, &data->email_ind),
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


int insert_zone_row(db_t db_conn, const zone_row_t * data)
{
    /* Insert a row into `zone` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "zone", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kZONE_ZONE_ID, DB_VARTYPE_SINT32, data->zone_id),
            DB_BIND_STR_IND(kZONE_NAME, DB_VARTYPE_UTF8STR, data->name, &data->name_ind),
            DB_BIND_STR_IND(kZONE_DESCRIPTION, DB_VARTYPE_ANSISTR, data->description, &data->description_ind),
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


int insert_access_rule_row(db_t db_conn, const access_rule_row_t * data)
{
    /* Insert a row into `access_rule` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "access_rule", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_STR_IND(kACCESS_RULE_PERSON_ID, DB_VARTYPE_ANSISTR, data->person_id, &data->person_id_ind),
            DB_BIND_VAR(kACCESS_RULE_ZONE_ID, DB_VARTYPE_SINT32, data->zone_id),
            DB_BIND_VAR(kACCESS_RULE_RULE_NUMBER, DB_VARTYPE_SINT32, data->rule_number),
            DB_BIND_VAR(kACCESS_RULE_VALID_NOT_BEFORE, DB_VARTYPE_DATETIME, data->valid_not_before),
            DB_BIND_VAR(kACCESS_RULE_VALID_NOT_AFTER, DB_VARTYPE_DATETIME, data->valid_not_after),
            DB_BIND_VAR(kACCESS_RULE_ALLOW_ACCESS, DB_VARTYPE_BOOLEAN, data->allow_access),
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


int insert_portal_types_row(db_t db_conn, const portal_types_row_t * data)
{
    /* Insert a row into `portal_types` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "portal_types", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kPORTAL_TYPES_PORTAL_TYPE_ID, DB_VARTYPE_SINT32, data->portal_type_id),
            DB_BIND_STR_IND(kPORTAL_TYPES_NAME, DB_VARTYPE_UTF8STR, data->name, &data->name_ind),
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


int insert_portal_row(db_t db_conn, const portal_row_t * data)
{
    /* Insert a row into `portal` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "portal", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kPORTAL_ZONE_ID, DB_VARTYPE_SINT32, data->zone_id),
            DB_BIND_VAR(kPORTAL_PORTAL_NUMBER, DB_VARTYPE_SINT32, data->portal_number),
            DB_BIND_VAR(kPORTAL_PORTAL_TYPE_ID, DB_VARTYPE_SINT32, data->portal_type_id),
            DB_BIND_STR_IND(kPORTAL_PORTAL_LOCATION_GEOMETRY, DB_VARTYPE_BINARY, data->portal_location_geometry, &data->portal_location_geometry_ind),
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


int insert_access_event_row(db_t db_conn, const access_event_row_t * data)
{
    /* Insert a row into `access_event` table */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "access_event", NULL);
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_STR_IND(kACCESS_EVENT_PERSON_ID, DB_VARTYPE_ANSISTR, data->person_id, &data->person_id_ind),
            DB_BIND_VAR(kACCESS_EVENT_ZONE_ID, DB_VARTYPE_SINT32, data->zone_id),
            DB_BIND_VAR(kACCESS_EVENT_RULE_NUMBER, DB_VARTYPE_SINT32, data->rule_number),
            DB_BIND_VAR(kACCESS_EVENT_ACCESS_EVENT_ID, DB_VARTYPE_SINT32, data->access_event_id),
            DB_BIND_VAR(kACCESS_EVENT_ENTRY_DATE_TIME, DB_VARTYPE_TIMESTAMP_USEC, data->entry_date_time),
            DB_BIND_VAR(kACCESS_EVENT_ENTRY_PORTAL_NUMBER, DB_VARTYPE_SINT32, data->entry_portal_number),
            DB_BIND_VAR_IND(kACCESS_EVENT_ACCESS_DURATION, DB_VARTYPE_INTERVAL_DAY_TO_SECOND, data->access_duration, &data->access_duration_ind),
            DB_BIND_PTR_IND(kACCESS_EVENT_PHOTO_IMAGE_PNG, DB_VARTYPE_BINARY, data->photo_image_png, data->photo_image_png_size, &data->photo_image_png_ind),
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


int print_person_table(db_t db_conn)
{
    printf("Begin reading person table\n");

    /* Query `person` table */

    /* Open `person` table cursor */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "person", NULL);
    /*----------------------------------------------------------------*/
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Bind each `person` column to a local variable */
        char person_id[36+1];
        db_utf8_t name[32+1];
        db_utf8_t email[32+1];
        db_len_t email_ind;

        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_STR(kPERSON_PERSON_ID, DB_VARTYPE_ANSISTR, person_id),
            DB_BIND_STR(kPERSON_NAME, DB_VARTYPE_UTF8STR, name),
            DB_BIND_STR_IND(kPERSON_EMAIL, DB_VARTYPE_UTF8STR, email, &email_ind),
        };

        result = db_bind_columns(
            cursor,               // Cursor handle
            binds,                // Column bindings array
            DB_ARRAY_DIM(binds),  // Evaluates to `3`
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
                printf("person_id=%s, name=%s, email=%*s\n",
                    person_id,
                    name,
                    (int)email_ind, email);
                ++rows_fetched;
            }
            /*----------------------------------------------------------------*/
            /* Commit the read transaction */
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
            /*----------------------------------------------------------------*/
            printf("Query read %d rows\n\n", (int)rows_fetched);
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



int print_portal_table(db_t db_conn)
{
    printf("Begin reading portal table\n");

    /* Query `portal` table */

    /* Open `portal` table cursor */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, "portal", NULL);
    /*----------------------------------------------------------------*/
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        /* Bind each `portal` column to a local variable */
        portal_row_t portal;

        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_VAR(kPORTAL_ZONE_ID, DB_VARTYPE_SINT32, portal.zone_id),
            DB_BIND_VAR(kPORTAL_PORTAL_NUMBER, DB_VARTYPE_SINT32, portal.portal_number),
            DB_BIND_VAR(kPORTAL_PORTAL_TYPE_ID, DB_VARTYPE_SINT32, portal.portal_type_id),
            DB_BIND_STR_IND(kPORTAL_PORTAL_LOCATION_GEOMETRY, DB_VARTYPE_BINARY, portal.portal_location_geometry, &portal.portal_location_geometry_ind),
        };

        result = db_bind_columns(
            cursor,               // Cursor handle
            binds,                // Column bindings array
            DB_ARRAY_DIM(binds),  // Evaluates to `3`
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
                printf("zone_id=%d, portal_number=%d, portal_type_id=%d\n",
                    (int)portal.zone_id,
                    (int)portal.portal_number,
                    (int)portal.portal_type_id);

                if (DB_FIELD_NULL != portal.portal_location_geometry_ind) {
                    printf("  portal_location_geometry=[");
                    for (int i = 0; i < portal.portal_location_geometry_ind / sizeof portal.portal_location_geometry[0]; ++i) {
                        printf(i == 0 ? "%d" : ",%d", (int)portal.portal_location_geometry[i]);
                    }
                    printf("]\n");
                }
                ++rows_fetched;
            }
            /*----------------------------------------------------------------*/
            /* Commit the read transaction */
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
            /*----------------------------------------------------------------*/
            printf("Query read %d rows\n\n", (int)rows_fetched);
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


int print_table_data(db_t db_conn, const char * table_name, char * buffer, size_t buffer_size)
{
    printf("[%s]\n", table_name);

    /* Open table cursor without specifying an index */
    db_result_t result = DB_OK;
    db_cursor_t cursor = db_open_table_cursor(db_conn, table_name, NULL);
    /*----------------------------------------------------------------*/
    if (NULL == cursor) {
        result = DB_FAIL;
    }

    if (DB_OK == result) {
        db_fieldno_t fieldno;
        db_fieldno_t field_count;
        db_fielddef_t fielddef;

        /* Print list of fields in the table */
        field_count = db_get_field_count(cursor);
        db_fielddef_init(&fielddef);
        for (fieldno = 0; fieldno < field_count; ++fieldno) {
            if (fieldno > 0) {
                printf(", ");
            }
            if (DB_OK == db_get_field(cursor, fieldno, &fielddef)) {
                printf("%s", fielddef.field_name);
            }
        }
        db_fielddef_destroy(&fielddef);
        printf("\n");

        if (DB_OK == result) {
            /* Position cursor before fetching rows */
            result = db_set_position(cursor, DB_SEEK_BEFORE_FIRST, 0, NULL);
            /*----------------------------------------------------------------*/
        }

        if (DB_OK == result) {
            /* Print row set */
            db_row_t row = db_alloc_cursor_row(cursor);
            if (row != NULL) {
                /* Read query results, one row at a time */
                while (DB_OK == db_fetch_next(cursor, row, NULL, 0))
                {
                    /* Print the current row */
                    for (fieldno = 0; fieldno < field_count; ++fieldno) {
                        if (fieldno > 0) {
                            printf(", ");
                        }
                        db_len_t len;

                        /* Print field as a string */
                        len = db_get_field_data(row, fieldno, DB_VARTYPE_UTF8STR, buffer, (db_len_t)buffer_size);
                        if (len > 0) {
                            printf("%*s", (int)len, buffer);
                        }

                        if (len == DB_FIELD_NULL) {
                            printf("null");
                        }
                    }
                    printf("\n");
                }
                (void)db_free_row(row);
            }

            /*----------------------------------------------------------------*/
            /* Commit the read transaction */
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
            /*----------------------------------------------------------------*/
            printf("\n");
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



int print_access_events_by_zone(db_t db_conn, int32_t zone_id)
{
    db_result_t result = DB_OK;

    printf("[access_event zone_id=%d]\n", (int)zone_id);

    /* Open `access_event` table cursor */
    /* The `zone_id_entry_date_time_cursor` index on the `zone_id` column is used to search for rows in the `access_event` table. */
    static const db_table_cursor_t zone_id_entry_date_time_cursor = {"ZONE_ID_ENTRY_DATE_TIME", DB_CAN_MODIFY | DB_SCAN_FORWARD | DB_SCAN_BACKWARD, 0};
    db_cursor_t access_event_cursor = db_open_table_cursor(db_conn, "access_event", &zone_id_entry_date_time_cursor);
    /*----------------------------------------------------------------*/

    if (NULL == access_event_cursor) {
        result = DB_FAIL;
    }

    /* Open `person` table cursor */
    /* The `PK` index on the `person_id` column is used to search for rows in the `person` table. */
    static const db_table_cursor_t pk_cursor = {"PK",  DB_CAN_MODIFY | DB_SCAN_FORWARD | DB_SCAN_BACKWARD, 0};
    db_cursor_t person_cursor = db_open_table_cursor(db_conn, "person", &pk_cursor);
    /*----------------------------------------------------------------*/

    if (NULL == person_cursor) {
        result = DB_FAIL;
    }

    /* Open `access_rule` table cursor */
    /* The `PK` index on the `person_id`, `zone_id`, and `rule_number` columns is used to search for rows in the `access_rule` table. */
    db_cursor_t access_rule_cursor = db_open_table_cursor(db_conn, "access_rule", &pk_cursor);
    /*----------------------------------------------------------------*/

    if (NULL == access_rule_cursor) {
        result = DB_FAIL;
    }

    db_row_t person_row = NULL;
    db_row_t access_rule_row = NULL;

    if (DB_OK == result) {
        /* Bind each desired `access_event` column to a local variable */
        char person_id[36+1];
        db_len_t person_id_ind;
        int32_t rule_number;
        int32_t access_event_id;
        db_timestamp_usec_t entry_date_time;
        int32_t entry_portal_number;
        db_interval_t access_duration;
        db_len_t access_duration_ind;

        /* Associate each column with a local variable */
        db_bind_t binds[] = {
            DB_BIND_STR_IND(kACCESS_EVENT_PERSON_ID, DB_VARTYPE_ANSISTR, person_id, &person_id_ind),
            DB_BIND_VAR(kACCESS_EVENT_RULE_NUMBER, DB_VARTYPE_SINT32, rule_number),
            DB_BIND_VAR(kACCESS_EVENT_ACCESS_EVENT_ID, DB_VARTYPE_SINT32, access_event_id),
            DB_BIND_VAR(kACCESS_EVENT_ENTRY_DATE_TIME, DB_VARTYPE_TIMESTAMP_USEC, entry_date_time),
            DB_BIND_VAR(kACCESS_EVENT_ENTRY_PORTAL_NUMBER, DB_VARTYPE_SINT32, entry_portal_number),
            DB_BIND_VAR_IND(kACCESS_EVENT_ACCESS_DURATION, DB_VARTYPE_INTERVAL_DAY_TO_SECOND, access_duration, &access_duration_ind),
        };

        result = db_bind_columns(
            access_event_cursor,  // Cursor handle
            binds,                // Column bindings array
            DB_ARRAY_DIM(binds),  // Evaluates to `3`
            1,                    // Use single-row binding
            0,                    // Ignored for single-row binding
            NULL);
        /*----------------------------------------------------------------*/

        /* Bind each desired `person` column to a local variable */
        db_utf8_t name[32+1];
        db_bind_t person_binds[] = {
            DB_BIND_STR_IND(kPERSON_PERSON_ID, DB_VARTYPE_ANSISTR, person_id, &person_id_ind),
            DB_BIND_STR(kPERSON_NAME, DB_VARTYPE_UTF8STR, name),
        };
        person_row = db_alloc_row(person_binds, DB_ARRAY_DIM(person_binds));
        /*----------------------------------------------------------------*/

        /* Bind each desired `access_rule` column to a local variable */
        char valid_not_before[32];
        char valid_not_after[32];
        db_boolean_t allow_access;
        db_bind_t access_rule_binds[] = {
            DB_BIND_STR_IND(kACCESS_RULE_PERSON_ID, DB_VARTYPE_ANSISTR, person_id, &person_id_ind),
            DB_BIND_VAR(kACCESS_RULE_ZONE_ID, DB_VARTYPE_SINT32, zone_id),
            DB_BIND_VAR(kACCESS_RULE_RULE_NUMBER, DB_VARTYPE_SINT32, rule_number),
            DB_BIND_STR(kACCESS_RULE_VALID_NOT_BEFORE, DB_VARTYPE_ANSISTR, valid_not_before),
            DB_BIND_STR(kACCESS_RULE_VALID_NOT_AFTER, DB_VARTYPE_ANSISTR, valid_not_after),
            DB_BIND_VAR(kACCESS_RULE_ALLOW_ACCESS, DB_VARTYPE_BOOLEAN, allow_access),
        };
        access_rule_row = db_alloc_row(access_rule_binds, DB_ARRAY_DIM(access_rule_binds));
        /*----------------------------------------------------------------*/

        /* Restrict cursor by `zone_id` column */
        db_bind_t zone_binds[] = {
            DB_BIND_VAR(kACCESS_EVENT_ZONE_ID, DB_VARTYPE_SINT32, zone_id),
        };
        db_row_t zone_row = db_alloc_row(zone_binds, DB_ARRAY_DIM(zone_binds));
        if (DB_OK == result) {
            result = db_set_range(
                access_event_cursor, /* Cursor handle */
                zone_row,            /* Low key */
                NULL,                /* Unused */
                1,                   /* Match 1st index column only */
                zone_row,            /* High key */
                NULL,                /* Unused */
                1);                  /* Match 1st index column only */
        }
        (void)db_free_row(zone_row);
        /*----------------------------------------------------------------*/

        if (DB_OK == result) {
            /* Position cursor before fetching rows */
            result = db_set_position(access_event_cursor, DB_SEEK_BEFORE_FIRST, 0, NULL);
            /*----------------------------------------------------------------*/
        }

        if (DB_OK == result) {
            /* Read query results, one row at a time */
            size_t rows_fetched = 0;
            while (DB_OK == db_fetch_scroll(access_event_cursor, DB_SEEK_NEXT, 0, NULL))
            {
                /* Join the single related row in `person` table */
                result = db_fetch_seek(person_cursor, DB_SEEK_EQUAL, person_row, NULL, 1, person_row, NULL, 0);

                if (DB_OK == result) {
                    printf("access event #%d: %s at timestamp %d\n",
                        (int)access_event_id,
                        name,
                        (int)(entry_date_time / 1000000));

                    if (DB_FIELD_NULL != access_duration_ind) {
                        printf("  for duration: %d seconds\n", (int)(access_duration / 1000000));
                    }
                }

                /* Join up to a single related row in `access_rule` table */
                if (DB_OK == db_fetch_seek(access_rule_cursor, DB_SEEK_EQUAL, access_rule_row, NULL, 1, access_rule_row, NULL, 0))
                {
                    printf("  rule #%d: %s access valid from %s to %s\n",
                        (int)rule_number,
                        allow_access ? "allow" : "deny",
                        valid_not_before,
                        valid_not_after);
                }

                ++rows_fetched;
            }
            if (get_db_error() != DB_ENOMOREDATA) {
                result = DB_FAIL;
            }
            /*----------------------------------------------------------------*/
            /* Commit the read transaction */
            (void)db_commit_tx(db_conn, DB_DEFAULT_COMPLETION);
            /*----------------------------------------------------------------*/
            printf("Query read %d rows\n\n", (int)rows_fetched);
        }
    }

    /* Release memory used to query the tables */
    if (access_event_cursor != NULL && DB_FAIL == db_close_cursor(access_event_cursor)) {
        result = DB_FAIL;
    }
    if (person_cursor != NULL && DB_FAIL == db_close_cursor(person_cursor)) {
        result = DB_FAIL;
    }
    if (access_rule_cursor != NULL && DB_FAIL == db_close_cursor(access_rule_cursor)) {
        result = DB_FAIL;
    }
    if (person_row != NULL && DB_FAIL == db_free_row(person_row)) {
        result = DB_FAIL;
    }
    if (access_rule_row != NULL && DB_FAIL == db_free_row(access_rule_row)) {
        result = DB_FAIL;
    }
    /*----------------------------------------------------------------*/

    if (DB_FAIL == result) {
        fprintf(stderr,
            "Read from event_log failed: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

