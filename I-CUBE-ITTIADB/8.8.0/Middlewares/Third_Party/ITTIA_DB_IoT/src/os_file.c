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

#include "ittia/os/os_file.h"
#include "ittia/os/os_fail.h"
#include "ittia/os/os_error.h"
#include "ittia/os/os_debug.h"
#include "ittia/os/os_malloc.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_wait_time.h"

#include "os/os_file_ops.h"
#include "os/os_file_list.h"
#include "os/win32/win32.h"
#include "os/posix/posix.h"

#ifdef DB_DEBUG
#include "ittia/os/os_atomic.h"
#endif

#include "os/os_mockup.h"
#undef open
#undef close
#undef read
#undef write

#ifdef DB_ENABLE_TIME_STATISTICS
uint64_t elapsed_time_read = 0;
uint64_t elapsed_time_write = 0;
#endif

#ifdef HAVE_WIN32_FILE
extern os_file_ops_t win32_file_ops;
#endif

#ifdef HAVE_POSIX_FILE
extern os_file_ops_t posix_file_ops;
#endif

#ifdef HAVE_YAFFS_FILE
extern os_file_ops_t yaffs_file_ops;
#endif

#ifdef HAVE_UCFS_FILE
extern os_file_ops_t ucfs_file_ops;
#endif

#ifdef HAVE_FILEX_FILE
extern os_file_ops_t filex_file_ops;
#endif

#ifdef HAVE_CRASHFS_FILE
extern os_file_ops_t crashfs_file_ops;
#endif

#ifdef HAVE_RAMFS_FILE
extern os_file_ops_t ramfs_file_ops;
#endif

#ifdef HAVE_STDIO_FILE
extern os_file_ops_t stdio_file_ops;
#endif

#ifdef HAVE_FATFS_FILE
extern os_file_ops_t fatfs_file_ops;
#endif

#ifdef HAVE_LITTLEFS_FILE
extern os_file_ops_t littlefs_file_ops;
#endif

/* Add new file interface code above this line. */

#ifdef HAVE_EXAMPLE_FILE
extern os_file_ops_t example_file_ops;
#endif

#ifdef DB_DEBUG
os_atomic_t cur_file_count = 0;
long
os_file_used(void)
{
    return os_atomic_fetch(&cur_file_count);
}
#endif

