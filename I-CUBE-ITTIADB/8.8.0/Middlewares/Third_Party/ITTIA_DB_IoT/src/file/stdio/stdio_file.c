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

/**
 * @file
 *
 * ITTIA DB file I/O interface using fopen from stdio.h.
 */
#include "ittia/os/os_config.h"

#ifdef HAVE_STDIO_FILE

#include "ittia/os/os_error.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_debug.h"

#include "ittia/os/os_file.h"
#include "os/os_file_ops.h"

#include "os/os_mockup.h"

static int stdio_file_flush_handle(FILE * fhandle);

int os_stdio_error(FILE* fhandle)
{
    return set_db_error(DB_EOSERROR);
}

/**
 * Open or create a file.
 *
 * @param file
 *   File data structure. After opening, store a file handle or other
 *   identifier in a member of file->file_union.stdio_file, which is an
 *   instance of stdio_file_t.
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
 *     Optimize file for block access.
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
static int stdio_file_open(os_file_t file, const db_fname_t * file_name, uint32_t flags)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;
#ifdef HAVE_THREADS
    int rc;
#endif

    FILE* fhandle = NULL;

    if (!(flags & OS_FILE_TRUNCATE))
        fhandle = fopen(file_name, (flags & OS_FILE_WRITE) ? "r+b" : "rb");

    if ((fhandle == NULL /* && errno == ENOENT*/ && (flags & OS_FILE_CREATE)) || (flags & OS_FILE_TRUNCATE)) {
        /* File may not exist: try to create it. */
        fhandle = fopen(file_name, "w+b");
    }
    else {
        if ((flags & OS_FILE_CREATE) && (flags & OS_FILE_NEW)) {
            /* Can't create file because it already exists. */
            fclose(fhandle);
            fhandle = NULL;
            return set_db_error(DB_EEXIST);
        }
    }

    if (fhandle == NULL)
        return set_db_error(DB_ENOENT);

#ifdef HAVE_THREADS
    if ((rc = os_mutex_init(&stdio_file->cs)) < 0) {
        fclose(fhandle);
        return rc;
    }
#endif

    stdio_file->fhandle = fhandle;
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
static int stdio_file_close(os_file_t file)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

#ifdef HAVE_THREADS
    (void)os_mutex_close(&stdio_file->cs);
#endif

    if (stdio_file->fhandle != NULL) {
        if (fclose(stdio_file->fhandle) == 0) {
            /* File handle is no longer valid. */
            stdio_file->fhandle = NULL;
#if 1
            return DB_NOERROR;
#else
            return set_db_error(DB_EOSERROR);
#endif
        }
        stdio_file->fhandle = NULL;
    }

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
static int stdio_file_bread(os_file_t file, db_off_t off, void * buf, db_ssize_t size)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int rc, br;

    if (stdio_file->fhandle == NULL)
        DB_RAISE_ERROR(DB_ESTATE);

#ifdef HAVE_THREADS
    /** begin critical section */

    if ((rc = os_mutex_lock(&stdio_file->cs)) < 0)
        return rc;
#endif

    if (fseek(stdio_file->fhandle, off, SEEK_SET) < 0) {
        rc = os_stdio_error(stdio_file->fhandle);
#ifdef HAVE_THREADS
        os_mutex_unlock(&stdio_file->cs);
#endif
        return rc;
    }

    br = fread(buf, 1, size, stdio_file->fhandle);

    if (br < 0) {
        rc = os_stdio_error(stdio_file->fhandle);
#ifdef HAVE_THREADS
        os_mutex_unlock(&stdio_file->cs);
#endif

        return rc;
    }

#ifdef HAVE_THREADS
    /** end critical section */
    if ((rc = os_mutex_unlock(&stdio_file->cs)) < 0)
        return rc;
#endif

    if (br == 0)
        DB_RAISE_ERROR(DB_EEXTEND);

    if (br != size) {
#if 0
        if (ferror(stdio_file->fhandle)) {
            perror("Read error\n");
        }
        if (feof(stdio_file->fhandle)) {
            int tell = ftell(stdio_file->fhandle);
            fprintf(stderr, "EOF reached at %d + %d = %d\n", (int)off, br, tell);
        }
#endif
        DB_RAISE_ERROR(DB_EIO);
    }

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
static int stdio_file_bwrite(os_file_t file, db_off_t off, const void * buf, db_ssize_t size, uint32_t wflags)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int rc, bw;

    if (stdio_file->fhandle == NULL)
        DB_RAISE_ERROR(DB_ESTATE);

