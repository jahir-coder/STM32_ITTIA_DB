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

/** @todo configure assumes that _GNU_SOURCE is defined when running its tests.
 * System headers provide extra functionality when _GNU_SOURCE is defined,
 * such as lseek64. We need a more eligant way to handle this. */
#define _GNU_SOURCE

#include "ittia/os/os_config.h"

#ifdef HAVE_RAMFS_FILE

#include "os/os_lib.h"
#include "ittia/os/os_error.h"
#include "ittia/os/os_debug.h"

#include "ittia/os/os_file.h"
#include "ittia/os/os_malloc.h"
#include "ittia/os/os_mutex.h"
#include "os/os_file_ops.h"
#include "os/os_utf.h"
#include "ittia/os/std/malloc.h"

#include "os/os_mockup.h"
#include "os_utils.h"

#define dim(x) (sizeof(x) / sizeof(x[0]))

#define RAMFS_PATH_MAX 1024 /*OS_MAX_PATH*/
typedef struct ramfs_file_data_t
{
    db_fname_t file_name[ RAMFS_PATH_MAX ];
    void *      file_data;
    db_size_t   file_size;
    db_size_t   mem_size;
    long        refcount;
    int         remove;

    struct ramfs_file_data_t * next;
} ramfs_file_data_t;

static ramfs_file_data_t * files = NULL;
#ifdef HAVE_THREADS
static os_mutex_t ramfs_lock;
#define RAMFS_LOCK_INIT()   os_mutex_init(&ramfs_lock)
#define RAMFS_LOCK_DONE()   os_mutex_destroy(&ramfs_lock)
#define RAMFS_LOCK()        os_mutex_lock(&ramfs_lock)
#define RAMFS_UNLOCK()      os_mutex_unlock(&ramfs_lock)
#else
#define RAMFS_LOCK_INIT()   (DB_NOERROR)
#define RAMFS_LOCK_DONE()   (DB_NOERROR)
#define RAMFS_LOCK()        (DB_NOERROR)
#define RAMFS_UNLOCK()      (DB_NOERROR)
#endif

#ifndef DB_RAMFS_FILE_DIRECT_MALLOC
#   define RAMFS_MALLOC     DB_MALLOC
#   define RAMFS_REALLOC    DB_REALLOC
#   define RAMFS_FREE       DB_FREE
#else
#   define RAMFS_MALLOC     malloc
#   define RAMFS_REALLOC    realloc
#   define RAMFS_FREE       free
#endif

db_size_t os_get_ramfs_mem_size(void)
{
    ramfs_file_data_t* current = files;
    db_size_t total = 0;

    while (current != NULL) {
	total += current->mem_size;
	current = current->next;
    }

    return total;
}

/* public initialization members */
#ifdef HAVE_THREADS
int os_ramfs_init(void)
{
    return RAMFS_LOCK_INIT();
}

int os_ramfs_done(void)
{
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    while (files != NULL) {
        ramfs_file_data_t * next = files->next;
        DB_ASSERT(files->refcount == 0);
        RAMFS_FREE(files->file_data);
        RAMFS_FREE(files);
        files = next;
    }
    files = NULL;
    (void)RAMFS_UNLOCK();

    RAMFS_LOCK_DONE();
    return DB_NOERROR;
}
#endif /* HAVE_THREADS */

static int
reserve(ramfs_file_data_t * p, db_size_t new_size)
{
#ifndef DB_COMPACT
#define RAM_ALIGN (256*1024)
#else
#define RAM_ALIGN (32*1024)
#endif
    if (new_size > p->mem_size) {
        void * data;
        db_size_t req_size = (new_size + RAM_ALIGN - 1) / RAM_ALIGN * RAM_ALIGN;
        
        data = RAMFS_REALLOC(p->file_data, req_size);

        if (data == NULL) {
            if (get_db_error() == DB_ENOMEM)
                set_db_error(DB_EIO);

            return get_db_error();
        }
    
        p->file_data = data;
        p->mem_size  = req_size;
        return 1;
    }
    return 0;
}

static int
write_file(ramfs_file_data_t * p,
           db_off_t off,
           const void * buf,
           db_size_t size)
{
    /* extend file if necessary and write */
    db_size_t new_size = (db_size_t)(off + size);

    DB_THROW_ERROR( reserve(p, new_size) );

    if (new_size > p->file_size) {
        /* extend file */
        /* ... check if we need to fill the gap, and fill it */
        if (off > p->file_size)
            memset((uint8_t*)p->file_data + p->file_size, 0, (db_size_t)(off - p->file_size));
        /* ... update size */
        p->file_size = new_size;
    }

    memcpy((uint8_t*)p->file_data + off, buf, size);
	return DB_NOERROR;

}

