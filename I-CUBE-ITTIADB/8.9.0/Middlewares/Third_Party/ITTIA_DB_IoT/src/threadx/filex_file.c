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

/**
 * @file
 *
 * FileX file I/O interface.
 */
#include "ittia/os/os_config.h"

#ifdef HAVE_FILEX_FILE

#include "ittia/os/os_error.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_debug.h"
#include "ittia/os/os_malloc.h"
#include "ittia/os/threadx/filex_file.h"

#include "ittia/os/os_file.h"
#include "ittia/os/os_dir.h"
#include "os/os_file_ops.h"
#include "os/os_utf.h"
#include "os_utils.h"

#include "os/os_mockup.h"

#define dim(x) (sizeof(x) / sizeof(x[0]))

static FX_MEDIA *media_ptr = NULL;

static int filex_file_flush(os_file_t file);

DBDLL_API int db_set_filex_media(FX_MEDIA* media)
{
    media_ptr = media;
    return DB_NOERROR;
}

DBDLL_API void * db_get_filex_media(void)
{
    return media_ptr;
}

static int filex_error(UINT error_code)
{
    switch (error_code) {
        case FX_SUCCESS:
            return DB_NOERROR;
        case FX_NO_MORE_SPACE:
            return DB_ENOSPACE;
        case FX_INVALID_PATH:
            return DB_EINVPATH;
        case FX_INVALID_NAME:
            return DB_EINVAL;
        case FX_IO_ERROR:
            return DB_EIO;
        case FX_WRITE_PROTECT:
            return DB_EACCESS;
        case FX_NOT_OPEN:
            return DB_EBADF;
        case FX_END_OF_FILE:
            return DB_EEXTEND;
        case FX_NOT_FOUND:
            return DB_ENOENT;
        case FX_FILE_CORRUPT:
            /* TODO: application should run fx_media_check */
        case FX_ACCESS_ERROR:
        case FX_CALLER_ERROR:
        case FX_PTR_ERROR:
        case FX_MEDIA_NOT_OPEN:
            return DB_ESTATE;
        default:
            return DB_EOSERROR;
    }
}

