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
/*  http://www.ittia.com                                                  */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

/**
 * @file fatfs_file.c
 *
 * FatFS file I/O interface wrapper for ITTIA DB.
 *
 * Depends on: http://elm-chan.org/fsw/ff/00index_e.html
 */
#include "ittia/os/os_config.h"

#ifdef HAVE_FATFS_FILE

#include "ittia/os/os_error.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_debug.h"

#include "ittia/os/os_file.h"
#include "os/os_file_ops.h"


static int os_fatfs_error(FRESULT result)
{
    int error;
    switch (result) {
    case FR_OK: { return DB_NOERROR; }
    case FR_NO_FILE:
    case FR_NO_PATH:
    case FR_INVALID_DRIVE: { error = DB_ENOENT; break; }
    case FR_INVALID_NAME: { error = DB_EINVAL; break; }
    case FR_DENIED:
    case FR_WRITE_PROTECTED: { error = DB_EACCESS; break; }
    case FR_EXIST: { error = DB_EEXIST; break; }
    case FR_TIMEOUT:
    case FR_LOCKED: { error = DB_ELOCKED; break; }
    case FR_NOT_ENOUGH_CORE:
    case FR_TOO_MANY_OPEN_FILES: { error = DB_ENOMEM; break; }
    case FR_DISK_ERR:
    case FR_INT_ERR:
    case FR_NOT_READY:
    case FR_INVALID_OBJECT:
    case FR_NOT_ENABLED:
    case FR_NO_FILESYSTEM:
    case FR_MKFS_ABORTED:
    case FR_INVALID_PARAMETER:
    default: { error = DB_EOSERROR; break; }
    }
    return set_db_error(error);
}

/**
 * Open or create a file.
 *
 * @param file
 *   File data structure. After opening, store a file handle or other
 *   identifier in a member of file->file_union.fatfs_file, which is an
 *   instance of fatfs_file_t.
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
static int fatfs_file_open(os_file_t file, const db_fname_t * file_name, uint32_t flags)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;
#ifdef HAVE_THREADS
    int rc;
#endif
    FRESULT result;
    BYTE mode;

    /* TODO: handle FF_LFN_UNICODE and OS_FILE_UTF8_NAME */

    if ((flags & (OS_FILE_CREATE | OS_FILE_NEW)) == (OS_FILE_CREATE | OS_FILE_NEW)) {
        /* Only create a new file */
        mode = FA_CREATE_NEW;
    }
    else if ((flags & OS_FILE_TRUNCATE) != 0) {
        /* Overwrite file if necessary */
        mode = FA_CREATE_ALWAYS;
    }
    else if ((flags & OS_FILE_CREATE) != 0) {
        /* Create file only if necessary */
        mode = FA_OPEN_ALWAYS;
    }
    else {
        /* File must already exist */
        mode = FA_OPEN_EXISTING;
    }

    if ((flags & OS_FILE_READ) != 0) { mode |= FA_READ; }
    if ((flags & OS_FILE_WRITE) != 0) { mode |= FA_WRITE; }

    result = f_open(&fatfs_file->fhandle, file_name, mode);

    if (result != FR_OK) {
        return os_fatfs_error(result);
    }

#ifdef HAVE_THREADS
    if ((rc = os_mutex_init(&fatfs_file->cs)) < 0) {
        (void)f_close(&fatfs_file->fhandle);
        return rc;
    }
#endif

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
static int fatfs_file_close(os_file_t file)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

#ifdef HAVE_THREADS
    (void)os_mutex_destroy(&fatfs_file->cs);
#endif

    return os_fatfs_error( f_close(&fatfs_file->fhandle) );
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
static int fatfs_file_bread(os_file_t file, db_off_t off, void * buf, db_ssize_t size)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    int rc;
    FRESULT result;
    UINT br;

#ifdef HAVE_THREADS
    /** begin critical section */

    if ((rc = os_mutex_lock(&fatfs_file->cs)) < 0)
        return rc;
#endif

    if (off > f_size(&fatfs_file->fhandle)) {
        /* Do not move beyond the end of the file when reading */
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return set_db_error(DB_EEXTEND);
    }

    result = f_lseek(&fatfs_file->fhandle, off);
    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return rc;
    }

    result = f_read(&fatfs_file->fhandle, buf, size, &br);
    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif

        return rc;
    }

#ifdef HAVE_THREADS
    /** end critical section */
    if ((rc = os_mutex_unlock(&fatfs_file->cs)) < 0)
        return rc;