static int
ramfs_file_open(os_file_t file,
                const db_fname_t * file_name,
                uint32_t flags )
{
    int rc;
#ifndef DB_EXCLUDE_UNICODE
    char uname[ RAMFS_PATH_MAX ];
#endif
    ramfs_file_data_t * p;

	DB_REQUIRE( file != NULL && file_name != NULL, set_db_error(DB_EINVAL) );

#ifndef DB_EXCLUDE_UNICODE
    /* normalize name */
    if (flags & OS_FILE_UTF8_NAME) {
        rc = db_utf2mbs(uname, (int)dim(uname), (const utfchar_t*) file_name, strlen(file_name));
        if (DB_FAILED(rc)) {
            DB_ASSERT(rc == get_db_error());
            return rc;
        }
        file_name = uname;
    }
#endif

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    /* look through the list of opened files */
    for(p = files; p != NULL; p = p->next) {
        if (strcmp(p->file_name, file_name) == 0)
            break;
    }

    /* check the flags */
    if (flags & OS_FILE_CREATE) {

        if ((flags & OS_FILE_NEW) && p != NULL) {
            (void)RAMFS_UNLOCK();
            return set_db_error(DB_EEXIST); /* already exists */
        }

        if (p != NULL) { /* exists, success */
        } else { /* not exists, create new */
            /* create new */
            p = (ramfs_file_data_t *) RAMFS_MALLOC(sizeof(ramfs_file_data_t));
            if (p == NULL) {
                (void)RAMFS_UNLOCK();
                return get_db_error();
            }
            
            p->file_data = NULL;
            strncpy(p->file_name, file_name, RAMFS_PATH_MAX);
            p->file_name[RAMFS_PATH_MAX - 1] = '\0';
            p->file_size = 0;
            p->mem_size  = 0;
            p->refcount = 0;
            p->remove = 0;
            p->next = files;
            files = p;
        }
    } else {
        /* open existing */
        if (p == NULL) {
            /* no file */
            (void)RAMFS_UNLOCK();
            return set_db_error(DB_ENOENT);
        }
    }

    if (flags & OS_FILE_TRUNCATE)
        p->file_size = 0;

    p->refcount++;
    file->file_union.ramfs_file.file = p;
    file->file_union.ramfs_file.pos = 0;

    (void)RAMFS_UNLOCK();

    return DB_NOERROR;
}

static
void
unlink_file(ramfs_file_data_t * file)
{
    if (file->remove
        || (file->refcount == 0 && file->file_size == 0))
    {
        
        ramfs_file_data_t * p = files;
        ramfs_file_data_t * prev = NULL;
        
        while(p != NULL) {
            if (file == p) {
                
                if (prev == NULL)
                    files = p->next;
                else
                    prev->next = p->next;
                
                RAMFS_FREE(file->file_data);
                RAMFS_FREE(file);
                break;
            }
            
            prev = p;
            p = p->next;
        }
    }
}

static int
ramfs_file_close(os_file_t file)
{
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    file->file_union.ramfs_file.file->refcount--;

    unlink_file( file->file_union.ramfs_file.file );

    (void)RAMFS_UNLOCK();
    return DB_NOERROR;
}

static int
ramfs_file_bread(os_file_t file,
                 db_off_t off,
                 void * buf,
                 db_ssize_t size)
{
    /* */
    ramfs_file_data_t * p;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;
    p = file->file_union.ramfs_file.file;
    if (off >= p->file_size) {
        rc = DB_EEXTEND;
        goto done;
    }

    if (off + size > p->file_size) {
        rc = DB_EIO;
        goto done;
    }

    /* success */
    memcpy(buf, (const uint8_t*)p->file_data + off, size);
    rc = DB_NOERROR;

done:
    (void)RAMFS_UNLOCK();
    if (rc != DB_NOERROR)
        set_db_error(rc);
    return rc;
}

static int
ramfs_file_bwrite(os_file_t file,
                  db_off_t off,
                  const void * buf,
                  db_ssize_t size,
                  uint32_t wflags)
{
    /* extend file and write */
    int rc;

    DB_UNUSED(wflags);

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;
    rc = write_file(file->file_union.ramfs_file.file, off, buf, size);
    (void)RAMFS_UNLOCK();

    return rc;
}

static int
ramfs_file_chsize(os_file_t file,
                  db_off_t size)
{
    ramfs_file_data_t * p;
    int rc;

    if ((db_size_t)size != (db_off_t)size)
        return set_db_error(DB_ERANGE);

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    p = file->file_union.ramfs_file.file;

    if (DB_FAILED( rc = reserve(p, (db_size_t)size) )) {
        (void)RAMFS_UNLOCK();
        return rc;
    }

    if (size > p->file_size)
        memset((uint8_t*)p->file_data + p->file_size, 0, (db_size_t)size - p->file_size);

    p->file_size = (db_size_t)size;
    (void)RAMFS_UNLOCK();

    return DB_NOERROR;
}

