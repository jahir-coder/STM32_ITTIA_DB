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

#include "ittia/os/os_fail.h"

#ifdef DB_ENABLE_FAILURE

#include "ittia/os/os_file_snapshot.h"
#include "ittia/os/os_debug.h"
#include "ittia/os/os_atomic.h"
#include "ittia/os/os_tls.h"
#include "ittia/os/os_rand.h"
#include "ittia/os/os_wait_time.h"
#include "ittia/os/os_subst.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/os_subst.h"
#include "ittia/os/std/memory.h"
#include "ittia/os/std/char.h"
#include "ittia/os/std/unix.h"

/* FS state */

#define FS_ENABLED(action)  ((action) != FS_ACTION_NONE)

static void fs_reset(void);
static void fs_set(int service, int skip_count, int fail_probability, int snapshot, int action);
static void fs_reschedule(int service, int init);

typedef struct fs_State
{
    /* setup */
    os_atomic_t enabled;
    os_atomic_t skip_count;
    os_atomic_t fail_probability;
    int         action;
    int         snapshot;

    /* counters */
    os_atomic_t cur_count;
    os_atomic_t break_count;
    os_atomic_t fail_count;     /* scheduled failure */
} fs_State;

static fs_State fs_state[FS_MAX] = { { 0 } };

#define GUARD_FRAME_SIZE 64
static struct
{
    os_atomic_t owner;

    void * data[GUARD_FRAME_SIZE];
    int size;

} guard_frame = {0};

#ifdef HAVE_THREADS
static os_tls_key_t fs_lock_key = 0;
#endif

static os_atomic_t  fs_lock_count = 0;
static char fs_exec[1024] = "";
static os_subst_t * fs_subst = NULL;

/* assume to be safe in assignment */
#ifdef HAVE_FORK
static int fs_safe_operations = 1;
static int fs_child = 0;
#endif

#ifdef HAVE_THREADS
static os_thread_finalizer_t fs_thread_finalizer = {0};

static void
fs_thread_finalizer_proc(void * arg)
{
    os_thread_t * self = os_thread_self();

    (void)arg;
    if (self != NULL)
        os_subst_clean(fs_subst, self, NULL);
}
#endif

int
os_fail_init(void)
{
    int rc;

#ifdef HAVE_THREADS
    os_tls_init( &fs_lock_key );
#endif
    fs_subst = os_subst_create();
    if (fs_subst == NULL) {
        rc = get_db_error();
#ifdef HAVE_THREADS
        os_tls_destroy( &fs_lock_key );
#endif
        return rc;
    }

#ifdef HAVE_THREADS
    os_thread_add_finalizer( &fs_thread_finalizer, &fs_thread_finalizer_proc, NULL );
#endif
    fs_reset();

#ifdef DB_DEBUG
//    fs_set(FS_MALLOC, 1002, 0, 0, FS_ACTION_FAIL);
#endif
    return DB_NOERROR;
}

int
os_fail_done(void)
{
    os_subst_destroy( fs_subst );
#ifdef HAVE_THREADS
    os_thread_remove_finalizer( &fs_thread_finalizer );
    os_tls_destroy( &fs_lock_key );
#endif
    return DB_NOERROR;
}

static void
fs_reset(void)
{
    memset( &fs_state, 0, sizeof(fs_state) );
}

#ifdef DB_DEBUG
static void
fs_set(int service, int skip_count, int fail_probability, int snapshot, int action)
{
    fs_State * state = &fs_state[service];

    state->action = action;
    state->skip_count = skip_count;
    state->fail_probability = fail_probability;
    state->snapshot = snapshot;
    state->cur_count = 0;
    state->fail_count = 0;

    state->enabled = FS_ENABLED(action);
    fs_reschedule(service, 1);
}
#endif

static void
fs_reschedule(int service, int init)
{
    os_atomic_t x;
    os_atomic_t schedule = 0;
    /* try to be thread-safe without locks (at lest, if we can perform
     * next few lines without size_t counter overflow.
     */

    if (init)
        schedule = fs_state[service].skip_count;
    
    if (fs_state[service].fail_probability > 1)
        schedule += os_rand() % fs_state[service].fail_probability;

    /* ... set to non-valid value. so that the future increments would not be comparable */
    x = os_atomic_fetch(&fs_state[service].fail_count);

    if (schedule > x)
        x = schedule;
    
    os_atomic_store(&fs_state[service].cur_count, x + 1);

    /* ... schedule new failure */
    os_atomic_store(&fs_state[service].fail_count, schedule);

    /* ... reset the counter */
    os_atomic_store(&fs_state[service].cur_count, 0);
}

