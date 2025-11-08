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

#include "ittia/os/os_dump.h"

#include "ittia/os/std/windows.h"
#include <stdio.h>

#ifdef DB_DEBUG
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>
#ifdef HAVE_SYS_STAT_H
#include <sys/stat.h>
#endif
#include "ittia/os/os_nls.h"
#include "ittia/os/os_error.h"
#include "ittia/os/os_malloc.h"
#include "ittia/os/std/io.h"
#include "os/os_lib.h"

#ifdef HAVE_THREADS

#include "ittia/os/os_thread.h"

#	define LOCK() oslib_lock()
#	define UNLOCK() oslib_unlock()

#else /* HAVE_THREADS */

#	define LOCK()
#	define UNLOCK()

#endif /* HAVE_THREADS */

C_HEADER_BEGIN

/* Trace rotation interval in seconds */
#define ROTATE_INTERVAL (60 * 30)

static FILE * trace_file = 0;
static db_bool_t log_owner = DB_FALSE;
static uint32_t enabled_facilities = 0;
static const char top_dir[] = __FILE__;
static int inited = 0;
static char * trace_file_name = NULL;
static char * archive_file_name = NULL;

static int
check_init()
{
    if (!inited) {
        inited = 1;
        trace_file = 0;
        log_owner = DB_FALSE;
        enabled_facilities = 0;
    }
    return 0;
}

int os_dump_init(void)
{
    return check_init();
}

int os_dump_done(void)
{
    return DB_NOERROR;
}

DBDLL_API int os_debug_traced(uint32_t facility)
{
    return (enabled_facilities & facility) != 0;
}

DBDLL_API
uint32_t
os_debug_set(uint32_t enable, uint32_t disable)
{
    uint32_t result;

    if (check_init() < 0)
        return 0;

    /* prevent changing log level while message is outputted */
    LOCK();

    result = enabled_facilities;

    enabled_facilities = (enabled_facilities & ~disable) | enable;

    UNLOCK();

    return result;
}

static void
os_debug_rotate()
{
#ifdef HAVE_SYS_STAT_H
    struct tm * tmptr = NULL;
    struct tm tm;
    struct stat st;
    time_t now;
    time_t file_time;

    if (trace_file == NULL)
        return;

    LOCK();

    if (trace_file == NULL) {
        UNLOCK();
        return;
    }

    fstat(fileno(trace_file), &st);

    now = time(NULL);

    if (st.st_ctime > now
        || (now - st.st_ctime) < ROTATE_INTERVAL)
    {
        UNLOCK();
        return;
    }

    file_time = st.st_mtime;

#ifdef HAVE_LOCALTIME
    tmptr = localtime(&file_time);
#endif
    if (tmptr)
        tm = *tmptr;
    else
        memset(&tm, 0, sizeof(tm));

    if (archive_file_name) {
        sprintf(archive_file_name, "%s.%04u%02u%02u.%02u%02u",
            trace_file_name,
            (unsigned)(tm.tm_year + 1900),
            (unsigned)(tm.tm_mon + 1),
            (unsigned)(tm.tm_mday),
            (unsigned)(tm.tm_hour),
            (unsigned)(tm.tm_min));

        /* do not owerwrite existing files. just keep collecting */
        if (access(archive_file_name, 0) < 0 && errno == ENOENT) {
            fclose(trace_file);

            if (st.st_size == 0) {
                unlink(trace_file_name);
            }

            else {
                rename(trace_file_name, archive_file_name);
            }

            trace_file = fopen(trace_file_name, "at");

#ifdef OS_WIN32
            if (trace_file != NULL) {
                /* avoid windows "tunnelling" effect */
                HANDLE h = (HANDLE)_get_osfhandle( fileno(trace_file) );
                FILETIME    file_time;
                SYSTEMTIME  sys_time;

                GetSystemTime(&sys_time);
                SystemTimeToFileTime(&sys_time, &file_time);

                SetFileTime(h, &file_time, NULL, NULL);
            }
#endif
        }
    }
    UNLOCK();
#endif
}

DBDLL_API int os_debug_file(const char * file_name)