#ifdef DB_DEBUG
static int VALID_FILE_PTR(os_file_t file)
{
#ifdef HAVE_WIN32_FILE
    if (file->file_ops == &win32_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_POSIX_FILE
    if (file->file_ops == &posix_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_YAFFS_FILE
    if (file->file_ops == &yaffs_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_UCFS_FILE
    if (file->file_ops == &ucfs_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_FILEX_FILE
    if (file->file_ops == &filex_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_CRASHFS_FILE
    if (file->file_ops == &crashfs_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_RAMFS_FILE
    if (file->file_ops == &ramfs_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_STDIO_FILE
    if (file->file_ops == &stdio_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_FATFS_FILE
    if (file->file_ops == &fatfs_file_ops) return DB_NOERROR;
#endif

#ifdef HAVE_LITTLEFS_FILE
    if (file->file_ops == &littlefs_file_ops) return DB_NOERROR;
#endif

    /* Add new file interface code above this line. */

#ifdef HAVE_EXAMPLE_FILE
    if (file->file_ops == &example_file_ops) return DB_NOERROR;
#endif

    return set_db_error( DB_EINVAL );
}
#else

#define VALID_FILE_PTR(file) DB_NOERROR

#endif

DBDLL_API os_file_t os_file_open(const db_fname_t* file_name, uint32_t flags )
{
    os_file_ops_t * fops = NULL;
    uint32_t tag = flags & OS_FILE_FS_MASK;
    os_file_t file;
    int rc;

    FS_THROW_RES( FS_FILE_OPEN, (void*)NULL );

    if (tag == OS_FILE_DEFFS) {
        /* Default file interface selected. */
#if defined(HAVE_WIN32_FILE)
        tag = OS_FILE_WIN32;
#elif defined(HAVE_POSIX_FILE)
        tag = OS_FILE_POSIX;
#elif defined(HAVE_YAFFS_FILE)
        tag = OS_FILE_YAFFS;
#elif defined(HAVE_UCFS_FILE)
        tag = OS_FILE_UCFS;
#elif defined(HAVE_FILEX_FILE)
        tag = OS_FILE_FILEX;
#elif defined(HAVE_FATFS_FILE)
        tag = OS_FILE_FATFS;
#elif defined(HAVE_LITTLEFS_FILE)
        tag = OS_FILE_LITTLEFS;
#elif defined(HAVE_STDIO_FILE)
        tag = OS_FILE_STDIO;
        /* Add new file interface code above at the desired level of
         * precedence. */
#elif defined(HAVE_EXAMPLE_FILE)
        tag = OS_FILE_EXAMPLE;
#elif defined(HAVE_RAMFS_FILE)
        tag = OS_FILE_RAMFS;
#endif
    }

    switch( tag )
    {
    case OS_FILE_WIN32:
#ifdef HAVE_WIN32_FILE
        fops = &win32_file_ops;
#endif
        break;

    case OS_FILE_POSIX:
#ifdef HAVE_POSIX_FILE
        fops = &posix_file_ops;
#endif
        break;

    case OS_FILE_YAFFS:
#ifdef HAVE_YAFFS_FILE
        fops = &yaffs_file_ops;
#endif
        break;

    case OS_FILE_UCFS:
#ifdef HAVE_UCFS_FILE
        fops = &ucfs_file_ops;
#endif
        break;

    case OS_FILE_FILEX:
#ifdef HAVE_FILEX_FILE
        fops = &filex_file_ops;
#endif
        break;

    case OS_FILE_RAMFS:
#ifdef HAVE_RAMFS_FILE
        fops = &ramfs_file_ops;
#endif
        break;

    case OS_FILE_STDIO:
#ifdef HAVE_STDIO_FILE
        fops = &stdio_file_ops;
#endif
        break;

    case OS_FILE_FATFS:
#ifdef HAVE_FATFS_FILE
        fops = &fatfs_file_ops;
#endif
        break;

    case OS_FILE_LITTLEFS:
#ifdef HAVE_LITTLEFS_FILE
        fops = &littelfs_file_ops;
#endif
        break;

    /* Add new file interface code above this line. */

    case OS_FILE_EXAMPLE:
#ifdef HAVE_EXAMPLE_FILE
        fops = &example_file_ops;
#endif
        break;
    }

    if (fops == NULL) {
        set_db_error(DB_EINVFS);
        return NULL;
    }

    file = (os_file_t) DB_MALLOC( sizeof(struct os_file_s) );
    if (file == NULL)
        return NULL;

    DB_ASSERT( fops->open != NULL );
    file->file_flags = flags;
    rc = fops->open(file, file_name, flags);
    if (DB_FAILED(rc)) {
        DB_FREE( file );
        /* Assert that the error code was set correctly. */
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "Error opening file: %d", rc));
        DB_ASSERT(rc == get_db_error());
        return NULL;
    }

    file->file_ops = fops;

#ifdef HAVE_CRASHFS_FILE
    /* crashfs wrapper */
    if (flags & OS_FILE_CRASHFS) {
        os_file_t crashfs_file;

        crashfs_file = DB_MALLOC( sizeof(struct os_file_s) );
        if (crashfs_file == NULL) {
            fops->close(file);
            DB_FREE( file );
            return NULL;
        }

        crashfs_file->file_flags = file->file_flags;
        crashfs_file->file_union.crashfs_file.wrapped_file = file;

        if (DB_FAILED(crashfs_file_ops.open(crashfs_file, file_name, flags))) {
            fops->close(file);
            DB_FREE( file );
            DB_FREE( crashfs_file );
            return NULL;
        }

        crashfs_file->file_ops = &crashfs_file_ops;
        return crashfs_file;
    }
#endif

#ifdef DB_FILE_SNAPSHOT
    os_open_file_list_add(file, file_name);
#endif

#ifdef DB_DEBUG
    os_atomic_inc( &cur_file_count );
#endif
    return file;
}

DBDLL_API int os_file_close(os_file_t file)
{
    if (file == NULL)
        return set_db_error(DB_EINVAL);

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(file) );

    DB_ASSERT( file->file_ops->close != NULL );

#ifdef DB_FILE_SNAPSHOT
    /* Remove file from list whether or not close succeeds. */
    os_open_file_list_remove(file);
#endif

    DB_THROW_ERROR( file->file_ops->close(file) );
    file->file_ops = NULL;
    DB_FREE(file);

#ifdef DB_DEBUG
    os_atomic_dec( &cur_file_count );
#endif

    return DB_NOERROR;
}

DBDLL_API int os_file_flush(os_file_t file)
{
    timer_declare(timer);

    if (file == NULL)
        return set_db_error(DB_EINVAL);

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(file) );
    DB_ASSERT( file->file_ops->flush != NULL );

    THROW_ERROR( FS_CHECK( FS_FILE_FLUSHING ) );
    timer_start(timer);
    DB_THROW_ERROR( file->file_ops->flush(file) );
    timer_store_elapsed(timer, elapsed_time_write);
    THROW_ERROR( FS_CHECK( FS_FILE_FLUSH ) );

    return DB_NOERROR;
}

DBDLL_API int os_file_seek(os_file_t file, db_off_t off, int set)
{
    if (file == NULL || off < 0)
        return set_db_error(DB_EINVAL);

    DB_REQUIRE( set == OS_SEEK_SET || set == OS_SEEK_CUR || set == OS_SEEK_END,
        set_db_error(DB_EINVAL));

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    if (file->file_flags & OS_FILE_BLOCK)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(file) );

    DB_ASSERT( file->file_ops->seek != NULL );
    DB_THROW_ERROR( file->file_ops->seek(file, off, set) );
    return DB_NOERROR;
}

DBDLL_API db_off_t os_file_tell(os_file_t file)
{
    db_off_t result;

    if (file == NULL)
        return set_db_error(DB_EINVAL), -1;

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE), -1;

    if (file->file_flags & OS_FILE_BLOCK)
        return set_db_error(DB_ESTATE), -1;

    DB_THROW_ERROR( VALID_FILE_PTR(file) );
    DB_ASSERT( file->file_ops->tell != NULL );
    if ( (result = file->file_ops->tell(file)) < 0) {
        set_db_error( (int) result);
        return result;
    }
    return result;
}

/* read and write blocks from file, used with OS_FILE_BLOCK */
DBDLL_API int os_file_bread(os_file_t file, db_off_t off, void * buf, db_ssize_t size)
{
    int rc;
    timer_declare(timer);

    if (file == NULL || off < 0 || size < 0 || IMPLY( size > 0, buf == 0))
    {
        rc = DB_EINVAL;
        goto err;
    }

    if (file->file_ops == NULL) {
        rc = DB_ESTATE;
        goto err;
    }

    if ((file->file_flags & OS_FILE_BLOCK) == 0) {
        rc = DB_ESTATE;
        goto err;
    }

    THROW_ERROR_TO( rc = VALID_FILE_PTR(file), err );
    DB_ASSERT( file->file_ops->bread != NULL );
    THROW_ERROR_TO( rc = FS_CHECK( FS_FILE_READ ), err );
    timer_start(timer);
    THROW_ERROR_TO( rc = file->file_ops->bread(file, off, buf, size), os_err );
    timer_store_elapsed(timer, elapsed_time_read);
    return DB_NOERROR;

os_err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file->bread failed with %d", rc));
    return set_db_error(rc);

err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file_bread failed with %d", rc));
    return set_db_error(rc);
}

DBDLL_API int os_file_bwrite(os_file_t file, db_off_t off, const void * buf, db_ssize_t size, uint32_t flags)
{
    int rc;
    timer_declare(timer);

    if (file == NULL || off < 0 || size < 0 || IMPLY(size > 0, buf == 0)) {
        rc = DB_EINVAL;
        goto err;
    }

    if ( flags != OS_WRITE_LAZY && flags != OS_WRITE_DIRECT) {
        rc = DB_EINVAL;
        goto err;
    }

    if (file->file_ops == NULL) {
        rc = DB_ESTATE;
        goto err;
    }

    if ((file->file_flags & OS_FILE_BLOCK) == 0) {
        rc = DB_ESTATE;
        goto err;
    }

    THROW_ERROR_TO( rc = VALID_FILE_PTR(file), err );
    DB_ASSERT( file->file_ops->bwrite != NULL );

    if (!fs_safe()) {
        rc = DB_EDBGFAILURE;
        goto err;
    }

    THROW_ERROR_TO( rc = FS_CHECK( FS_FILE_WRITE ), err );
    timer_start(timer);
    THROW_ERROR_TO( rc = file->file_ops->bwrite(file, off, buf, size, flags), os_err );
    timer_store_elapsed(timer, elapsed_time_write);
    return DB_NOERROR;

os_err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file->bwrite failed with %d", rc));
    return set_db_error(rc);

err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file_bwrite failed with %d", rc));
    return set_db_error(rc);
}

DBDLL_API int os_file_read(os_file_t file, void * buf, db_ssize_t size)
{
    int br;
    int rc;
    timer_declare(timer);

    if (file == NULL || size < 0 || IMPLY( size > 0, buf == 0))
    {
        rc = DB_EINVAL;
        goto err;
    }

    if (file->file_ops == NULL) {
        rc = DB_ESTATE;
        goto err;
    }

    THROW_ERROR_TO( rc = VALID_FILE_PTR(file), err );

    if (file->file_flags & OS_FILE_BLOCK) {
        rc = DB_ESTATE;
        goto err;
    }

    DB_ASSERT( file->file_ops->read != NULL );
    THROW_ERROR_TO( rc = FS_CHECK( FS_FILE_READ ), err );
    timer_start(timer);
    THROW_ERROR_TO( rc = br = file->file_ops->read(file, buf, size), os_err );
    timer_store_elapsed(timer, elapsed_time_read);
    return br;

os_err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file->read failed with %d", rc));
    return set_db_error(rc);

err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file_read failed with %d", rc));
    return set_db_error(rc);
}

DBDLL_API int os_file_write(os_file_t file, const void * buf, db_ssize_t size)
{
    int bw;
    int rc;
    timer_declare(timer);

    if (file == NULL || size < 0 || IMPLY( size > 0, buf == 0))
    {
        rc = DB_EINVAL;
        goto err;
    }

    if (file->file_ops == NULL) {
        rc = DB_ESTATE;
        goto err;
    }

    THROW_ERROR_TO( rc = VALID_FILE_PTR(file), err );
    if (file->file_flags & OS_FILE_BLOCK) {
        rc = DB_ESTATE;
        goto err;
    }
    DB_ASSERT( file->file_ops->write != NULL );

    if (!fs_safe()) {
        rc = DB_EDBGFAILURE;
        goto err;
    }

    THROW_ERROR_TO( rc = FS_CHECK( FS_FILE_WRITE ), err );
    timer_start(timer);
    THROW_ERROR_TO( rc = bw = file->file_ops->write(file, buf, size), os_err );
    timer_store_elapsed(timer, elapsed_time_write);
    return bw;

os_err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file->write failed with %d", rc));
    return set_db_error(rc);

err:
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "os_file_write failed with %d", rc));
    return set_db_error(rc);
}

