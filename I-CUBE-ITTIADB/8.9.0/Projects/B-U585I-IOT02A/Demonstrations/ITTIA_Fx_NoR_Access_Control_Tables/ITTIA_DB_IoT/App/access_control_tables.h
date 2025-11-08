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

/** @file access_control_tables.h
 *
 * Access the building access control tables.
 */

/* ITTIA DB tables */
#include <ittia/db/db_tables.h>


/* Data structure for the `person` table */
typedef struct person_row_s {
    char person_id[36+1];
    db_len_t person_id_ind;
    db_utf8_t name[32+1];
    db_len_t name_ind;
    db_utf8_t email[32+1];
    db_len_t email_ind;
} person_row_t;
/*----------------------------------------------------------------*/

/* Data structure for the `zone` table */
typedef struct zone_row_s {
    int32_t zone_id;
    db_utf8_t name[32+1];
    db_len_t name_ind;
    char description[128+1];
    db_len_t description_ind;
} zone_row_t;
/*----------------------------------------------------------------*/

enum {
    kZoneLobby,
    kZoneCourtyard,
    kZoneRowCount
};

/* Data structure for the `access_rule` table */
typedef struct access_rule_row_s {
    char person_id[36+1];
    db_len_t person_id_ind;
    int32_t zone_id;
    int32_t rule_number;
    db_datetime_t valid_not_before;
    db_datetime_t valid_not_after;
    db_boolean_t allow_access;
} access_rule_row_t;
/*----------------------------------------------------------------*/

/* Data structure for the `portal_types` table */
typedef struct portal_types_row_s {
    int32_t portal_type_id;
    db_utf8_t name[32+1];
    db_len_t name_ind;
} portal_types_row_t;
/*----------------------------------------------------------------*/

enum {
    kPortalTypeDoor,
    kPortalTypeGate,
    kPortalTypeRowCount
};

/* Data structure for the `portal` table */
typedef struct portal_row_s {
    int32_t zone_id;
    int32_t portal_number;
    int32_t portal_type_id;
    int32_t portal_location_geometry[300];
    db_len_t portal_location_geometry_ind;
} portal_row_t;
/*----------------------------------------------------------------*/

/* Data structure for the `access_event` table */
typedef struct access_event_row_s {
    char person_id[36+1];
    db_len_t person_id_ind;
    int32_t zone_id;
    int32_t rule_number;
    int32_t access_event_id;
    db_timestamp_usec_t entry_date_time;
    int32_t entry_portal_number;
    db_interval_t access_duration;
    db_len_t access_duration_ind;
    void * photo_image_png;
    size_t photo_image_png_size;
    db_len_t photo_image_png_ind;
} access_event_row_t;
/*----------------------------------------------------------------*/


int create_access_control_tables(db_t db_conn);

int insert_person_row(db_t db_conn, const person_row_t * data);
int insert_zone_row(db_t db_conn, const zone_row_t * data);
int insert_access_rule_row(db_t db_conn, const access_rule_row_t * data);
int insert_portal_types_row(db_t db_conn, const portal_types_row_t * data);
int insert_portal_row(db_t db_conn, const portal_row_t * data);
int insert_access_event_row(db_t db_conn, const access_event_row_t * data);

int print_person_table(db_t db_conn);
int print_portal_table(db_t db_conn);
int print_table_data(db_t db_conn, const char * table_name, char * buffer, size_t buffer_size);
int print_access_events_by_zone(db_t db_conn, int32_t zone_id);