#endif

    if (br == 0) {
        return set_db_error(DB_EEXTEND);
    }

    if (br != size) {
        return set_db_error(DB_EIO);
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
static int fatfs_file_bwrite(os_file_t file, db_off_t off, const void * buf, db_ssize_t size, uint32_t wflags)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    int rc;
    FRESULT result;
    UINT bw;

#ifdef HAVE_THREADS
    /** begin critical section */

    if ((rc = os_mutex_lock(&fatfs_file->cs)) < 0)
        return rc;
#endif

    /* f_lseek will grow the file to the requested offset if necessary */
    result = f_lseek(&fatfs_file->fhandle, off);
    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return rc;
    }

    if (off != f_tell(&fatfs_file->fhandle)) {
        /* Disk is full */
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return set_db_error(DB_EEXTEND);
    }

    result = f_write(&fatfs_file->fhandle, buf, size, &bw);

    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif

        return rc;
    }

#ifdef HAVE_THREADS
    /** end critical section */
    if ((rc = os_mutex_unlock(&fatfs_file->cs)) < 0)
        return rc;
#endif

    if (bw != size) {
        return set_db_error(DB_EIO);
    }

    if (wflags == OS_WRITE_DIRECT) {
        return os_fatfs_error(f_sync(&fatfs_file->fhandle));
    }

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
static int fatfs_file_chsize(os_file_t file, db_off_t size)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    int rc;
    FRESULT result;

#ifdef HAVE_THREADS
    /** begin critical section */

    if ((rc = os_mutex_lock(&fatfs_file->cs)) < 0)
        return rc;
#endif

    /* f_lseek will grow the file to the requested offset if necessary */
    result = f_lseek(&fatfs_file->fhandle, size);
    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return rc;
    }

    if (size != f_tell(&fatfs_file->fhandle)) {
        /* Disk is full */
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif
        return set_db_error(DB_EEXTEND);
    }

    /* f_truncate will shrink the file if necessary */
    result = f_truncate(&fatfs_file->fhandle);

    if (result != FR_OK) {
        rc = os_fatfs_error(result);
#ifdef HAVE_THREADS
        os_mutex_unlock(&fatfs_file->cs);
#endif

        return rc;
    }

#ifdef HAVE_THREADS
    /** end critical section */
    if ((rc = os_mutex_unlock(&fatfs_file->cs)) < 0)
        return rc;
#endif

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
static int fatfs_file_flush(os_file_t file)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    return os_fatfs_error(f_sync(&fatfs_file->fhandle));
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
static int fatfs_file_lock(os_file_t file, db_off_t off, db_off_t size, uint32_t flags)
{
    /* File locking is not supported by FatFS. */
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
static db_off_t fatfs_file_size(os_file_t file)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    return f_size(&fatfs_file->fhandle);
}

/**
 * Position the file pointer. Used with #fatfs_file_read and
 * #fatfs_file_write.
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
static int fatfs_file_seek(os_file_t file, db_off_t off, int orig)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    if (orig != OS_SEEK_SET) {
        return DB_ENOTIMPL;
    }

    return os_fatfs_error( f_lseek(&fatfs_file->fhandle, off) );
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
static db_off_t fatfs_file_tell(os_file_t file)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    return f_tell(&fatfs_file->fhandle);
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
static int fatfs_file_read(os_file_t file, void * buf, db_ssize_t size)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    FRESULT result;
    UINT br;

    result = f_read(&fatfs_file->fhandle, buf, size, &br);
    if (result != FR_OK) {
        return os_fatfs_error(result);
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
static int fatfs_file_write(os_file_t file, const void * buf, db_ssize_t size)
{
    fatfs_file_t * fatfs_file = &file->file_union.fatfs_file;

    FRESULT result;
    UINT bw;

    result = f_write(&fatfs_file->fhandle, buf, size, &bw);
    if (result != FR_OK) {
        return os_fatfs_error(result);
    }

    return bw;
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
static int fatfs_file_equal(os_file_t a, os_file_t b)
{
    fatfs_file_t * fatfs_file_a = &a->file_union.fatfs_file;
    fatfs_file_t * fatfs_file_b = &b->file_union.fatfs_file;

    /* Files are identical if they have the same start cluster */
    /* TODO: it may not be safe to open the same file more than once with FatFS. */
    return fatfs_file_a->fhandle.obj.sclust == fatfs_file_b->fhandle.obj.sclust;
}


/**
 * File operations for the fatfs file I/O interface.
 */
os_file_ops_t fatfs_file_ops =
{
    fatfs_file_open,
    fatfs_file_close,
    fatfs_file_flush,
    fatfs_file_seek,
    fatfs_file_tell,
    fatfs_file_bread,
    fatfs_file_bwrite,
    fatfs_file_read,
    fatfs_file_write,
    fatfs_file_chsize,
    fatfs_file_lock,
    fatfs_file_size,
    fatfs_file_equal
};

#endif /* HAVE_FATFS_FILE */
