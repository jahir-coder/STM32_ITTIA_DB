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

/** @file access_control_tables_example.c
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

#include "access_control_tables_example.h"
#include "access_control_tables.h"

int run_ittia_example(db_t db_conn)
{
    int result;

    result = create_access_control_tables(db_conn);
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
        static const person_row_t person_data[] = {
            {
                "c808e27a-2ea3-4ffc-8be3-3a248bad2732", 36, /* person_id */
                "Edsger Dijkstra", DB_NTS,                  /* name */
                "dijkstra@example.com", DB_NTS              /* email */
            },
            {
                "e63d708d-152d-49de-a690-d639b2ed7d75", 36, /* person_id */
                "Ada Lovelace", DB_NTS,                     /* name */
                "lovelace@example.com", DB_NTS              /* email */
            },
        };

        for (size_t i = 0; i < DB_ARRAY_DIM(person_data); ++i) {
            result = insert_person_row(db_conn, &person_data[i]);
            if (result != EXIT_SUCCESS) {
                return result;
            }
        }
    }

    {
        static const zone_row_t zone_data[] = {
            {
                kZoneLobby,          /* zone_id */
                "Lobby", DB_NTS,     /* name */
                "", DB_FIELD_NULL    /* description */
            },
            {
                kZoneCourtyard,      /* zone_id */
                "Courtyard", DB_NTS, /* name */
                "Exterior", DB_NTS,  /* description */
            },
        };

        for (size_t i = 0; i < DB_ARRAY_DIM(zone_data); ++i) {
            result = insert_zone_row(db_conn, &zone_data[i]);
            if (result != EXIT_SUCCESS) {
                return result;
            }
        }
    }

    {
        static const access_rule_row_t access_rule_data[] = {
            {
                "c808e27a-2ea3-4ffc-8be3-3a248bad2732", 36, /* person_id */
                kZoneLobby,                                 /* zone_id */
                1,                                          /* rule_number */
                { { 2024, 01, 01 }, { 0, 0, 0} },           /* valid_not_before */
                { { 2024, 12, 31 }, { 23, 59, 59 } },       /* valid_not_after */
                DB_TRUE,                                    /* allow_access */
            },
        };

        for (size_t i = 0; i < DB_ARRAY_DIM(access_rule_data); ++i) {
            result = insert_access_rule_row(db_conn, &access_rule_data[i]);
            if (result != EXIT_SUCCESS) {
                return result;
            }
        }
    }

    {
        static const portal_types_row_t portal_types_data[] = {
            {
                kPortalTypeDoor, /* portal_type_id */
                "Door", DB_NTS   /* name */
            },
            {
                kPortalTypeGate, /* portal_type_id */
                "Gate", DB_NTS   /* name */
            },
        };

        for (size_t i = 0; i < DB_ARRAY_DIM(portal_types_data); ++i) {
            result = insert_portal_types_row(db_conn, &portal_types_data[i]);
            if (result != EXIT_SUCCESS) {
                return result;
            }
        }
    }

    {
        static const int32_t kLobbyDoorCount = 4;
        static const int32_t kGeometryElementCount = 300;

        static portal_row_t portal = {
            kZoneLobby,          /* zone_id */
            1,                   /* portal_number */
            kPortalTypeDoor,     /* portal_type_id */
            { 0 }, DB_FIELD_NULL /* portal_location_geometry */
        };

        /* Use the same geometry data for all lobby doors */
        for (size_t i = 0; i < kGeometryElementCount; ++i)
        {
            portal.portal_location_geometry[i] = i;
        }
        portal.portal_location_geometry_ind = kGeometryElementCount * sizeof portal.portal_location_geometry[0];

        /* Insert a row for each lobby door */
        for (portal.portal_number = 1; portal.portal_number <= kLobbyDoorCount; ++portal.portal_number)
        {
            result = insert_portal_row(db_conn, &portal);
            if (result != EXIT_SUCCESS) {
                return result;
            }
        }
    }

    {
        static portal_row_t portal = {
            kZoneCourtyard,      /* zone_id */
            1,                   /* portal_number */
            kPortalTypeGate,     /* portal_type_id */
            { 0 }, DB_FIELD_NULL /* portal_location_geometry */
        };

        result = insert_portal_row(db_conn, &portal);
        if (result != EXIT_SUCCESS) {
            return result;
        }
    }

    {
        static access_event_row_t access_event = {
            "c808e27a-2ea3-4ffc-8be3-3a248bad2732", 36, /* person_id */
            kZoneLobby,                           /* zone_id */
            1,                                    /* rule_number */
            1,                                    /* access_event_id */
            1717185646000000,                     /* entry_date_time */
            1,                                    /* entry_portal_number */
            5 * 60 * 1000000, 1,                  /* access_duration */
            NULL, 0, DB_FIELD_NULL                /* photo_image_png */
        };

        for (access_event.access_event_id = 1; access_event.access_event_id <= 16; ++access_event.access_event_id) {
            result = insert_access_event_row(db_conn, &access_event);
            if (result != EXIT_SUCCESS) {
                return result;
            }
            access_event.entry_date_time += access_event.access_duration;
            access_event.access_duration += 7 * 1000000;
        }
    }

    {
        static access_event_row_t access_event = {
            "e63d708d-152d-49de-a690-d639b2ed7d75", 36, /* person_id */
            kZoneCourtyard,                       /* zone_id */
            1,                                    /* rule_number */
            1,                                    /* access_event_id */
            1717199646000000,                     /* entry_date_time (microseconds since epoch) */
            1,                                    /* entry_portal_number */
            13 * 60 * 1000000, 1,                 /* access_duration (microseconds) */
            NULL, 0, DB_FIELD_NULL                /* photo_image_png */
        };

        for (access_event.access_event_id = 1; access_event.access_event_id <= 24; ++access_event.access_event_id) {
            result = insert_access_event_row(db_conn, &access_event);
            if (result != EXIT_SUCCESS) {
                return result;
            }
            access_event.entry_date_time += access_event.access_duration;
            access_event.access_duration += 4 * 1000000;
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

    /* Print the contents of the person table in a specialized format */
    print_person_table(db_conn);
    print_portal_table(db_conn);

    /* Print each table's contents in a general format */
    static char buffer[1024];
    print_table_data(db_conn, "person", buffer, sizeof buffer);
    print_table_data(db_conn, "zone", buffer, sizeof buffer);
    print_table_data(db_conn, "access_rule", buffer, sizeof buffer);
    print_table_data(db_conn, "portal_types", buffer, sizeof buffer);
    print_table_data(db_conn, "portal", buffer, sizeof buffer);
    print_table_data(db_conn, "access_event", buffer, sizeof buffer);

    /* Print access events, filtered by zone and joined with related tables */
    print_access_events_by_zone(db_conn, kZoneLobby);
    print_access_events_by_zone(db_conn, kZoneCourtyard);

    return EXIT_SUCCESS;
}
