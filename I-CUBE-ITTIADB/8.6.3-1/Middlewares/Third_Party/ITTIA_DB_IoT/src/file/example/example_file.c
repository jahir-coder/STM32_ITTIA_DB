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
 * Example file I/O interface.
 */
#include "ittia/os/os_config.h"

#ifdef HAVE_EXAMPLE_FILE

#include "ittia/os/os_error.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_debug.h"
/* Include other required system headers */

#include "ittia/os/os_file.h"
#include "os/os_file_ops.h"


/**
 * Open or create a file.
 * 
 * @param file
 *   File data structure. After opening, store a file handle or other
 *   identifier in a member of file->file_union.example_file, which is an
 *   instance of example_file_t.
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
static int example_file_open(os_file_t file, const db_fname_t * file_name, uint32_t flags)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);

    /* NOTE: In all file interface functions, call
     * set_db_error in case of an error. For example:
     *
     * if (!file_exists) {
     *     return set_db_error(DB_ENOENT);
     * }
     */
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
static int example_file_close(os_file_t file)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_bread(os_file_t file, db_off_t off, void * buf, db_ssize_t size)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_bwrite(os_file_t file, db_off_t off, const void * buf, db_ssize_t size, uint32_t wflags)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_chsize(os_file_t file, db_off_t size)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_flush(os_file_t file)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_lock(os_file_t file, db_off_t off, db_off_t size, uint32_t flags)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static db_off_t example_file_size(os_file_t file)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
}

/**
 * Position the file pointer. Used with #example_file_read and
 * #example_file_write.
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
static int example_file_seek(os_file_t file, db_off_t off, int orig)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static db_off_t example_file_tell(os_file_t file)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_read(os_file_t file, void * buf, db_ssize_t size)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_write(os_file_t file, const void * buf, db_ssize_t size)
{
    example_file_t * example_file = &file->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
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
static int example_file_equal(os_file_t a, os_file_t b)
{
    example_file_t * example_file_a = &a->file_union.example_file;
    example_file_t * example_file_b = &b->file_union.example_file;

    /* TODO: Implement */
    return set_db_error(DB_ENOTIMPL);
}


/**
 * File operations for the example file I/O interface.
 */
os_file_ops_t example_file_ops = 
{
    example_file_open,
    example_file_close,
    example_file_flush,
    example_file_seek,
    example_file_tell,
    example_file_bread,
    example_file_bwrite,
    example_file_read,
    example_file_write,
    example_file_chsize,
    example_file_lock,
    example_file_size,
    example_file_equal
};

#endif /* HAVE_EXAMPLE_FILE */