/**
 * Open or create a file.
 * 
 * @param file
 *   File data structure. After opening, store a file handle or other
 *   identifier in a member of file->file_union.filex_file, which is an
 *   instance of filex_file_t.
 *
 * @param file_name
 *   Name of the file to open. For non-file block devices, use any appropriate
 *   naming convention. Character encoding is the current multi-byte code page,
 *   or UTF8 if the OS_FILE_UTF8_NAME flag is set.
 *
 * @param flags
 *   Flags may contain any of the following bit masks:
 *   - OS_FILE_READ:
 *     Open file for write access only.
 *   - OS_FILE_WRITE:
 *     Open file for read access only.
 *   .
 *   - OS_FILE_CREATE:
 *     Create file if it does not exist, otherwise open existing file.
 *   - OS_FILE_TRUNCATE:
 *     Truncate file to zero length.
 *   - OS_FILE_NEW:
 *     Create file if it does not exist. Fail if file exists and both
 *     OS_FILE_CREATE and OS_FILE_NEW are used.
 *   .
 *   - OS_FILE_BINARY:
 *     Open file in binary mode, implicit for OS_FILE_BLOCK.
 *   .
 *   - OS_FILE_BLOCK:
 *     The file will be accessed with bread and bwrite. When OS_FILE_BLOCK is
 *     not set, the file will be accessed with seek, read, and write.
 *   - OS_FILE_NOCACHE:
 *     Disable os caching on file, used with OS_FILE_BLOCK.
 *   - OS_FILE_TEMPORARY:
 *     Delete file after closing.
 *   - OS_FILE_THREAD:
 *     Enable thread safe file access.
 *   - OS_FILE_UTF8_NAME:
 *     File name is in UTF-8 encoding.
 *
 * The flag OS_FILE_TEMPORARY can be silently ignored as it is currently not used by the ITTIA DB kernel.
 *
 * After opening the file, if read() or write() are called before seek(), they
 * should access the beginning of the file. Note that read() and write() are
 * never used if the OS_FILE_BLOCK flag is set when the file is opened.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXIST:
 *     File already exists.
 *   - DB_ENOENT:
 *     File not found.
 *   - DB_EACCESS:
 *     Access denied.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_open(os_file_t file, const db_fname_t * file_name, uint32_t flags)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT open_type;
    UINT status;
#ifdef HAVE_THREADS
    int rc;
#endif
    int pathlen = os_pathlen(file_name) + FX_MAXIMUM_PATH + 2;

    if (flags & OS_FILE_UTF8_NAME) {
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: FileX OS_FILE_UTF8_NAME"));
        return set_db_error(DB_ENOTIMPL);
    }

    filex_file->media_ptr = media_ptr;
    filex_file->file_name = (CHAR*) DB_MALLOC(pathlen * sizeof(CHAR));
    if (filex_file->file_name == NULL)
        return set_db_error(DB_ENOMEM);

    if (flags & OS_FILE_CREATE) {
        status = fx_file_create(filex_file->media_ptr, (CHAR*) file_name);

        if (status != FX_SUCCESS && (flags & OS_FILE_NEW)) {
            DB_FREE(filex_file->file_name);
            return status == FX_ALREADY_CREATED ? set_db_error(DB_EEXIST) : set_db_error(filex_error(status));
        }
    }

    if (flags & OS_FILE_WRITE)
        open_type = FX_OPEN_FOR_WRITE;
    else if (flags & OS_FILE_READ)
        open_type = FX_OPEN_FOR_READ;
    else {
        DB_FREE(filex_file->file_name);
        return set_db_error(DB_EOSERROR);
    }

    memset( &filex_file->fhandle, 0, sizeof filex_file->fhandle );
    status = fx_file_open(filex_file->media_ptr, &filex_file->fhandle, (CHAR*) file_name, open_type);
    if (status != FX_SUCCESS) {
        DB_FREE(filex_file->file_name);
        return set_db_error(filex_error(status));
    }

#ifdef HAVE_THREADS
    if ((rc = os_mutex_init(&file->file_union.filex_file.cs)) < 0) {
        DB_FREE(filex_file->file_name);
        fx_file_close(&filex_file->fhandle);
        return rc;
    }
#endif

    CHAR* default_directory = FX_NULL;
    int copied = 0;
    /* Check working directory for current thread first. */
    status = fx_directory_local_path_get(filex_file->media_ptr, &default_directory);
    /* Otherwise get the global working directory. */
    if (default_directory == FX_NULL)
        status = fx_directory_default_get(filex_file->media_ptr, &default_directory);
    if (default_directory != FX_NULL)
        copied += os_pathcpy(filex_file->file_name + copied, pathlen, default_directory);
    copied += os_pathcpy(filex_file->file_name + copied, pathlen, "\\");
    copied += os_pathcpy(filex_file->file_name + copied, pathlen, file_name);

    if (flags & OS_FILE_TRUNCATE)
        fx_file_truncate(&filex_file->fhandle, 0);
    
    /* FileX seeks to the end of the file by default. Seek to the beginning if
     * block access will not be used. */
    if ((file->file_flags & OS_FILE_BLOCK) == 0)
        fx_file_seek(&filex_file->fhandle, 0);

    return DB_NOERROR;
}

