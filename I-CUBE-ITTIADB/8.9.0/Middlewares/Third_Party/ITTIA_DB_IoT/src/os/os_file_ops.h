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

#ifndef OS_FILE_OPS_H
#define OS_FILE_OPS_H

#include "ittia/os/os_file.h"

/******************/
/* include os specific types and functions */
#ifdef HAVE_WIN32_FILE
#   include "ittia/os/win32/win32_file.h"
#endif

#ifdef HAVE_POSIX_FILE
#   include "ittia/os/posix/posix_file.h"
#endif

#ifdef HAVE_YAFFS_FILE
#   include "ittia/os/file/yaffs/yaffs_file.h"
#endif

#ifdef HAVE_UCFS_FILE
#   include "ittia/os/file/ucfs/ucfs_file.h"
#endif

#ifdef HAVE_FILEX_FILE
#   include "ittia/os/threadx/filex_file.h"
#endif

#ifdef HAVE_CRASHFS_FILE
#   include "ittia/os/file/crashfs/crashfs_file.h"
#endif

#ifdef HAVE_RAMFS_FILE
#   include "ittia/os/file/ramfs/ramfs_file.h"
#endif

#ifdef HAVE_STDIO_FILE
#   include "ittia/os/file/stdio/stdio_file.h"
#endif

#ifdef HAVE_FATFS_FILE
#   include "ittia/os/file/fatfs/fatfs_file.h"
#endif

/* Add new file interface code above this line. */

#ifdef HAVE_EXAMPLE_FILE
#   include "ittia/os/file/example/example_file.h"
#endif

C_HEADER_BEGIN

/* file system virtuals */
typedef struct os_file_ops_t
{
    int (*open)(os_file_t, const db_fname_t *, uint32_t);
    int (*close)(os_file_t);
    int (*flush)(os_file_t file);

    int (*seek)(os_file_t, db_off_t, int set);
    db_off_t (*tell)(os_file_t);
    int (*bread)(os_file_t, db_off_t, void *, db_ssize_t);
    int (*bwrite)(os_file_t, db_off_t, const void * buf, db_ssize_t size, uint32_t fflags);
    int (*read)(os_file_t, void *, db_ssize_t);
    int (*write)(os_file_t, const void * buf, db_ssize_t);
    int (*chsize)(os_file_t, db_off_t);
    int (*lock)(os_file_t, db_off_t, db_off_t, uint32_t);
    db_off_t (*size)(os_file_t);
    int (*equal)(os_file_t, os_file_t);
} os_file_ops_t;

/* provide inline file type definition */
struct os_file_s
{
    struct os_file_ops_t * file_ops;
    uint32_t file_flags;

    union
    {
#ifdef HAVE_WIN32_FILE
        win32_file_t win32_file;
#endif

#ifdef HAVE_POSIX_FILE
        posix_file_t posix_file;
#endif

#ifdef HAVE_YAFFS_FILE
        yaffs_file_t yaffs_file;
#endif

#ifdef HAVE_UCFS_FILE
        ucfs_file_t ucfs_file;
#endif

#ifdef HAVE_FILEX_FILE
        filex_file_t filex_file;
#endif
        
#ifdef HAVE_CRASHFS_FILE
        crashfs_file_t crashfs_file;
#endif

#ifdef HAVE_RAMFS_FILE
        ramfs_file_t ramfs_file;
#endif

#ifdef HAVE_STDIO_FILE
        stdio_file_t stdio_file;
#endif

#ifdef HAVE_FATFS_FILE
        fatfs_file_t fatfs_file;
#endif

        /* Add new file interface code above this line. */

#ifdef HAVE_EXAMPLE_FILE
        example_file_t example_file;
#endif

    } file_union;
};

C_HEADER_END

#endif /* OS_FILE_OPS_H */