{
    int rc = 0;

    if (check_init() < 0)
        return -1;

    LOCK();

    if (log_owner != DB_FALSE && trace_file != NULL) {
        fclose(trace_file);
    }
    trace_file = NULL;

    if (trace_file_name != NULL) {
        DB_FREE( trace_file_name );
        trace_file_name = NULL;
    }

    if (archive_file_name != NULL) {
        DB_FREE( archive_file_name );
        archive_file_name = NULL;
    }

    if (file_name) {
        trace_file = fopen(file_name, "at");

        if (trace_file == NULL)
            goto err;

        log_owner = DB_TRUE;
        /* allocation requests are logged as well */
        trace_file_name = (char*)DB_REALLOC(trace_file_name, strlen(file_name) + 1);
        if (trace_file_name == NULL)
            goto err;

        strcpy(trace_file_name, file_name);

        archive_file_name = (char*)DB_MALLOC(
            strlen(trace_file_name)
            + 1 /* NUL */
            + 1 /* . */
            + 13 /* YYYYMMDD.HHMM */ );

        if (archive_file_name == NULL)
            goto err;

        os_debug_rotate();
    }
    UNLOCK();
    return rc;

err:

    if (trace_file_name) {
        DB_FREE( trace_file_name );
        trace_file_name = NULL;
    }

    if (archive_file_name) {
        DB_FREE( archive_file_name );
        archive_file_name = NULL;
    }

    if (trace_file) {
        fclose( trace_file );
        trace_file = NULL;
    }

    UNLOCK();
    return -1;
}

static
const char *
skip_file_prefix(const char * file)
{
    const char * p = top_dir;
    const char * c = file;

    if (file == NULL)
        return "";

#ifdef OS_WIN32
#   define FILECASE(c)  toupper(c)
#else
#   define FILECASE(c)  (c)
#endif
    while(FILECASE(*file) == FILECASE(*p)) {

        if (*file == '/' || *file == '\\')
            c = file + 1;

        file++;
        p++;
    }
    return c;
}

static
const char * facility_name(int32_t facility)
{
    switch(facility) {
    case DB_TRACE_USERMSG:  return "User";
    case DB_TRACE_BUFMGR:   return "BufMgr";
    case DB_TRACE_LOCKMGR:  return "LockMgr";
    case DB_TRACE_LOGMGR:   return "LogMgr";
    case DB_TRACE_SPACEMGR: return "SpaceMgr";
    case DB_TRACE_TXMGR:    return "TxMgr";
    case DB_TRACE_CATALOG:  return "Catalog";
    case DB_TRACE_OSLIB:    return "OSLib";
    case DB_TRACE_CAPI:     return "CAPI";
    case DB_TRACE_MEMTABLE: return "MemTable";
    case DB_TRACE_DISKTABLE: return "DiskTable";
    case DB_TRACE_REP:      return "Rep";
    case DB_TRACE_BTREE:    return "Btree";
    case DB_TRACE_HEAP:     return "Heap";
    case DB_TRACE_SQL:      return "SQL";
    case DB_TRACE_IPC:      return "IPC";
    case DB_TRACE_JOURNAL:  return "Journal";
    case DB_TRACE_BTREE_TRAV: return "BtreeTrav";
    default:                return "Error";
    }

}


DBDLL_API void
os_trace_outputv(const char * file,
                 int line,
                 int32_t facility,
                 const char * msg,
                 va_list va)
{
    if ((facility < 0 || os_debug_traced(facility)) && trace_file != 0) {
        char timestamp[26] = "";
#ifdef HAVE_CTIME_R
        time_t t = 0;
        time(&t);
        ctime_r(&t, timestamp);
        /* Replace newline character with a space. */
        timestamp[24] = ' ';
#endif

        os_debug_rotate();
        fprintf(trace_file, "%s%s(%4d): %s: ", timestamp, skip_file_prefix(file), line, facility_name(facility));
        vfprintf(trace_file, msg, va);
        fprintf(trace_file, "\n");
        fflush(trace_file);
    }
}

DBDLL_API void
os_trace_output(const char * file, int line, int32_t facility, const char * msg, ... )
{
    va_list va;
    os_debug_rotate();
    va_start(va, msg);
    os_trace_outputv(file, line, facility, msg, va);
    va_end(va);
}

C_HEADER_END

#ifdef __cplusplus

#include <stdlib.h>

static char * u64toa(uint64_t n, char * buf, int buf_size, int base, int width, int fill)
{
    char * p = buf + buf_size, * s;

    if (width <= 0) s = buf;
    else if (width <= buf_size)
        s = buf + buf_size - width - 1;
    else
        s = buf;
    
    if (p > s) *--p = 0;
    
    if (n == 0) {
        if (p > s) *--p = '0';
    } else {
        while(n > 0) {
            int c = int(n % base);
            
            if (p > s) {
                if (c < 10) *--p = c + '0';
                else *--p = c - 10 + 'A';
            }
            n /= base;
        }
    }
    if (width > 0 && fill > 0) {
        while( p > s )
            *--p = '0';
    }
    return p;
}