#ifdef HAVE_THREADS
    /** begin critical section */
    if ((rc = os_mutex_lock(&stdio_file->cs)) < 0)
        return rc;
#endif

    if (fseek(stdio_file->fhandle, off, SEEK_SET) < 0) {
        rc = os_stdio_error(stdio_file->fhandle);
#ifdef HAVE_THREADS
        os_mutex_unlock(&stdio_file->cs);
#endif
        return rc;
    }

    bw = fwrite(buf, 1, size, stdio_file->fhandle);
    if (bw < 0) {
        rc = os_stdio_error(stdio_file->fhandle);
#ifdef HAVE_THREADS
        os_mutex_unlock(&stdio_file->cs);
#endif
        return rc;
    }

#ifdef HAVE_THREADS
    /** end critical section */
    if ((rc = os_mutex_unlock(&stdio_file->cs)) < 0)
        return rc;
#endif

    if (bw != size)
        return os_stdio_error(stdio_file->fhandle);

    if (wflags == OS_WRITE_DIRECT)
        return stdio_file_flush_handle(stdio_file->fhandle);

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
static int stdio_file_chsize(os_file_t file, db_off_t size)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    /* TODO: implement. */

    return DB_NOERROR;
}

static int stdio_file_flush_handle(FILE * fhandle)
{
    if (fflush(fhandle) != 0) {
        return os_stdio_error(fhandle);
    }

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
static int stdio_file_flush(os_file_t file)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    stdio_file_flush_handle(stdio_file->fhandle);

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
static int stdio_file_lock(os_file_t file, db_off_t off, db_off_t size, uint32_t flags)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    /* TODO: implement */

    return DB_NOERROR;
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
static db_off_t stdio_file_size(os_file_t file)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    db_off_t off = 0;

    int curr = ftell(stdio_file->fhandle);
    fseek(stdio_file->fhandle, 0, SEEK_END);
    off = ftell(stdio_file->fhandle);
    fseek(stdio_file->fhandle, curr, SEEK_SET);

    return off;
}

/**
 * Position the file pointer. Used with #stdio_file_read and
 * #stdio_file_write.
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
static int stdio_file_seek(os_file_t file, db_off_t off, int orig)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int o = SEEK_SET;

    switch(orig) {
    case OS_SEEK_SET: o = SEEK_SET; break;
    case OS_SEEK_CUR: o = SEEK_CUR; break;
    case OS_SEEK_END: o = SEEK_END; break;
    default: DB_RAISE_ERROR(DB_EINVAL);
    }

    if (fseek(stdio_file->fhandle, off, o) < 0)
        return os_stdio_error(stdio_file->fhandle);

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
static db_off_t stdio_file_tell(os_file_t file)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int off = ftell(stdio_file->fhandle);

    if (off < 0)
        return os_stdio_error(stdio_file->fhandle);

    return off;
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
static int stdio_file_read(os_file_t file, void * buf, db_ssize_t size)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int rc;

    rc = fread(buf, 1, size, stdio_file->fhandle);

    if (rc < 0)
        return os_stdio_error(stdio_file->fhandle);

    return rc;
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
static int stdio_file_write(os_file_t file, const void * buf, db_ssize_t size)
{
    stdio_file_t * stdio_file = &file->file_union.stdio_file;

    int rc = fwrite(buf, 1, size, stdio_file->fhandle);
    if (rc < 0)
        return os_stdio_error(stdio_file->fhandle);

    return rc;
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
static int stdio_file_equal(os_file_t a, os_file_t b)
{
    stdio_file_t * stdio_file_a = &a->file_union.stdio_file;
    stdio_file_t * stdio_file_b = &b->file_union.stdio_file;

    /* TODO: Implement */

    return 0;
}


/**
 * File operations for the stdio file I/O interface.
 */
const os_file_ops_t stdio_file_ops =
{
    stdio_file_open,
    stdio_file_close,
    stdio_file_flush,
    stdio_file_seek,
    stdio_file_tell,
    stdio_file_bread,
    stdio_file_bwrite,
    stdio_file_read,
    stdio_file_write,
    stdio_file_chsize,
    stdio_file_lock,
    stdio_file_size,
    stdio_file_equal
};

#endif /* HAVE_STDIO_FILE */