/**
 * Close a previously opened file.
 *
 * @param file
 *   File data structure
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_close(os_file_t file)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;
#ifdef HAVE_THREADS
    int rc;
#endif

    status = fx_file_close(&filex_file->fhandle);

    if (filex_file->file_name != NULL)
        DB_FREE(filex_file->file_name);

    if (status != FX_SUCCESS)
        return filex_error(status);

#ifdef HAVE_THREADS
    if ((rc = os_mutex_destroy(&file->file_union.filex_file.cs)) < 0)
        return rc;
#endif

    return DB_NOERROR;
}

/**
 * Read @a size bytes from the file at position @a off into @a buf.
 *
 * @param file
 *   File data structure.
 *   
 * @param off
 *   Offset from which to start reading, in bytes.
 *
 * @param buf
 *   Destination buffer. Must be large enough for @a size bytes.
 *
 * @param size
 *   Number of bytes to read from the file.
 *
 * @post
 *   File pointer may move.
 *
 * When HAVE_THREADS is defined, this operation must be thread-safe. If the
 * implementation must position the file pointer before reading, these
 * operations must be enclosed in a critical section.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXTEND:
 *     No bytes were read.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_bread(os_file_t file, db_off_t off, void * buf, db_ssize_t size)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    ULONG br;
    UINT status;
    int rc;

#ifdef HAVE_THREADS
	/** begin critical section */

    if ((rc = os_mutex_lock(&file->file_union.filex_file.cs)) < 0)
        return rc;
#endif

    status = fx_file_seek(&filex_file->fhandle, off);
    if (status != FX_SUCCESS) {
        rc = filex_error(status);
#ifdef HAVE_THREADS
        os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
        return rc;
    }

    status = fx_file_read(&filex_file->fhandle, buf, size, &br);
    if (status != FX_SUCCESS) {
        rc = filex_error(status);
#ifdef HAVE_THREADS
        os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
        return rc;
    }

#ifdef HAVE_THREADS
	/** end critical section */
    if ((rc = os_mutex_unlock(&file->file_union.filex_file.cs)) < 0)
        return rc;
#endif

	if (br == 0)
		return DB_EEXTEND;

	if (br != size)
		return DB_EIO;

    return DB_NOERROR;
}

/**
 * Write @a size bytes from @a buf to the file at the position given by @a off.
 *
 * @param file
 *   File data structure.
 *
 * @param off
 *   Offset at which to start writing, in bytes.
 *
 * @param buf
 *   Source buffer. Must be large enough for @a size bytes.
 *
 * @param size
 *   Number of bytes to write.
 *
 * @param wflags
 *   Flags may contain any of the following bit masks:
 *   - OS_WRITE_DIRECT:
 *     Flush data to persistent storage media immediately after write and
 *     before returning.
 *
 * @post
 *   File pointer may move.
 *
 * When HAVE_THREADS is defined, this operation must be thread-safe. If the
 * implementation must position the file pointer before reading, these
 * operations must be enclosed in a critical section.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_bwrite(os_file_t file, db_off_t off, const void * buf, db_ssize_t size, uint32_t wflags)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;
    int rc;

#ifdef HAVE_THREADS
	/** begin critical section */

    if ((rc = os_mutex_lock(&file->file_union.filex_file.cs)) < 0)
        return rc;
#endif

    if (off > filex_file->fhandle.fx_file_current_file_size) {
        /* Write starts beyond the end of the file. */
        const size_t buffer_size = 256;
        void* buffer = NULL;
        
        /* Allocate space up to and including the new block, if necessary. */
        while (off + size > filex_file->fhandle.fx_file_current_available_size) {
            ULONG actual_size_allocated;
            status = fx_file_best_effort_allocate(&filex_file->fhandle, off + size - filex_file->fhandle.fx_file_current_available_size, &actual_size_allocated);
            
            if (status != FX_SUCCESS) {
                rc = filex_error(status);
#ifdef HAVE_THREADS
                os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
                return rc;
            }            
        }

        /* Move to the end of the file. */
        fx_file_relative_seek(&filex_file->fhandle, 0, FX_SEEK_END);
        
        buffer = DB_MALLOC(buffer_size);
        if (buffer == NULL) {
#ifdef HAVE_THREADS
            os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
            return DB_ENOMEM;
        }

        /* Fill the file with zeros up to the offset. */
        memset(buffer, 0, buffer_size);        
        while (off > filex_file->fhandle.fx_file_current_file_size) {
            ULONG write_size = off - filex_file->fhandle.fx_file_current_file_size > buffer_size ? buffer_size : off - filex_file->fhandle.fx_file_current_file_size;
            status = fx_file_write(&filex_file->fhandle, buffer, write_size);
            if (status != FX_SUCCESS) {
                rc = filex_error(status);
                DB_FREE(buffer);
#ifdef HAVE_THREADS
                os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
                return rc;
            }
        }
        DB_FREE(buffer);
    }
    else {
        status = fx_file_seek(&filex_file->fhandle, off);
        if (status != FX_SUCCESS) {
            rc = filex_error(status);
#ifdef HAVE_THREADS
            os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
            return rc;
        }
    }

    DB_ASSERT(filex_file->fhandle.fx_file_current_file_offset == off);
    status = fx_file_write(&filex_file->fhandle, (VOID*) buf, size);
    if (status != FX_SUCCESS) {
        rc = filex_error(status);
#ifdef HAVE_THREADS
        os_mutex_unlock(&file->file_union.filex_file.cs);
#endif
        return rc;
    }