static char * s64toa(int64_t n, char * buf, int buf_size, int base, int width, int fill)
{
    int sign;
    char * p;

    if (base != 10)
        return u64toa(n, buf, buf_size, base, width, fill);

    if ((sign = n < 0) != 0)
        n = -n;
    
    if (sign && width > 0)
        width--;

    if (fill == '0') {
        p = u64toa(n, buf, buf_size, 10, width, fill);

        if (p > buf && sign)
            *--p = '-';
    } else {
        p = u64toa(n, buf, buf_size, 10, 0, fill);

        if (p > buf && sign)
            *--p = '-';

        width -= buf_size - (p - buf) - 1;
        while(width-- > 0)
            *--p = fill;
    }

    return p;
}

DBDLL_API DumpStream db_dbgmsg(const char * file, int line, int32_t facility)
{
    DumpStream os;
    if (trace_file == 0) {
        os.visible = 0;
    } else {
        if (facility < 0)
            os.visible = 1;
        else {
            os.visible = os_debug_traced(facility);
        }
    }

    if (os.visible)
        os_debug_rotate();

    if (os.visible && file != NULL) {
#ifdef HAVE_CTIME_R
        char timestamp[26] = "";
        time_t t = 0;
        time(&t);
        ctime_r(&t, timestamp);
        /* Replace newline character with a space. */
        timestamp[24] = ' ';
        os << timestamp;
#endif

        os << skip_file_prefix(file) << '(' << intw(line, (line < 10000 ? 4 : 0)) << "): ";
#ifdef HAVE_THREADS
        os << '[' << hexw(os_thread_id()) << "] ";
#endif
        if (facility < 0)
            os << "Error: ";
        else {
            os << facility_name(facility) << ": ";
        }
    }
    return os;
}

DBDLL_API DumpStream::DumpStream(const DumpStream& os)
{
    LOCK();
    visible = os.visible;
}

DBDLL_API DumpStream::DumpStream() : visible(0)
{
    LOCK();
}

DBDLL_API DumpStream::~DumpStream()
{
    flush();
    UNLOCK();
}

