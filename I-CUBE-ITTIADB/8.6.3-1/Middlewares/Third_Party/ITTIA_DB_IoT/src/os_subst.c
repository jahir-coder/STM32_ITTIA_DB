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

#include "ittia/os/os_thread.h"

#include "ittia/os/os_mutex.h"
#include "ittia/os/os_malloc.h"
#include "ittia/os/os_subst.h"
#include "ittia/os/std/string.h"

#include "os/os_mockup.h"

#ifndef HAVE_THREADS
typedef void os_thread_t;
#define os_thread_self() (NULL)
C_LINKAGE DBDLL_API void os_subst_clean(os_subst_t *, os_thread_t * thread, const char * name);
#endif

#define SUBST_HASH_SIZE	32
typedef struct os_subst_tVar_s
{
	struct os_subst_tVar_s * next_var;
	os_thread_t * thread;
	char * name;
	char * value;

} os_subst_tVar;

struct os_subst_s
{
#ifdef HAVE_THREADS
    os_mutex_t lock;
#endif
	os_subst_tVar * hash_tab[SUBST_HASH_SIZE];
};

os_subst_t *
os_subst_create()
{
    os_subst_t * p;

    p = (os_subst_t *)DB_MALLOC(sizeof(os_subst_t));
    if (p) {
        memset(p, 0, sizeof(os_subst_t));
#ifdef HAVE_THREADS
        if (DB_FAILED(os_mutex_init( &p->lock ))) {
            DB_FREE(p);
            return NULL;
        }
#endif
        memset( &p->hash_tab, 0, sizeof(p->hash_tab));
    }
    return p;
}

void os_subst_destroy(os_subst_t * subst)
{
    os_subst_clean( subst, NULL, NULL);
#ifdef HAVE_THREADS
    os_mutex_destroy( &subst->lock );
#endif
    DB_FREE( subst );
}


static
int
vn_equal( const char * sname, const char * pat, int pat_len)
{
    if (pat_len >= 0) {
        while(*sname && pat_len != 0) {
            if (toupper(*sname) != toupper(*pat))
                return 0;

            ++ sname;
            -- pat_len;
        }
        return pat_len == 0 && *sname == 0;
    } else {
        while (*sname) {
            if (toupper(*sname) != toupper(*pat)) {
                return 0;
            }
            ++sname;
            ++pat;
        }

        return *pat == 0;
    }
}

static int
get_index(const char * pat, int pat_len)
{
	uint32_t index = 0;
	
    if (pat_len >= 0) {
        while(pat_len > 0) {
		    index = (index << 6) + index + toupper(*pat);
            -- pat_len;
	    }
    } else {
        while(*pat) {
            index = (index << 6) + index + toupper(*pat);
            ++pat;
        }
    }
	return index % SUBST_HASH_SIZE;
}

void
os_subst_clean(os_subst_t * subst, os_thread_t * thread, const char * name)
{
    os_subst_tVar * var;
    os_subst_tVar * prev;
    os_subst_tVar * next;
    int j;

#ifdef HAVE_THREADS
    if (DB_FAILED( os_mutex_lock( &subst->lock ) ))
      return;
#endif
    for (j = 0; j < SUBST_HASH_SIZE; ++j) {
      var = subst->hash_tab[j];
		
      prev = NULL;
      while(var != NULL) {
	next = var->next_var;
			
	if (thread == NULL || var->thread == thread) {
	  if (name == NULL || vn_equal(var->name, name, -1)) {
	    if (prev)
	      prev->next_var = next;
	    else
	      subst->hash_tab[j] = next;
						
	    DB_FREE( var->name );
	    DB_FREE( var->value );
	    var = prev;
	  }
	}

	prev = var;
	var = next;
      }
    }

#ifdef HAVE_THREADS
    os_mutex_unlock( &subst->lock );
#endif
}