#ifdef HAVE_THREADS
	/** end critical section */
    if ((rc = os_mutex_unlock(&file->file_union.filex_file.cs)) < 0)
        return rc;
#endif

    if (wflags == OS_WRITE_DIRECT)
        return filex_file_flush(file);

    return DB_NOERROR;
}

/**
 * Change the size of the file to @a size bytes.
 *
 * @param file
 *   File data structure.
 *
 * @param size
 *   New file size in bytes.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXTEND:
 *     Cannot extend file size.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_chsize(os_file_t file, db_off_t size)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;

    status = fx_file_truncate(&filex_file->fhandle, size);
    if (status != FX_SUCCESS)
        return filex_error(status);
    return DB_NOERROR;
}

/**
 * Flush all previously-written data to persistent storage media.
 *
 * Temporary storage devices, such as memory, can ignore this operation.
 *
 * @param file
 *   File data structure.
 *
 * @return
 *   - DB_NOERROR:
 *     All data has been flushed successfully.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXTEND:
 *     Cannot extend file size.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_flush(os_file_t file)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;

    status = fx_media_flush(filex_file->media_ptr);
    if (status != FX_SUCCESS)
        return filex_error(status);
    return DB_NOERROR;
}

/**
 * Lock a portion of the file.
 *
 * @param file
 *   File data structure.
 *
 * @param off
 *   Offset, in bytes, to start locking the file.
 *
 * @param size
 *   Number of bytes to lock.
 *
 * @param flags
 *   - OS_LOCK_READ:
 *     Obtain a shared lock.
 *   - OS_LOCK_WRITE:
 *     Obtain an exclusive lock.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXTEND:
 *     Cannot extend file size.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_lock(os_file_t file, db_off_t off, db_off_t size, uint32_t flags)
{
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: FileX file lock"));
    return DB_ENOTIMPL;
}

/**
 * Get the current size of a file.
 *
 * @param file
 *   File data structure.
 *
 * @return
 *   Size of the file in bytes. A negative error code will be returned in case
 *   of error.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static db_off_t filex_file_size(os_file_t file)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;
    ULONG size;

    status = fx_directory_information_get(filex_file->media_ptr, filex_file->file_name, FX_NULL, &size, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL, FX_NULL);

    if (status != FX_SUCCESS)
        return filex_error(status);

    return size;
}

/**
 * Position the file pointer. Used with #filex_file_read and
 * #filex_file_write.
 *
 * @param file
 *   File data structure.
 *
 * @param off
 *
 * @param orig
 *   - OS_SEEK_SET:
 *     Set position to @a off bytes from the beginning of the file.
 *   - OS_SEEK_CUR:
 *     Set position to @a off bytes from the current position.
 *   - OS_SEEK_END:
 *     Set position to @a off bytes from the end of the file.
 *
 * @post
 *   The position of the file pointer is changed.
 *
 * @return
 *   - DB_NOERROR:
 *     Success.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_seek(os_file_t file, db_off_t off, int orig)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status, seek_from;

    switch (orig) {
        case OS_SEEK_SET:
            seek_from = FX_SEEK_BEGIN;
            break;
        case OS_SEEK_CUR:
            seek_from = off >= 0 ? FX_SEEK_FORWARD : FX_SEEK_BACK;
            if (off < 0)
                off = -off;
            break;
        case OS_SEEK_END:
            seek_from = FX_SEEK_END;
            break;
        default:
            return DB_EINVAL;
    }

    status = fx_file_relative_seek(&filex_file->fhandle, (ULONG)off, seek_from);

    if (status != FX_SUCCESS)
        return filex_error(status);
    return DB_NOERROR;
}

/**
 * Get the current file pointer position relative to the beginning of the file.
 *
 * @param file
 *   File data structure.
 *
 * @return
 *   - Non-negative value: current file pointer position.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EOSERROR:
 *     Other error.
 */