DBDLL_API int os_file_chsize(os_file_t file, db_off_t size)
{
    timer_declare(timer);

    if (file == NULL || size < 0)
    {
        return set_db_error(DB_EINVAL);
    }

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(file) );
    DB_ASSERT( file->file_ops->chsize != NULL );

    THROW_ERROR( FS_CHECK( FS_FILE_WRITE ) );
    if (!fs_safe())
        return set_db_error(DB_EDBGFAILURE);

    timer_start(timer);
    DB_THROW_ERROR( file->file_ops->chsize(file, size) );
    timer_store_elapsed(timer, elapsed_time_write);
    return DB_NOERROR;
}

/* lock portion of file */
DBDLL_API int os_file_lock(os_file_t file, db_off_t off, db_off_t size, uint32_t flags)
{
    if (file == NULL || off < 0 || size < 0)
        return set_db_error(DB_EINVAL);

    DB_REQUIRE( (flags & ~OS_LOCK_MASK) == 0, set_db_error(DB_EINVAL));

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(file) );
    DB_ASSERT( file->file_ops->lock != NULL );
    DB_THROW_ERROR( file->file_ops->lock(file, off, size, flags) );
    return DB_NOERROR;
}

DBDLL_API db_off_t os_file_size(os_file_t file)
{
    if (file == NULL)
        return set_db_error(DB_EINVAL), -1;

    if (file->file_ops == NULL)
        return set_db_error(DB_ESTATE), -1;

    DB_THROW_ERROR( VALID_FILE_PTR(file) );
    DB_ASSERT( file->file_ops->size != NULL );
    return file->file_ops->size(file);
}