DBDLL_API DumpStream& DumpStream::output(char c)
{
    if (visible && trace_file)
        fprintf(trace_file, "%c", c);
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(const char * s)
{
    if (visible && trace_file)
        fprintf(trace_file, "%s", s);
    return *this;
}

static
void
nls_prints(int enc, const void * buf, int buf_size)
{
    db_wchar_t wc;
    const int out_buf_size = 10;
    wchar_t out_buf[out_buf_size];
    int pos = 0;
    int char_len;
    int str_len;
    const char * s = (const char *)buf;
    
    while( (char_len = db_nls_getbuf(enc, &wc, s + pos, buf_size - pos)) > 0) {
        /* convert into wchar_t */
        str_len = db_nls_putstr(DB_NLS_WCHAR, out_buf, out_buf_size, wc);
        fprintf(trace_file, "%.*ls", char_len, out_buf);
        pos += char_len;
    }
}

DBDLL_API DumpStream& DumpStream::ansistr(const char * s, int len)
{
    if (visible && trace_file)
        nls_prints(DB_NLS_ANSI, s, len * sizeof(*s));
    return *this;
}

DBDLL_API DumpStream& DumpStream::utf8str(const uint8_t * s, int len)
{
    if (visible && trace_file)
        nls_prints(DB_NLS_UTF8, s, len * sizeof(*s));
    return *this;
}

DBDLL_API DumpStream& DumpStream::utf16str(const uint16_t * s, int len)
{
    if (visible && trace_file)
        nls_prints(DB_NLS_UTF16, s, len * sizeof(*s));
    return *this;
}

DBDLL_API DumpStream& DumpStream::utf32str(const uint32_t * s, int len)
{
    if (visible && trace_file)
        nls_prints(DB_NLS_UTF32, s, len * sizeof(*s));
    return *this;
}


DBDLL_API DumpStream& DumpStream::output(const wchar_t * s)
{
    if (visible && trace_file)
        fprintf(trace_file, "%ls", s);
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(signed char c, int width, int base, int fill)
{
    if (visible) {
        if (base == 0) {
            fprintf(trace_file, "%*c", width, c);
        } else {
            char s[22];
            fputs(s64toa(c, s, sizeof(s), base, width, fill), trace_file);
        }
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(unsigned char c, int width, int base, int fill)
{
    if (visible) {
        if (base == 0) {
            fprintf(trace_file, "%*c", width, c);
        } else {
            char s[22];
            fputs(u64toa(c, s, sizeof(s), base, width, fill), trace_file);
        }
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(signed short c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(s64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(unsigned short c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(u64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(signed int c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(s64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(unsigned int c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(u64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(signed long c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(s64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(unsigned long c, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(u64toa(c, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

#ifdef HAVE_LONGLONG
DBDLL_API DumpStream& DumpStream::output(longlong_t n, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(s64toa(n, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(ulonglong_t n, int width, int base, int fill)
{
    if (visible) {
        char s[22];
        fputs(u64toa(n, s, sizeof(s), base, width, fill), trace_file);
    }
    return *this;
}
#endif /* HAVE_LONGLONG */

DBDLL_API DumpStream& DumpStream::output(float n)
{
    if (visible) {
        fprintf(trace_file, "%f", n);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(double n)
{
    if (visible) {
        fprintf(trace_file, "%f", n);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(bool n)
{
    if (visible) {
        fputs(n ? "true" : "false", trace_file);
    }
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(const void * p)
{
    if (visible && trace_file)
        fprintf(trace_file, "%p", p);
    return *this;
}

DBDLL_API DumpStream& DumpStream::output(const void * s, int width, int base, int fill)
{
    switch(sizeof(s)) {
    case sizeof(uint8_t): return output((uint8_t)(uintptr_t)s, width, base, fill);
    case sizeof(uint16_t): return output((uint16_t)(uintptr_t)s, width, base, fill);
    case sizeof(uint32_t): return output((uint32_t)(uintptr_t)s, width, base, fill);
#ifdef HAVE_INT64
    case sizeof(uint64_t): return output((uint64_t)(uintptr_t)s, width, base, fill);
#endif
    }
    return *this;
}

static inline int digit(int x)
{
    return x < 10 ? '0' + x : 'A' + (x - 10);
}

DBDLL_API DumpStream& DumpStream::dump(const void * ptr, int size, DumpStyle style )
{
    if (visible && trace_file) {
        const uint8_t * p = (const uint8_t*) ptr;
        int j;
        char s[101];
        int n = 0;

        output('[');

        if (style == DUMP_HEX || style == DUMP_HEXA) {
            for(j = 0; j < size; j++) {
                s[n++] = digit(p[j] >> 4);
                s[n++] = digit(p[j] & 0x0F);

                if (n == sizeof(s) - 1) {
                    s[n] = 0;
                    fputs(s, trace_file);
                    n = 0;
                }
            }
        }

        if (style == DUMP_HEXA) {
            s[n++] = ' ';
            s[n++] = ' ';
            if (n == sizeof(s) - 1) {
                s[n] = 0;
                fputs(s, trace_file);
                n = 0;
            }
        }

        if (style == DUMP_ASCII || style == DUMP_HEXA) {
            for(j = 0; j < size; j++) {
                s[n++] = p[j] < ' ' || p[j] > '~' ? '.' : p[j];

                if (n == sizeof(s) - 1) {
                    s[n] = 0;
                    fputs(s, trace_file);
                    n = 0;
                }
            }
        }
        
        if (n > 0) {
            s[n] = 0;
            fputs(s, trace_file);
        }
        output(']');
    }
    return *this;
}

DBDLL_API void DumpStream::flush()
{
    if (visible && trace_file)
        fflush(trace_file);
}

#endif /* __cplusplus */

#endif /* DB_DEBUG */

#if defined(OS_CROSSWORKS)
#include <cross_studio_io.h>
#endif

C_LINKAGE void DB_CDECL
os_dbg_vprintf(const char * msg, va_list va)
{
#ifdef OS_WINNT
    if (IsDebuggerPresent() == TRUE) {
        char buf[256];
        _vsnprintf(buf, sizeof(buf), msg, va);
        OutputDebugStringA(buf);
    } else {
        vfprintf(stderr, msg, va);
    }
#elif defined(OS_CROSSWORKS)
    debug_vprintf(msg, va);
#elif !defined(OS_IAR)
    vfprintf(stderr, msg, va);
#else
    vprintf(msg, va);
#endif
}

C_LINKAGE void DB_CDECL
os_dbg_printf(const char * msg, ...)
{
    va_list va;
    va_start(va, msg);
    os_dbg_vprintf(msg, va);
    va_end(va);
}