void
fs_process_disable(void)
{
    os_atomic_inc( &fs_lock_count );
}

void
fs_process_enable(void)
{
    os_atomic_t newval;
    DB_ASSERT( fs_lock_count > 0 );
    newval = os_atomic_dec( &fs_lock_count );
    DB_ASSERT( newval >= 0 );
}

void
fs_thread_disable(void)
{
#ifdef HAVE_THREADS
    os_tls_value_t x;
    uintptr_t val;
    
    if (DB_FAILED(os_tls_get( fs_lock_key, &x )))
        val = 0;
    else
        val = (uintptr_t)x;
    
    os_tls_set( fs_lock_key, (os_tls_value_t)(val + 1));
#else
    fs_process_disable();
#endif
}

void
fs_thread_enable(void)
{
#ifdef HAVE_THREADS
    os_tls_value_t x;
    uintptr_t val;
    
    if (DB_FAILED(os_tls_get( fs_lock_key, &x )))
        return;
    else {
        val = (uintptr_t)x;
        if (val > 0)
            os_tls_set( fs_lock_key, (os_tls_value_t)(val - 1));
    }
#else
    fs_process_enable();
#endif
}

#define fs_process_enabled()    (fs_lock_count == 0)

int
fs_thread_enabled(void)
{
#ifdef HAVE_THREADS
    os_tls_value_t x;
    
    if (DB_FAILED(os_tls_get( fs_lock_key, &x )))
        return 0;
    else
        return (uintptr_t)x == 0;
#else
    return fs_process_enabled();
#endif
}

int
fs_process_set(const char * name, const char * value)
{
    return os_subst_process_set(fs_subst, name, value);
}

int
fs_thread_set(const char * name, const char * value)
{
    return os_subst_thread_set(fs_subst, name, value);
}

void
fs_stage(int stage)
{
#ifndef FS_IS_FAILCOUNT
    int service;

    switch (stage) {

    case FS_PREPARE:
    case FS_TEST:
    case FS_CLEANUP:
    case FS_DONE:
        for (service = 0; service < FS_MAX; service++) {
            if (fs_state[service].enabled)
                fs_reschedule( service, 1 );
        }
        break;

    default:
        for (service = 0; service < FS_MAX; service++)
            fs_state[service].enabled = 0;
    }
#else
    (void)stage;
#endif
}

/*
 * parse strings:
 * kws    = kw < ',' kw > ...
 * kw     = < word ':' <option> ... >
 * option = S <number>  -- skip count
 *        | P <number>  -- fail probability inverse
 *        | D           -- disable
 *        | E           -- enable
 *        | K           -- fork() 
 *        | T           -- snapshot
 *        | X           -- exec
 *        | Q           -- quit
 *        | F           -- fail
 *        | I           -- ignore
 */