DBDLL_API int os_file_equal(os_file_t a, os_file_t b)
{
    if (a == NULL || b == NULL)
        return set_db_error(DB_EINVAL);

    if (a->file_ops == NULL || b->file_ops == NULL)
        return set_db_error(DB_ESTATE);

    DB_THROW_ERROR( VALID_FILE_PTR(a) );
    DB_THROW_ERROR( VALID_FILE_PTR(b) );
    DB_ASSERT( a->file_ops->equal != NULL );
    DB_ASSERT( b->file_ops->equal != NULL );
    /* do not mix interdomain files */
    if (a->file_ops != b->file_ops)
        return 0;
    return a->file_ops->equal(a, b);
}

DBDLL_API int os_pathcmp(const db_fname_t * a, const db_fname_t * b)
{
    while (true) {
        db_fname_t ca, cb;
        ca = *a;
        cb = *b;
        if (ca != cb) {
            return ca < cb ? -1 : +1;
        }
        else if (ca == 0) {
            return 0;
        }
        ++a;
        ++b;
    }
}

DBDLL_API int os_pathlen(const db_fname_t * str)
{
    int n = 0;

    while(*str != DB_FNAME_C('\0')) {
        ++str;
        ++n;
    }

    return n;
}

DBDLL_API int os_pathcpy(db_fname_t * dest, int dest_len, const db_fname_t * src)
{
    int rest = dest_len;
    while(rest > 0) {
        if ((*dest = *src) == 0)
            return dest_len - rest;
        ++dest;
        ++src;
        --rest;
    }

    if (rest) {
        *dest = 0;
    }
    /* variable used in later state, false-positive */
    //cppcheck-suppress unreadVariable 
    //cppcheck-suppress uselessAssignmentPtrArg
    ++dest;
    return dest_len;
}
