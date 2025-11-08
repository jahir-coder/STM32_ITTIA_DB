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

#include "ittia/os/os_config.h"

#include "ittia/os/os_wait_time.h"

#if !defined(HAVE_WIN32_FILE) && !defined(HAVE_POSIX_FILE) && !defined(HAVE_FILEX_FILE)

#include "ittia/os/os_file.h"
#include "ittia/os/os_dir.h"

#include "os/os_utf.h"
#include "ittia/os/os_error.h"
#include "os_utils.h"
#include "ittia/os/os_debug.h"

#define dim(x) (sizeof(x) / sizeof(x[0]))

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
        return DB_ENOTIMPL;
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
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: rename file"));
#ifdef OS_OTHER
    return DB_NOERROR;
#else
    return DB_ENOTIMPL;
#endif
}

/**
 * Remove a file from the file system.
 */
DBDLL_API int
os_file_remove(const db_fname_t * name)
{
    if (DB_SUCCESS(ramfs_file_remove(name)))
        return DB_NOERROR;
    else {
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: remove file"));
#ifdef OS_OTHER
    return DB_NOERROR;
#else
    return DB_ENOTIMPL;
#endif
    }
}

#if !defined(HAVE_UCFS_FILE)
/**
 * Determine whether a file exists.
 * @return
 *   true if file exists, false if it does not, or a negative error code.
 */
DBDLL_API int
os_file_exist(const db_fname_t * name)
{
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: remove existence check"));
#ifdef OS_OTHER
    return DB_NOERROR;
#else
    return DB_ENOTIMPL;
#endif
}
#endif

/**
 * Remove all files matching a glob-style mask.
 */
DBDLL_API int
os_file_remove_mask(const db_fname_t * mask)
{
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: remove file with mask"));
#ifdef OS_OTHER
    return DB_NOERROR;
#else
    return DB_ENOTIMPL;
#endif
}

os_dir_t
os_dir_open(const db_fname_t * mask,
            int flags)
{
    set_db_error(DB_ENOTIMPL);
    return NULL;
}

const db_fname_t *
os_dir_next(os_dir_t dir, int * type)
{
    return NULL;
}

int
os_dir_close(os_dir_t dir)
{
    return DB_NOERROR;
}

#endif

#ifdef OS_OTHER

/**
 * Get the current time.
 */
DBDLL_API void
os_day_time(os_day_time_t * time)
{
    static os_day_time_t simulated_time = 0;
    *time = simulated_time;
    ++simulated_time;
}

#endif

#if !defined(OS_POSIX) && !defined(OS_WIN32)

#include "ittia/os/os_plugin.h"

void *
os_plugin_open(const char * dl_name)
{
    return NULL;
}

int
os_plugin_close(void * dl_handle)
{
    return 0;
}

#endif