int
fs_setup(const char * mode_string)
{
    const char * begin;
    const char * eq;
    int service;
    fs_State * state;
    fs_State temp_state;

    os_rand_seed( os_current_time() );
    begin = mode_string;
    while(*begin) {
        int len;

        eq = strpbrk(begin, ":=");
        
        if (!eq)
            break;
        
        len = eq - begin;
        
        if (len == 6 && strncmp(begin, "reset", 5) == 0) {
            for (service = 0; service < FS_MAX; service++) {
                fs_state[service].action = FS_ACTION_NONE;
                fs_state[service].enabled = 0;
                fs_state[service].skip_count = 0;
                fs_state[service].fail_probability = 0;
                fs_state[service].snapshot = 0;
                fs_state[service].cur_count = 0;
                fs_state[service].fail_count = 0;
            }
            service = -1;
        }
        else if (len == 4 && strncmp(begin, "exec", 4) == 0) {
            const char * x = eq + 1;
            int i;
            for (i = 0; *x && *x != ';' && *x != ';'; ++i) {
                fs_exec[i] = *x++;
            }
            fs_exec[i] = 0;
            begin = x;
            goto next_arg;
        }
        else if (len == 6 && strncmp(begin, "malloc", 6) == 0)
            service = FS_MALLOC;
        else if (len == 5 && strncmp(begin, "fopen", 5) == 0)
            service = FS_FILE_OPEN;
        else if (len == 5 && strncmp(begin, "fread", 5) == 0)
            service = FS_FILE_READ;
        else if (len == 6 && strncmp(begin, "fwrite", 6) == 0)
            service = FS_FILE_WRITE;
        else if (len == 9 && strncmp(begin, "fflushing", 9) == 0)
            service = FS_FILE_FLUSHING;
        else if (len == 6 && strncmp(begin, "fflush", 6) == 0)
            service = FS_FILE_FLUSH;
        else
            service = -1;
        
        state = (service < 0) ? &temp_state : &fs_state[service];
        
        begin = eq + 1;
        while (isalpha(*begin)) {
            int opt;
            int arg = -1;
            
            opt = *begin++;
            arg = -1;
            if (strchr("SP", opt) && isdigit(*begin)) {
                arg = 0;
                while (isdigit(*begin)) {
                    arg += *begin++ - '0';
                }
            }
            
            switch(opt) {
            case 'D':
                state->enabled = 0;
                break;
                
            case 'E':
                state->enabled = 1;
                break;
                
            case 'S':
                state->skip_count = arg;
                if (state->fail_probability <= 0)
                    state->fail_probability = 1;
                state->enabled = 1;
                break;
                
            case 'P':
                state->fail_probability = arg;
                state->enabled = 1;
                break;

            case 'K':
                state->action = FS_ACTION_FORK;
                break;

            case 'T':
                state->snapshot = 1;
                break;

            case 'X':
                state->action = FS_ACTION_EXEC;
                break;

            case 'Q':
                state->action = FS_ACTION_QUIT;
                break;

            case 'F':
                state->action = FS_ACTION_FAIL;
                break;

            case 'I':
                state->action = FS_ACTION_IGNORE;
                break;
            }

            if (service >= 0)
                fs_reschedule( service, 1);
        }
next_arg:
        while (isspace(*begin) || *begin == ',' || *begin == ';')
            ++ begin;
        
    }

    return 0;
}

int
fs_safe(void)
{
#ifdef HAVE_FORK
    return fs_safe_operations;
#else
    return 1;
#endif
}

void
fs_set_guard_frame(void)
{
#ifdef HAVE_THREADS
    uintptr_t me = os_thread_id();
#else
    uintptr_t me = 1;
#endif

    if (os_atomic_cas( &guard_frame.owner, 0, me))
        guard_frame.size = _db_backtrace( guard_frame.data, GUARD_FRAME_SIZE );
}

void
fs_reset_guard_frame(void)
{
#ifdef HAVE_THREADS
    uintptr_t me = os_thread_id();
#else
    uintptr_t me = 1;
#endif

    os_atomic_cas( &guard_frame.owner, me, 0);
}

static
void
fs_get_guard_frame(void *** p, size_t * size)
{
#ifdef HAVE_THREADS
    uintptr_t me = os_thread_id();
#else
    uintptr_t me = 1;
#endif

    if ((uintptr_t)os_atomic_fetch(&guard_frame.owner) == me) {
        *p = guard_frame.data;
        *size = guard_frame.size;
    } else {
        *p = NULL;
        *size = 0;
    }
}

