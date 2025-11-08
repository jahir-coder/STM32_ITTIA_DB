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

#include "ittia/os/os_dir.h"

#ifdef HAVE_FILEX_FILE

#include "ittia/os/os_malloc.h"
#include "ittia/os/os_file.h"
#include "ittia/os/std/dirent.h"
#include "ittia/os/std/io.h"
#include "ittia/os/std/string.h"
#include "os/threadx/threadx.h"

#include "fx_api.h"

#include "os/os_mockup.h"

/* Warning: os_dir_open sets the default directory. The default directory must
 * not change again until after os_dir_close. */


struct os_dir_s
{
    FX_MEDIA *   media;
    CHAR         current_name[FX_MAX_LONG_NAME_LEN];
    db_fname_t * mask;
    void *       buffer;
};

/* db_get_filex_media is defined in filex_file.c */
void * db_get_filex_media(void);

os_dir_t
os_dir_open(const db_fname_t * mask,
            int flags)
{
    FX_MEDIA* media = (FX_MEDIA*) db_get_filex_media();
    UINT filex_result;
    db_fname_t * path = NULL;
    db_fname_t * file_mask = NULL;
    os_dir_t dir;

    if (flags != (OS_DIR_MASK_PATH | OS_DIR_ENUM_FILES)) {
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: general dir open"));
        DB_ASSERT(0);
        set_db_error(DB_ENOTIMPL);
        return NULL;
    }

    /* convert path */
    {
        const db_fname_t * fn;
        db_fname_t * p;
        db_fname_t * last_directory_separator = NULL;
        size_t l = strlen( mask );

        path = DB_MALLOC( (l + 1 + 2) * sizeof(db_fname_t) );
        if (path == NULL) {
            return NULL;
        }

        p = path;
        fn = mask;

        while (1) {
            *p = *fn;
            if (*p == '/') {
                last_directory_separator = p;
            }
            if (*p == '\0') {
                break;
            }

            p++;
            fn++;
        }

        if (last_directory_separator != NULL) {
            *last_directory_separator = '\0';
            file_mask = last_directory_separator + 1;

            // Switch to the path specified in the mask
            // TODO: changing directories makes this function not thread safe.
            // TODO: copy path to media->current_name as prefix? Otherwise, extract_jnum will not match the file name
            filex_result = fx_directory_default_set( media, (CHAR *)path );
        }
        else {
            file_mask = path;

            // Assume the pattern is a full path.
            // TODO: test database files in subfolders accessed with relative paths
            filex_result = fx_directory_default_set( media, FX_NULL );
        }
    }

    // Check result of setting the current directory
    if ( filex_result != FX_SUCCESS )
    {
        set_db_error(DB_EOSERROR);
        return NULL;
    }

    dir = (struct os_dir_s *)DB_MALLOC(sizeof(struct os_dir_s));
    if (dir == NULL) {
        fx_directory_default_set( media, NULL );
        DB_FREE( path );
        return NULL;
    }

    media->fx_media_default_path.fx_path_current_entry = 0;

    dir->media = media;
    dir->mask = file_mask;
    dir->buffer = path;

    return dir;
}

const db_fname_t *
os_dir_next(os_dir_t dir, int * type)
{
    UINT      filex_result;
    UINT      attributes;
    UINT      year;
    UINT      month;
    UINT      day;
    UINT      hour;
    UINT      minute;
    UINT      second;
    ULONG     size;
    int8_t    skip_file = 1;

    if (type != NULL) {
        DB_ASSERT(0);
        DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: dir next type"));
        return NULL;
    }

    do {
        if ( dir->media->fx_media_default_path.fx_path_current_entry == 0 )
        {
            filex_result = fx_directory_first_full_entry_find( dir->media, dir->current_name, &attributes, &size, &year, &month, &day, &hour, &minute, &second );
        }
        else
        {
            filex_result = fx_directory_next_full_entry_find( dir->media, dir->current_name, &attributes, &size, &year, &month, &day, &hour, &minute, &second );
        }

        if ( filex_result == FX_NO_MORE_ENTRIES )
        {
            set_db_error(DB_NOERROR);
            return NULL;
        }

        if ( filex_result != FX_SUCCESS )
        {
            set_db_error(DB_EOSERROR);
            return NULL;
        }

        skip_file = 1;
        for (size_t i = 0; dir->mask[i] != '\0'; ++i) {
            if (dir->mask[i] == '*' && dir->mask[i + 1] == '\0') {
                // Assume the mask always ends with '*'
                skip_file = 0;
                break;
            }
            if (dir->mask[i] != '*' && dir->current_name[i] != dir->mask[i])
            {
                break;
            }
        }
    }
    while (skip_file == 1);

    set_db_error(DB_NOERROR);
    return dir->current_name;
}

int
os_dir_close(os_dir_t dir)
{
    UINT filex_result;

    filex_result = fx_directory_default_set( dir->media, FX_NULL );

    DB_FREE( dir->buffer );
    DB_FREE( dir );

    if ( filex_result != FX_SUCCESS )
    {
        return DB_EOSERROR;
    }

    return DB_NOERROR;
}


#endif /* HAVE_FILEX_FILE */