static db_off_t filex_file_tell(os_file_t file)
{
    filex_file_t * filex_file = &file->file_union.filex_file;

    return filex_file->fhandle.fx_file_current_file_offset;
}

/**
 * Read data from a file at the current file pointer position.
 *
 * @param file
 *   File data structure.
 *
 * @param buf
 *   Destination buffer. Must be large enough for @a size bytes.
 *
 * @param size
 *   Number of bytes to read from the file.
 *
 * @post
 *   After reading, the file pointer is advanced by @a size bytes.
 *
 * @return
 *   Number of bytes read. A negative error code will be returned in case of
 *   error.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_read(os_file_t file, void * buf, db_ssize_t size)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;
    ULONG br;

    status = fx_file_read(&filex_file->fhandle, buf, size, &br);
    if (status == FX_END_OF_FILE) {
        br = 0;
    }
    else if (status != FX_SUCCESS) {
        return filex_error(status);
    }

    return br;
}

/**
 * Write data to a file at the current file pointer.
 *
 * @param file
 *   File data structure.
 *
 * @param buf
 *   Source buffer. Must be large enough for @a size bytes.
 *
 * @param size
 *   Number of bytes to write.
 *
 * @post
 *   After reading, the file pointer is advanced by @a size bytes.
 *
 * @return
 *   Number of bytes written. A negative error code will be returned in case of
 *   error.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_ENOMEM:
 *     Not enough memory.
 *   - DB_EEXTEND:
 *     Cannot extend file size.
 *   - DB_ELOCKED:
 *     File is locked.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_write(os_file_t file, const void * buf, db_ssize_t size)
{
    filex_file_t * filex_file = &file->file_union.filex_file;
    UINT status;

    status = fx_file_write(&filex_file->fhandle, (VOID*) buf, size);
    if (status != FX_SUCCESS) {
        return filex_error(status);
    }

    return size;
}

/**
 * Compare two file data structures to determine if they represent the same
 * underlying file.
 *
 * @param a
 *   First file data structure.
 * @param b
 *   Second file data structure.
 *
 * @return
 *   True if @a a and @a b represent the same file, false if they do not, or a
 *   negative error code in case of error.
 *   - DB_EBADF:
 *     Invalid file handle.
 *   - DB_EOSERROR:
 *     Other error.
 */
static int filex_file_equal(os_file_t a, os_file_t b)
{
    filex_file_t * filex_file_a = &a->file_union.filex_file;
    filex_file_t * filex_file_b = &b->file_union.filex_file;

    return filex_file_a->media_ptr == filex_file_b->media_ptr && os_pathcmp(filex_file_a->file_name, filex_file_b->file_name) == 0;
}

#if !defined(HAVE_WIN32_FILE) && !defined(HAVE_POSIX_FILE)