int
fs_failure(int service)
{
    os_atomic_t num;
    int should_break = 0;
    fs_State * state = &fs_state[ service ];

    if (service < 0 || service >= FS_MAX)
        return 0;

#ifdef HAVE_FORK
    if (fs_child)                           /* child process       */
        return 0;
#endif

    if (!fs_process_enabled()               /* failures disabled   */
        || !state->enabled     /* service is disabled */
        || !fs_thread_enabled()             /* thread is disabled  */
        )
        return 0;

    num = os_atomic_inc( &state->cur_count );

    if (state->fail_count == 0) {
        void ** g_frame;
        size_t  g_size;
        fs_get_guard_frame(&g_frame, &g_size);

        should_break = _db_inspect_frame(0, g_frame, g_size) > 0;
    }

    else if (state->fail_count > 0)
        should_break = (num >= state->fail_count);

    else
        should_break = (num == -state->fail_count);

    if (should_break) {
        int result;

        long break_count = os_atomic_cas( &state->break_count, 0, num );
        (void)break_count;

#ifdef DB_FILE_SNAPSHOT
        if (state->snapshot) {
            char prefix [15];
            int len = sizeof(prefix) / sizeof(prefix[0]);
            int pos = len;
            
            prefix[ --pos ] = 0;
            prefix[ --pos ] = '-';
            while( num != 0 ) {
                prefix[ --pos ] = (num % 10) + '0';
                num /= 10;
            }

            while (pos > 0)
                prefix[ --pos ] = '0';

            os_file_snapshot( prefix  );
            os_subst_thread_set(fs_subst, "prefix", prefix );
        }
#endif

        switch ( state->action ) {
#ifdef HAVE_FORK
        case FS_ACTION_FORK:
            {
                int p;
                int status;
                p = fork();
                
                if (p < 0) {
                    /* fork() error */
                    return 0;
                }
                
                if (p == 0) {
                    /* child process */
                    if (state->snapshot)
                        fs_safe_operations = 1;
                    else
                        fs_safe_operations = 0;
                    fs_child = 1;
                    return 1;
                } else {
                    /* parent process */
                
                    /* wait for children to complete */
                    waitpid( p, &status, 0 );
                    
                    /* parent continues without interrupting */
                    result = 0;
                }
            }
            break;
#endif

        case FS_ACTION_EXEC:
            if (fs_exec[0]) {
                char cmd_line[sizeof(fs_exec) / sizeof(fs_exec[0])];
                os_subst( fs_subst, fs_exec, -1, cmd_line, sizeof(cmd_line) );
#ifndef OS_WINCE
                system(fs_exec);
#else
                // TODO: use CreateProcess
                DB_ASSERT( 0 );
#endif
            }
            result = 0;
            break;

        case FS_ACTION_QUIT:
            exit(EXIT_FAILURE + 1);

        case FS_ACTION_FAIL:
            set_db_error(DB_EDBGFAILURE);
            result = 1;
            break;

        case FS_ACTION_IGNORE:
        default:
            result = 0;
            break;
        }

        if (state->action == FS_ACTION_FORK
            || state->action == FS_ACTION_EXEC)
        {
            fs_reschedule( service, 0 );
        }
        return result;

    }

    return 0;
}

int
fs_check(int service)
{
    return (fs_failure(service)) ? DB_EDBGFAILURE : DB_NOERROR;
}

int
fs_begin(void)
{
    return 0;
}

int
fs_done(void)
{
    /* tidy up */
    _db_inspect_frame(-1, NULL, 0);

    return 0;
}

int  fs_enable_break(int service)
{
    int prior_state;
    if (service < 0 || service >= FS_MAX)
        return DB_FAILURE;

    prior_state = fs_state[ service ].enabled;
    fs_state[ service ].enabled = FS_ENABLED(fs_state[ service ].action);

    return prior_state;
}

int  fs_disable_break(int service)
{
    int prior_state;
    if (service < 0 || service >= FS_MAX)
        return DB_FAILURE;

    prior_state = fs_state[ service ].enabled;
    fs_state[ service ].enabled = 0;

    return prior_state;
}

int  fs_set_break(int service, long count, fs_Action action)
{
    fs_State * state = &fs_state[ service ];
    if (service < 0 || service >= FS_MAX)
        return DB_FAILURE;

    state->fail_count = count;
    state->fail_probability = 0;
    state->action = action;
    state->enabled = FS_ENABLED(action);

    state->cur_count = 0;
    state->break_count = 0;

    return 0;
}

int  fs_have_break(int service)
{
    if (service < 0 || service >= FS_MAX)
        return DB_FAILURE;

    return fs_state[ service ].enabled;
}

long fs_get_break_count(int service)
{
    if (service < 0 || service >= FS_MAX)
        return 0;

    return fs_state[ service ].break_count;
}

long fs_reset_break_count(int service)
{
    os_atomic_t cur;
    os_atomic_t * p;
    if (service < 0 || service >= FS_MAX)
        return 0;

    p = &fs_state[ service ].break_count;
    do {
        cur = os_atomic_fetch( p );
    } while( !os_atomic_cas(p, cur, 0) );
    return cur;
}

long fs_get_cur_count(int service)
{
    if (service < 0 || service >= FS_MAX)
        return 0;

    return fs_state[ service ].cur_count;
}

#else

#undef fs_failure

int
fs_failure(int service)
{
    (void)( service );
    return 0;
}

#undef fs_safe

int
fs_safe(void)
{
    return 1;
}

#endif /* DB_ENABLE_FAILURE */