static int
os_subst_set(os_subst_t    * subst,
             os_thread_t * thread,
             const char  * name,
             const char  * value)
{
	int index = get_index(name, -1);
	os_subst_tVar * var;
    os_subst_tVar * prev = NULL;
    os_subst_tVar * newvar = NULL;
    int rc;

#ifdef HAVE_THREADS
    THROW_ERROR( os_mutex_lock( &subst->lock ) );
#endif
    for (var = subst->hash_tab[ index ]; var != NULL; var = var->next_var) {
        if (vn_equal(var->name, name, -1) && var->thread == thread) {

            if (value == NULL) {
                if (prev)
                    prev->next_var = var->next_var;
                else
                    subst->hash_tab[ index ] = var->next_var;

                DB_FREE( var->name );
                DB_FREE( var->value );
                DB_FREE( var );
                goto done;
            } else {
                char * n = DB_MALLOC( strlen( value ) + 1 );
                if (n == NULL)
                    goto error;

                strcpy( n, value );
                DB_FREE( var->value );
                var->value = n;
            }
            goto done;
        }
        prev = var;
    }

    if (value == NULL)
        goto done;

    /* not found, add a new one */
    newvar = DB_MALLOC( sizeof(*var) );
    if (newvar == NULL)
        goto error;

    if ((newvar->name = DB_MALLOC( strlen(name) + 1 )) == NULL)
        goto error;

    if ((newvar->value = DB_MALLOC( strlen(value) + 1 )) == NULL)
        goto error;

    strcpy( newvar->name, name);
    strcpy( newvar->value, value );
    newvar->thread = thread;
    
    newvar->next_var = subst->hash_tab[ index ];
    subst->hash_tab[ index ] = newvar;

done:
#ifdef HAVE_THREADS
    os_mutex_unlock( &subst->lock );
#endif
    return DB_NOERROR;

error:
    rc = get_db_error();
#ifdef HAVE_THREADS
    os_mutex_unlock( &subst->lock );
#endif

    if (newvar) {
        if (newvar->name)
            DB_FREE( newvar->name );
        if (newvar->value)
            DB_FREE( newvar );
        DB_FREE( newvar);
    }

    return rc;
}

int
os_subst_thread_set(os_subst_t    * subst,
                    const char  * name,
                    const char  * value)
{

#ifdef HAVE_THREADS
    os_thread_t * self  = os_thread_self();

    if (self == NULL)
        return get_db_error();
#else
    os_thread_t * self = NULL;
#endif

    return os_subst_set( subst, self, name, value );
}

int
os_subst_process_set(os_subst_t    * subst,
                     const char  * name,
                     const char  * value)
{
    return os_subst_set( subst, NULL, name, value );
}

const char *
os_subst_get(os_subst_t * subst, const char * name, int len)
{
	int index = get_index(name, len);
	os_subst_tVar * var;
#ifdef HAVE_THREADS
    os_subst_tVar * gvar = NULL;
    os_thread_t * thread = os_thread_self();

    if (thread == NULL)
        return NULL;
#endif

    for (var = subst->hash_tab[ index ]; var != NULL; var = var->next_var) {
        if (vn_equal(var->name, name, len)) {
#ifdef HAVE_THREADS
            if (var->thread == thread)
                return var->value;

            if (var->thread == NULL)
                gvar = var;
#else
            return var->value;
#endif
        }

    }
	
#ifdef HAVE_THREADS
    if (gvar != NULL)
        return gvar->value;
#endif

    return NULL;
}

#define NUL '\0'
#define LBR '{'
#define RBR '}'
#define COLON ':'

#define is_word_begin(c) (isalpha((unsigned char)c) || c == '_')
#define is_word_next(c)  (isalnum((unsigned char)c) || c == '_')

