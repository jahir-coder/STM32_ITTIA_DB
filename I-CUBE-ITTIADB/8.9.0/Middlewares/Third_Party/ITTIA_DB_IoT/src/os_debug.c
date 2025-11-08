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

#include "ittia/os/os_debug.h"

#ifdef DB_DEBUG

#include "ittia/os/os_wait_time.h"
#include "ittia/os/os_compiler.h"
#include "ittia/os/std/windows.h"
#include "ittia/os/std/string.h"
#include "ittia/os/os_atomic.h"
#include "ittia/os/os_debug.h"
#include "ittia/os/std/time.h"
#include "ittia/os/os_rand.h"
#include "ittia/os/std/io.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef ANDROID
#include <android/log.h>
#endif

#ifdef OS_LINUX
#include <sys/wait.h>
#endif

#ifdef OS_WICED
#include "wwd_assert.h"
#endif

#ifdef OS_WIN32

#include <ctype.h>

#ifdef OS_WINCE
#define IsDebuggerPresent() (TRUE)
#define IsConsoleApp()      (FALSE)

#else /* Non CE */

#include <conio.h>
int IsConsoleApp()
{
    return GetStdHandle(STD_INPUT_HANDLE) != NULL;
}
#endif

/*
   Dynamically link to MessageBoxA to avoid dependency on user32.lib and
   to avoid wide-char when compiling for unicode.
*/
#ifdef MessageBox
#undef MessageBox
#endif
int WINAPI InitMessageBox(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
typedef int (WINAPI * PMessageBox)(HWND, LPCSTR, LPCSTR, UINT);
static PMessageBox MessageBox = InitMessageBox;

int WINAPI InitMessageBox(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)
{
  static DWORD err_code = 0;
  if ( err_code )
    SetLastError(err_code);
  else {
    HANDLE hLib;
	FARPROC Proc;
    hLib = LoadLibrary(TEXT("user32.dll"));
#ifdef OS_WINCE
    Proc = GetProcAddress(hLib, L"MessageBoxA");
#else
    Proc = GetProcAddress(hLib, "MessageBoxA");
#endif

    if ( hLib== NULL || Proc == NULL )
      err_code = GetLastError();
    else {
      MessageBox = (PMessageBox)Proc;
      return MessageBox(hWnd, lpText, lpCaption, uType);
    }
  }
  return 0;
}

#endif

#if defined(OS_POSIX) || defined(OS_MINGW) || defined(OS_OTHER)
void db_trap()
{
#if defined(OS_CPU_X86) && defined(OS_GNUC)
    asm ("int3");
#elif defined(DB_DEBUG) && !defined(ARM) && !defined(__ARM) && !defined(OS_OTHER)
    abort();
#else
    printf("Set breakpoint at db_trap to debug assertions.\n");
#endif
}

#endif

static os_dbg_break_callback_t os_dbg_break_callback = NULL;
static void * os_dbg_break_object = NULL;

C_LINKAGE
void os_dbg_break_set_callback(os_dbg_break_callback_t callback, void * object)
{
    os_dbg_break_callback = callback;
    os_dbg_break_object = object;
}

C_LINKAGE
void os_dbg_break(const char * file, int line, const char * fmt, ...)
{
    if (os_dbg_break_callback != NULL) {
        va_list va;
        va_start(va, fmt);
        os_dbg_break_callback(os_dbg_break_object, file, line, fmt, va);
        va_end(va);
    }
    else {
#if defined(OS_WIN32) && !defined(OS_MINGW)
        int rc;
        char buf[256], *begin, * end;
        va_list va;

#ifdef MB_CANCELTRYCONTINUE
        static char gui_prompt[] = "\n\nPress Cancel to exit immediately, or Continue to ignore this error.\nIf a debugger is attached, press Try Again to break on this error.\n";
        const int MB_MODE     = MB_CANCELTRYCONTINUE;
        const int MB_EXIT     = IDCANCEL;
        const int MB_RETRY    = IDTRYAGAIN;
        const int MB_CONTINUE = IDCONTINUE;
#else
        static char gui_prompt[] = "\n\nPress Abort to exit immediately, or Ignore to continue.\nIf a debugger is attached, press Retry to break on this error.\n";
        const int MB_MODE     = MB_ABORTRETRYIGNORE;
        const int MB_EXIT     = IDABORT;
        const int MB_RETRY    = IDRETRY;
        const int MB_CONTINUE = IDIGNORE;
#endif
        static char console_prompt[] = "\nAbort, Debug, Ignore? ";
        char *prompt = IsConsoleApp() ? console_prompt : gui_prompt;

        begin = buf;
        end = buf + sizeof(buf) - strlen(prompt) + 1;

        if (end - begin > 0) {
            _snprintf(begin, end - begin, "%s(%d): ", file, line);
            begin[end - begin - 1] = '\0';
            begin += strlen(begin);
        }

        if (end - begin > 0) {
            va_start(va, fmt);
            _vsnprintf(begin, end - begin, fmt, va);
            begin[end - begin - 1] = '\0';
            begin += strlen(begin);
            va_end(va);
        }

        strncpy(begin, prompt, sizeof(buf) - (begin - buf));
        buf[sizeof(buf) - 1] = '\0';
#ifndef OS_WINCE
        if ( IsConsoleApp() )
	    {
		    int c;
		    cprintf("%s", buf);
		    do {
			    c = _getch();
			    switch (toupper(c)) {
			    case 'A': rc = MB_EXIT; break;
			    case 'D': rc = MB_RETRY; break;
			    case 'I': rc = MB_CONTINUE; break;
			    default: rc = 0;
			    }
		    } while ( !rc );
		    cprintf("%c\n", c);
	    }
	    else
	    {
		    rc = MessageBox(NULL, buf, "Failed ITTIA DB Quality Assurance Check", MB_MODE);
		    if ( rc == 0 ) {
			    va_start(va, fmt);
			    fprintf(stderr, "%s(%d): ", file, line);
			    vfprintf(stderr, fmt, va); fprintf(stderr, "\n");
			    va_end(va);
			    fflush(stderr);
			    rc = MB_EXIT;
		    }
	    }
#else
        {
            wchar_t wcstr[sizeof(buf)];
            mbstowcs(wcstr, buf, sizeof(buf));
	        rc = MessageBoxW(NULL, wcstr, _T("Failed ITTIA DB Quality Assurance Check"), MB_MODE);
            if (rc == 0)
                rc = MB_EXIT;
        }
#endif

        if (rc == MB_RETRY && IsDebuggerPresent() )
            DebugBreak();
        if (rc == MB_EXIT)
            ExitProcess(EXIT_FAILURE);

#elif defined(ANDROID)

        va_list va;
        va_start(va, fmt);
        __android_log_print(ANDROID_LOG_FATAL, "ITTIA DB SQL", "Debug assertion failed at %s line %d", file, line);
        __android_log_vprint(ANDROID_LOG_FATAL, "ITTIA DB SQL", fmt, va);
        va_end(va);
        db_trap(); /* abort(); */

#elif defined(OS_WICED)
        WPRINT_MACRO(("Debug assertion failed at %s line %d\n\r", file, line));
        WICED_ASSERTION_FAIL_ACTION();

#elif defined(OS_POSIX) || defined(OS_MINGW) || defined(OS_OTHER)

        va_list va;
        va_start(va, fmt);
        fprintf(stderr, "%s(%d): ", file, line);
        vfprintf(stderr, fmt, va);
        va_end(va);
        fflush(stderr);
        db_trap(); /* abort(); */

#endif
    }
}

#if defined(HAVE_THREADS)
#undef os_debug_yield
DBDLL_API void
os_debug_yield()
{
    os_cpu_yield();
}

#undef os_debug_ryield
DBDLL_API void
os_debug_ryield()
{
    if (os_rand() % 1000 == 0)
        os_debug_yield();
}
#endif

#endif /* DB_DEBUG */

/*** Stack trace ***/

#include "ittia/os/os_cpu.h"

#if defined(DB_DEBUG) && defined(OS_CPU_X86) && defined(OS_MSC)
#   define  DB_ENABLE_STACK_TRACE
#endif

#if defined(DB_ENABLE_STACK_TRACE)

#if defined(OS_WIN32) && !defined(_M_X64)
#include "ittia/os/std/windows.h"
#include <dbghelp.h>
#include <stdio.h>

typedef BOOL (WINAPI * StackWalkType)(
    DWORD                             MachineType,
    HANDLE                            hProcess,
    HANDLE                            hThread,
    LPSTACKFRAME                      StackFrame,
    PVOID                             ContextRecord,
    PREAD_PROCESS_MEMORY_ROUTINE      ReadMemoryRoutine,
    PFUNCTION_TABLE_ACCESS_ROUTINE    FunctionTableAccessRoutine,
    PGET_MODULE_BASE_ROUTINE          GetModuleBaseRoutine,
    PTRANSLATE_ADDRESS_ROUTINE        TranslateAddress
    );

typedef VOID (WINAPI * RtlCaptureContextType)(
      /* __out  */ PCONTEXT ContextRecord
    );

typedef BOOL (WINAPI * SymInitializeType)(
    /* __in      */ HANDLE hProcess,
    /* __in_opt  */ PCTSTR UserSearchPath,
    /* __in      */ BOOL fInvadeProcess
);

static BOOL dbg_help_loaded = FALSE;
static StackWalkType StackWalkPtr = NULL;
static RtlCaptureContextType RtlCaptureContextPtr = NULL;
static SymInitializeType SymInitializePtr = NULL;

static void set_flat_address(ADDRESS * addr, uintptr_t val)
{
    addr->Offset  = val;
    addr->Segment = 0;
    addr->Mode    = AddrModeFlat;
}

static void * get_flat_address(const ADDRESS * addr)
{
    DB_ASSERT( addr->Mode == AddrModeFlat );
    return (void*)addr->Offset;
}

static PVOID WINAPI
FunctionTableAccessRoutine( /* __in */ HANDLE hProcess, /* __in  */ DWORD AddrBase )
{
    (void)hProcess;
    (void)AddrBase;
    return NULL;
}

static DWORD WINAPI
GetModuleBaseRoutine( /* __in */ HANDLE hProcess, /* __in */ DWORD Address )
{
    (void)hProcess;
    (void)Address;
    return 0;
}

#if DB_MSVS_VERSION( 2003 )
#   pragma optimize("y", off)
#elif DB_GNUC_VERSION(4,4,0)
#   pragma GCC push_options // on gcc < 4.4 use -fno-omit-frame-pointer instead
#   pragma GCC optimize ("O0")
#else
#   error "Ensure stack frame optimization is turned off while compiling this file"
#endif

int _db_backtrace(void ** buffer, int size)
{
#ifndef OS_CPU_X86
#   error "Platform is not supported"
#endif
    STACKFRAME  stack_frame;
    CONTEXT     context;
    int         j = 0;
    int         skip;
    HANDLE      hProcess = GetCurrentProcess();
    HANDLE      hThread = GetCurrentThread();

    if (!dbg_help_loaded) {
        HMODULE hmod;

        dbg_help_loaded = TRUE;
        hmod = LoadLibrary(TEXT("dbghelp.dll"));

        if (hmod == NULL)
            return 0;

        StackWalkPtr = (StackWalkType)GetProcAddress(hmod, "StackWalk");
        SymInitializePtr = (SymInitializeType)GetProcAddress(hmod, "SymInitialize");

        hmod = LoadLibrary(TEXT("kernel32.dll"));
        RtlCaptureContextPtr = (RtlCaptureContextType)GetProcAddress(hmod, "RtlCaptureContext");

        if (SymInitializePtr != NULL)
            SymInitializePtr(hProcess, NULL, FALSE);
    }

    if (StackWalkPtr == NULL
        || RtlCaptureContextPtr == NULL)
        return 0;

    /* initialize the frame */
    memset(&stack_frame, 0, sizeof(stack_frame));

#if 0
    _asm call next;
    _asm next: pop eax;
    _asm mov context.Eip, eax;
    _asm mov context.Ebp, ebp;
    _asm mov context.Esp, esp;
    skip = 1; /* skip current frame */
    
#else
    context.ContextFlags = CONTEXT_FULL;
    RtlCaptureContextPtr( &context );
    skip = 0;
#endif

    set_flat_address( &stack_frame.AddrPC,    context.Eip );
    set_flat_address( &stack_frame.AddrStack, context.Esp );
    set_flat_address( &stack_frame.AddrFrame, context.Ebp );

    /* StackWalk() goes up one frame for each call. */

    while(j < size &&
        StackWalkPtr(IMAGE_FILE_MACHINE_I386, hProcess, hThread, &stack_frame, &context,
            NULL, &FunctionTableAccessRoutine, &GetModuleBaseRoutine, NULL))
    {
        void * addr = get_flat_address(&stack_frame.AddrPC);

        if (addr == NULL)
            break;

        if (skip) {
            --skip;
            continue;
        }

        buffer[j++] = addr;
    }
    return j;
}

#if DB_MSVS_VERSION( 2003 )
#   pragma optimize( "", on )
#elif DB_GNUC_VERSION(4,4,0)
#   pragma GCC pop_options
#else
#   error "Ensure stack frame optimization is turned off while compiling this file"
#endif

#elif defined(GLIBC)
#define _db_backtrace backtrace
#else
int _db_backtrace(void ** buffer, int size)
{
    return -1;
}
#endif

struct addrtab
{
    void ** data;
    unsigned size;
    unsigned used;
};

static struct addrtab cur_addrtab = {NULL, 0};
static int have_backtrace = -1;

static int addrtab_insert(struct addrtab * cur_tab, void * data );

static void
addrtab_close(struct addrtab * cur_tab)
{
    if (cur_tab->data != NULL) {
        free( cur_tab->data );
        cur_tab->data = NULL;
    }

    cur_tab->size = 0;
    cur_tab->used = 0;
}

static void
grow_addrtab(struct addrtab * cur_tab)
{
    struct addrtab new_tab;
    unsigned n = cur_tab->size;
    unsigned j;

    if (n == 0)
        n = 32;
    else
        n *= 2;

    new_tab.data = (void**) calloc(n, sizeof(*new_tab.data));
    new_tab.size = n;
    new_tab.used = 0;

    if (new_tab.data == NULL)
        abort();

    /* reinsert data */
    for (j = 0; j < cur_tab->size; ++j) {
        void * data = cur_tab->data[j];
        if (data)
            addrtab_insert( &new_tab, data );
    }

    if (cur_tab->data)
        free (cur_tab->data);

    *cur_tab = new_tab;
}

static int
addrtab_insert(struct addrtab * cur_tab, void * data )
{
    unsigned index;
    unsigned nattempts;

    if (cur_tab->size == 0)
        grow_addrtab(cur_tab);

restart:
    index = ((uintptr_t)data / 4) * 15485863 % cur_tab->size;
    nattempts = 2;
    
    while (true) {
        
        if (cur_tab->data[index] == NULL) {
            /* not found, insert */
            cur_tab->data[index] = data;
            cur_tab->used++;
            return 1;
        }
        
        else if (cur_tab->data[index] == data) {
            /* found */
            return 0;
        }
        
        /* hash collision */
        else {
            unsigned ratio = cur_tab->used * 100 / cur_tab->size;
            if (ratio > 50 && nattempts-- == 0) {
                /* table has been overflown */
                grow_addrtab(cur_tab);

                /* update indexes */
                goto restart;
            }
        
            else {
                /* consider the next slot */
                index = (index + 30011) % cur_tab->size;
            }
        }

    }

}

int
_db_inspect_frame(int request, void ** guard_frame, int guard_size)
{
#define STACK_SIZE 128
    void * stack[STACK_SIZE];
    int depth;
    int j;
    int inspectable = 0;

    if (request < 0) {
        /* close */
        addrtab_close( &cur_addrtab );
        return 0;
    }

    depth = _db_backtrace(stack, STACK_SIZE);

    if (have_backtrace < 0) {
        have_backtrace = (depth > 0);
    }

    if (request)
        return have_backtrace;

    /* when no stacktrace could be obtained, inspect always */
    if (depth <= 0)
        return -1;

    for (j = depth; j-- > 0; ) {
        int inserted;
        void * addr = stack[j];
        if (guard_frame) {
            int gpos;

            for (gpos = guard_size; gpos--> 0; ) {
                if (addr == guard_frame[gpos])
                    break;
            }

            if (gpos >= 0)
                continue;
        }

        inserted = addrtab_insert( &cur_addrtab, addr );
        inspectable |= inserted;
    }

    if (inspectable)
        return 1;

    return inspectable;
}

#elif defined(DB_DEBUG)

int
_db_inspect_frame(int request, void ** guard_frame, int guard_size)
{
    return 0;
}

int _db_backtrace(void ** buffer, int size)
{
    return 0;
}

#endif /* DB_ENABLE_STACK_TRACE */
