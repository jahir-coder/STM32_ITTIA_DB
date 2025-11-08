/**************************************************************************/
/*                                                                        */
/*      Copyright (c) 2005-2011 by ITTIA L.L.C. All rights reserved.      */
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

/* @file
 *
 * Maintain a list of open files from which snapshots can be created.
 */

#ifndef OS_FILE_LIST_H
#define OS_FILE_LIST_H

#include "ittia/os/os_config.h"

#ifdef DB_FILE_SNAPSHOT

#include "ittia/os/os_file.h"

C_HEADER_BEGIN

int os_open_file_list_add(os_file_t file, const db_fname_t* file_name);
int os_open_file_list_remove(os_file_t file);

C_HEADER_END

#endif

#endif