int
os_subst( os_subst_t * subst,
	  const char * format_begin,
	  int len,
	  char * dest_buf,
	  size_t size)
{
    const char * format_cur;
    const char * format_end;
    const char * begin;
    const char * end;
    const char * s;
    const char * x;
    char * dest = dest_buf;
    size_t n;

    if (len < 0)
        len = strlen(format_begin);

    format_end = format_begin + len;
    format_cur = format_begin;

    while(format_cur < format_end) {
        if (*format_cur == '\\' && format_cur + 1 < format_end) {
            if (size > 1) {
                *dest = *format_cur;
                ++dest;
                size--;
            }
        } else if (format_cur + 3 <= format_end
            && format_cur[0] == '$'
            && format_cur[1] == LBR
            && is_word_begin(format_cur[2]))
        {
            const char * colon = NULL;
            /* conditional substitution */
            n = 0;
            begin = format_cur + 2;
            for( end = begin; is_word_next(*end); end++)
                ;
            
            s = end;
            
            for( ; end != format_end && *end != RBR; end++) {
                if (*end == ':' && colon == NULL)
                    colon = end;
                else if (*end == '\\')
                    ++ end;
            }
            
            if (*s == COLON) {
                /* special substitution */
                int opt = s[1];

                x = os_subst_get(subst, begin, s - begin);

                ++ s;
                if (opt == '-' || opt == '+') {
                    ++s;
                } else
                    opt = '-';

                switch (opt) {
                default:
                    /* fail throught */

                case '-':
                    /* Use Default Values. If parameter is unset or null,
                     * the expansion of word will be substituted; otherwise,
                     * the value of parameter will be substituted.
                     */
                    if (x == NULL || *x == NUL) {
                        /* subst word expansion */
                        n = os_subst( subst, s, end - s, dest, size);
                    } else {
                        /* subst param value */
                        n = strlen(x);
                        if (n > size - 1)
                            n = size - 1;
                        strncpy(dest, x, n);
                    }
                    break;
                    
                case '+':
                    /* Use Alternative Value. If parameter is unset or null,
                     * null will be substituted; otherwise, the expansion of
                     * word will be substituted.
                     */
                    
                    if (x == NULL || *x == 0) {
                        /* param is unset, subst null */
                    } else {
                        /* subst word expansion */
                        n = os_subst(subst, s, end - s, dest, size);
                    }
                    break;
                }
            } else if (*s == '?' && colon) {
                /* alternate substitution */
                x = os_subst_get(subst, begin, s - begin);

                ++ s;

                if (x) {
                    n = os_subst( subst, s, colon - s, dest, size);
                } else {
                    n = os_subst( subst, colon + 1, end - colon - 1, dest, size);
                }

            } else {
                /* regular substitution */
                x = os_subst_get(subst, begin, end - begin);
                if (x) {
                    n = strlen(x);
                    if (n > size - 1)
                        n = size - 1;
                    strncpy(dest, x, n);
                }
            }

            if (*end == RBR)
                end++;

            format_cur  = end;
            dest += n;
            size -= n;

        } else if (format_cur + 2 <= format_end
            && format_cur[0] == '$'
            && is_word_begin(format_cur[1]))
        {
            /* bare word */
            begin = format_cur + 1;
            for( end = begin; is_word_next(*end); end++)
                ;
            x = os_subst_get(subst, begin, end - begin);
            if (x) {
                n = strlen(x);
                if (n > size - 1)
                    n = size - 1;
                strncpy(dest, x, n);

                dest += n;
                size -= n;
            }

            format_cur = end;

        } else if (format_cur + 2 <= format_end
            && format_cur[0] == '$'
            && format_cur[1] == '$')
        {
            /* dollar sign */
            if (size > 1) {
                *dest = '$';
                ++ dest;
                -- size;
            }

            format_cur += 2;

        } else {
            if (size > 1) {
                *dest = *format_cur;
                ++dest;
                size -= 1;
            }
            format_cur += 1;
        }
    }

    if (size > 0)
        *dest = 0;

    return dest - dest_buf;
}
