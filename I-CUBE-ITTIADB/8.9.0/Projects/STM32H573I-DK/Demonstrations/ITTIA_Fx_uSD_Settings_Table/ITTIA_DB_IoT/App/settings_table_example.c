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

/** @file settings_table_example.c
 *
 * Store device settings in a database table with the ITTIA DB C API.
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

#include "settings_table_example.h"
#include "settings_table.h"

int run_ittia_example(db_t db_conn)
{
    int result;

    result = create_settings_table(db_conn);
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


    /* Initialize `settings` table with default rows */
    result = insert_default_settings_rows(db_conn);
    if (result != EXIT_SUCCESS) {
        return result;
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


    /* Start an atomic write transaction */
    if (DB_FAIL == db_begin_tx(db_conn, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT)) {
        fprintf(stderr,
            "Error starting database transaction: %s\n",
            dbs_get_error_info(get_db_error()).description);
        return EXIT_FAILURE;
    }
    /*----------------------------------------------------------------*/
    printf("Started database transaction\n");

    /* Read and toggle the "second-option" setting */
    result = toggle_setting(db_conn, kSecondOption);
    if (result != EXIT_SUCCESS) {
        return result;
    }

    /* Read and toggle the "fourth-option" setting */
    result = toggle_setting(db_conn, kFourthOption);
    if (result != EXIT_SUCCESS) {
        return result;
    }

    /* Read and toggle the "fourth-option" setting again */
    result = toggle_setting(db_conn, kFourthOption);
    if (result != EXIT_SUCCESS) {
        return result;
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

    return EXIT_SUCCESS;
}