/**
 * Determine the uniform path for a file name. Generally, @a file_name is
 * converted from a relative path to an absolute path.
 *
 * @param file_name
 *   Absolute or relative file name. Encoding can be either multi-byte or UTF8.
 *
 * @param [out] buf
 *   Uniform path to @a file_name. The string is NUL-terminated, unless it is
 *   truncated. Encoding is always system default.
 *
 * @param buf_len
 *   Size of @a buf in characters. Use 0 to determine the required buffer size.
 *
 * @param flags
 *   Bitmask of file mode flags:
 *   - OS_FULL_PATH_UTF8: @a file_name uses UTF-8 encoding, not system encoding.
 *     However, @a buf uses system encoding whether or not this flag is set.
 *
 * @return
 *   The number of characters in the uniform path name, even if the result is
 *   truncated in @a buf. If greater than @a buf_len, call os_full_path again
 *   with a larger buffer. On error, the return value is the current error code.
 */
DBDLL_API int os_full_path(const db_fname_t * file_name,
                           db_fname_t * buf,
                           int buf_len,
                           int flags)
{

    if (file_name == NULL
        || (buf == NULL && buf_len > 0)
        || (flags & ~(OS_FULL_PATH_UTF8 | OS_FULL_PATH_IDENTITY)) != 0)
        return set_db_error( DB_EINVAL );

    if (flags & OS_FULL_PATH_UTF8) {
#ifndef DB_EXCLUDE_UNICODE
        char uname[OS_MAX_PATH];
        DB_THROW_ERROR( db_utf2mbs(uname, dim(uname), (const utfchar_t*)file_name, os_pathlen(file_name)) );
        return os_full_path(uname, buf, buf_len, flags & ~OS_FULL_PATH_UTF8);
#else
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: FileX OS_FULL_PATH_UTF8"));
        return set_db_error(DB_ENOTIMPL);
#endif
    }
    
    /* This implementation assumes that all paths are full paths. */
    os_pathcpy(buf, buf_len, file_name);
    return os_pathlen(file_name);
}

/**
 * Rename a file.
 */
DBDLL_API int
os_file_rename(const db_fname_t * cur_name, const db_fname_t * new_name)
{
    UINT status;
    
    status = fx_file_rename(media_ptr, (CHAR *)cur_name, (CHAR *)new_name);
    if (status != FX_SUCCESS) {
        return filex_error(status);
    }
    
    return DB_NOERROR;
}

/**
 * Remove a file from the file system.
 */
DBDLL_API int
os_file_remove(const db_fname_t * name)
{
    UINT status;

    if (DB_SUCCESS(ramfs_file_remove(name)))
        ;
    else if ((status = fx_file_delete(media_ptr, (CHAR*)name)) != FX_SUCCESS) {
        return filex_error(status);
    }
    
    return DB_NOERROR;
}

/**
 * Determine whether a file exists.
 * @return
 *   true if file exists, false if it does not.
 */
DBDLL_API int
os_file_exist(const db_fname_t * name)
{
    FX_FILE fhandle;
    UINT status;
    
    status = fx_file_open(media_ptr, &fhandle, (CHAR *) name, FX_OPEN_FOR_READ_FAST);
    
    if (status == FX_SUCCESS) {
        fx_file_close(&fhandle);
        return 1;
    }
    
    return 0;
}

/**
 * Remove all files matching a glob-style mask.
 */
DBDLL_API int
os_file_remove_mask(const db_fname_t * mask)
{
    int result;
    os_dir_t dir;
    dir = os_dir_open(mask, OS_DIR_MASK_PATH | OS_DIR_ENUM_FILES);

    if (dir == NULL) {
        result = get_db_error();
    }
    else {
        do {
            const db_fname_t * fname = os_dir_next(dir, NULL);
            if (fname == NULL) {
                break;
            }

            result = os_file_remove(fname);
        } while (result == DB_NOERROR);

        result = os_dir_close(dir);
    }

    return result;
}

#endif

/**
 * File operations for the filex file I/O interface.
 */
const os_file_ops_t filex_file_ops = 
{
    filex_file_open,
    filex_file_close,
    filex_file_flush,
    filex_file_seek,
    filex_file_tell,
    filex_file_bread,
    filex_file_bwrite,
    filex_file_read,
    filex_file_write,
    filex_file_chsize,
    filex_file_lock,
    filex_file_size,
    filex_file_equal
};

#endif /* HAVE_FILEX_FILE */