static int
ramfs_file_flush(os_file_t file)
{
    DB_UNUSED(file);
	return DB_NOERROR;
}

static int
ramfs_file_lock(os_file_t file,
                db_off_t off,
                db_off_t size,
                uint32_t mode)
{
    DB_UNUSED(file);
    DB_UNUSED(off);
    DB_UNUSED(size);
    DB_UNUSED(mode);
    return DB_NOERROR;
}

static db_off_t
ramfs_file_size(os_file_t file)
{
    ramfs_file_data_t * p;
    db_off_t file_size;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK())) {
        set_db_error(rc);
        return -1;
    }
    p = file->file_union.ramfs_file.file;
    file_size = p->file_size;
    (void)RAMFS_UNLOCK();
    return file_size;
}

static int
ramfs_file_seek(os_file_t file,
                db_off_t off,
                int orig)
{
    ramfs_file_t * p;
    int rc;
    
    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;
    rc = DB_NOERROR;
    p = &file->file_union.ramfs_file;

    switch(orig) {
    case OS_SEEK_SET: p->pos = (db_size_t)off; break;
    case OS_SEEK_CUR: p->pos = (db_size_t)((db_ssize_t)p->pos+off); break;
    case OS_SEEK_END: p->pos = p->file->file_size - orig; break;
    default: set_db_error(rc = DB_EINVAL); break;
    }
    (void)RAMFS_UNLOCK();

    return rc;
}

static db_off_t
ramfs_file_tell(os_file_t file)
{
    ramfs_file_t * p;
    db_off_t pos;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK())) {
        set_db_error(rc);
        return -1;
    }
    p = &file->file_union.ramfs_file;
    pos = p->pos;
    (void)RAMFS_UNLOCK();

    return pos;
}

static int
ramfs_file_read(os_file_t file,
                void * buf,
                db_ssize_t size)
{
    ramfs_file_t * p;
    db_size_t begin;
    db_size_t end;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    p = &file->file_union.ramfs_file;
    begin = p->pos;
    end = begin + size;

    if (begin >= p->file->file_size) {
        (void)RAMFS_UNLOCK();
        return 0;
    }

    if (end > (db_size_t)p->file->file_size) {
        end = p->file->file_size;
        size = (db_ssize_t)(end - begin);
    }
    
    memcpy(buf, (const uint8_t*)p->file->file_data + begin, size);
    p->pos = end;
    (void)RAMFS_UNLOCK();
    return size;
}

static int
ramfs_file_write(os_file_t file,
                 const void * buf,
                 db_ssize_t size)
{
    ramfs_file_t * p;
    ramfs_file_data_t * f;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;
    p = &file->file_union.ramfs_file;
    f = p->file;

    if (DB_FAILED( rc = write_file(f, p->pos, buf, size) )) {
        (void)RAMFS_UNLOCK();
        return rc;
    }

    p->pos += size;
    (void)RAMFS_UNLOCK();

    return size;
}

static int ramfs_file_equal(os_file_t a, os_file_t b)
{
    ramfs_file_data_t * pa;
    ramfs_file_data_t * pb;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    pa = a->file_union.ramfs_file.file;
    pb = b->file_union.ramfs_file.file;
    (void)RAMFS_UNLOCK();

    return pa == pb;
}

int
ramfs_file_remove(const db_fname_t * file_name)
{
    ramfs_file_data_t * p = files;
    int rc;

    if (DB_FAILED(rc = RAMFS_LOCK()))
        return rc;

    while(p != NULL) {
        if (strcmp(p->file_name, file_name) == 0) {
            if (p->refcount > 0) {
                (void)RAMFS_UNLOCK();
                return DB_EACCESS;
            }
            p->remove = 1;
            unlink_file( p );
            (void)RAMFS_UNLOCK();
            return DB_NOERROR;
        }

        p = p->next;
    }

    (void)RAMFS_UNLOCK();
    return DB_ENOENT;
}

os_file_ops_t ramfs_file_ops = 
{
	ramfs_file_open,
	ramfs_file_close,
	ramfs_file_flush,
	ramfs_file_seek,
	ramfs_file_tell,
	ramfs_file_bread,
	ramfs_file_bwrite,
	ramfs_file_read,
	ramfs_file_write,
	ramfs_file_chsize,
	ramfs_file_lock,
	ramfs_file_size,
	ramfs_file_equal
};

#endif /* HAVE_RAMFS_FILE */
