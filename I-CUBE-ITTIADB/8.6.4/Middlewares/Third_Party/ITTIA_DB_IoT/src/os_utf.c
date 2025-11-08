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

#include "os/os_utf.h"
#include "ittia/os/os_nls.h"
#include "ittia/os/os_debug.h"
#include "ittia/os/os_dump.h"

#ifndef DB_EXCLUDE_UNICODE

#include "ittia/os/os_error.h"
#include "ittia/os/std/malloc.h"
#include "ittia/os/std/errno.h"

#include "os/os_mockup.h"

#ifdef OS_WINCE

/* PATH encoding.
 * Note that following members (UTF-8 encoding, UCS to UTF-8, etc...)
 * are likely to be implemented more efficiently using POSIX's iconv
 * however current implementation should be quite portable.
 */

/* limited support for CE. Assume windows supports DBCS only! */

#include "ittia/os/std/windows.h"

static const CPINFO *
get_cpinfo()
{
	static CPINFO cpinfo;
	static BOOL   init_cpinfo = TRUE;

	if (init_cpinfo) {
		GetCPInfo(CP_ACP, &cpinfo);
		init_cpinfo = FALSE;
	}
	return &cpinfo;
}

#undef MB_CUR_MAX
#define MB_CUR_MAX get_mb_cur_max()

static
int get_mb_cur_max()
{
	return get_cpinfo()->MaxCharSize;
}

static
int wctomb(char * mb, wchar_t wc)
{
	int rc, mbmax;
	BOOL defchar = FALSE;

	if (mb == NULL) /* no state dependency */
		return 0;

	mbmax = MB_CUR_MAX;
	rc = WideCharToMultiByte(CP_ACP,
		0, /** @todo Should WC_COMPOSITECHECK be specified? */
		&wc, 1,
		mb, mbmax,
		NULL, &defchar);

	if (rc == 0 || defchar)
		return -1;

	return rc;
}

static
int mbtowc(wchar_t * wc, const char * mb, size_t count)
{
	int rc;

	if (mb == NULL) /* no state dependency */
		return 0;

	if (IsDBCSLeadByteEx(CP_ACP, *mb)) {
		int mbmax = MB_CUR_MAX;

		/* DBCS only */
		ASSERT(mbmax == 1 || mbmax == 2);

		/* check if number of characters is enough */
		if (count < (size_t)mbmax)
			return -1;

		rc = MultiByteToWideChar(CP_ACP,
			MB_PRECOMPOSED | MB_ERR_INVALID_CHARS,
			(LPCSTR)mb, mbmax,
			wc, 1);

		if (rc == 0)
			return -1;

		return mbmax;
	} else { /* SBCS */
		rc = MultiByteToWideChar(CP_ACP,
			MB_PRECOMPOSED | MB_ERR_INVALID_CHARS,
			(LPCSTR)mb, 1, wc, 1);

		if (rc == 0)
			return -1;
		return 1;
	}
}

#else

#ifndef HAVE_WCTOMB
static
int basic_wctomb(char * mb, wchar_t wc)
{
	if (mb == NULL) /* no state dependency */
		return 0;

  /* Copy only 7-bit ANSI characters, verbatim. */
  if (wc < 0x80) {
    *mb = wc;
    return 1;
  }
  else {
    return -1;
  }
}
#define wctomb basic_wctomb
#endif

#ifndef HAVE_MBTOWC
static
int basic_mbtowc(wchar_t * wc, const char * mb, size_t count)
{
	if (mb == NULL) /* no state dependency */
		return 0;

  /* Copy only 7-bit ANSI characters, verbatim. */
  if (*mb < 0x80) {
    *wc = *mb;
    return 1;
  }
  else {
    return -1;
  }
}
#define mbtowc basic_mbtowc
#endif

#endif


/* transform from UTF-8 representation to the wide char file name */
int db_utf2wcs(wchar_t * buf, int buf_len,
               const unsigned char * src, int src_len)
{
    db_wchar_t c;
/*
    int32_t c;
*/
    int buf_pos = 0, src_pos = 0;

    while(buf_pos + 1 < buf_len) {
        /* */
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;

        /* transform from UTF-8 into unicode */
        int src_rest = src_len < 0 ? DB_UTF8_MAX_LEN : src_len - src_pos;
        int char_len;
        if ((char_len = db_nls_getutf8(&c, &src[src_pos], src_rest)) < 0)
            return set_db_error(DB_EINVPATH);

/*
        if ((char_len = db_utf2wchar(&src[src_pos], &c) ) < 0)
            return set_db_error(DB_EINVPATH);
*/
        src_pos += char_len;

        /* check if unicode is valid (respect Win32's UCS2) */
        if (c != (wchar_t)c)
            return set_db_error(DB_EINVPATH);
        
        buf[buf_pos] = (wchar_t)c;
        ++buf_pos;
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;

    return buf_pos;
}

int db_utf2mbs(char * buf, int buf_len,
               const utfchar_t * src, int src_len)
{
#ifdef HAVE_WCTOMB
    db_wchar_t c;
    int buf_pos = 0, src_pos = 0, char_len;
#ifdef HAVE_ALLOCA
    /* false positive */
    //cppcheck-suppress allocaCalled
    char * mb = (char*)alloca(MB_CUR_MAX);
#else
    char mb[32];
#endif
    int p;
    int src_rest;

    char_len = wctomb(NULL, 0);
    if (char_len!= 0)
        return set_db_error(DB_EOSERROR);

    while(buf_pos + 1 < buf_len) {
        /* */
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;

        /* transform from UTF-8 into unicode */
        src_rest = src_len < 0 ? DB_UTF8_MAX_LEN : src_len - src_pos;
        if ((char_len = db_nls_getutf8(&c, &src[src_pos], src_rest)) < 0)
            return set_db_error(DB_EINVPATH);

/*
        if ((char_len = db_utf2wchar(&src[src_pos], &c) ) < 0)
            return set_db_error(DB_EINVPATH);
*/
        src_pos += char_len;

        /* check if unicode is valid (respect Win32's UCS2) */
        if (c != (wchar_t)c)
            return set_db_error(DB_EINVPATH);
        
        char_len = wctomb(mb, (wchar_t)c);
        if (char_len < 0) goto os_err;
        if (buf_pos + char_len >= buf_len)
            return set_db_error(DB_EINVPATH);

        for(p = 0; p < char_len; p++) {
            buf[buf_pos] = mb[p];
            ++buf_pos;
        }
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;

    return buf_pos;

os_err:
#ifdef HAVE_ERRNO_H
    if (errno == EILSEQ)
        return set_db_error(DB_EINVPATH);
    else
        return set_db_error(DB_EOSERROR);
#else
    return set_db_error(DB_EINVPATH);
#endif
#else
    DB_IN_DEBUG(os_trace_output(__FILE__, __LINE__, DB_TRACE_OSLIB, "not implemented in this build: UTF/MBS conversion"));
    return set_db_error(DB_ENOTIMPL);
#endif
}

/* transform from ANSI representation to the native file name */
int db_mbs2wcs(wchar_t * buf, int buf_len,
               const char * src, int src_len)
{
    int buf_pos = 0, src_pos = 0;
    int char_len, src_rest;
    wchar_t c;

#ifndef OS_WIN32
	/* reset state info (skip in windows) */
	char_len = mbtowc(NULL, NULL, 0);
    if (char_len != 0)
        return set_db_error(DB_EOSERROR);
#endif

    while (true) {
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;
        
        src_rest = src_len < 0 ? MB_CUR_MAX : src_len - src_pos;
        char_len = mbtowc(&c, &src[src_pos], src_rest);
        if (char_len < 0)
            return set_db_error(DB_EINVPATH);

        src_pos += char_len;

        if (buf_pos == buf_len)
            return set_db_error(DB_EINVPATH);

        buf[buf_pos] = c;
        ++buf_pos;
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;
    return buf_pos;
}

/* transform from wide char file name into UTF-8 string */
int db_wcs2utf(utfchar_t * buf, int buf_len,
               const wchar_t * src, int src_len)
{
    int buf_pos = 0;
    int src_pos = 0;

    while (true) {
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;

        int32_t wchar = src[src_pos];
        ++src_pos;
        int char_len = db_nls_pututf8(buf + buf_pos, buf_len - buf_pos - 1, wchar);
/*
        char_len = db_wchar2utf(wchar, buf + buf_pos, buf_len - buf_pos - 1);
*/
        if (char_len < 0)
            return set_db_error(DB_EINVPATH);

        buf_pos += char_len;
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;

    return buf_pos;
}

/* transform from ansi char file name into UTF-8 string */
int db_mbs2utf(utfchar_t * buf, int buf_len,
               const char * src, int src_len)
{
    int buf_pos = 0;
    int src_pos = 0;
    int char_len;
    int src_rest;
    wchar_t wchar;

#ifndef OS_WIN32
	/* reset state info (skip in windows) */
	char_len = mbtowc(NULL, NULL, 0);
    if (char_len != 0)
        return set_db_error(DB_EOSERROR);
#endif

    while (true) {
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;

        src_rest = src_len < 0 ? MB_CUR_MAX : src_len - src_pos;
        char_len = mbtowc(&wchar, src + src_pos, src_rest);
        if (char_len < 0)
            return set_db_error(DB_EINVPATH);
        src_pos += char_len;

        char_len = db_nls_pututf8(buf + buf_pos, buf_len - buf_pos - 1, wchar);
/*
        char_len = db_wchar2utf(wchar, buf + buf_pos, buf_len - buf_pos - 1);
*/
        if (char_len < 0)
            return set_db_error(DB_EINVPATH);

        buf_pos += char_len;
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;

    return buf_pos;
}

/* transform from wide char file name into multi byte string */
int db_wcs2mbs(char * buf, int buf_len,
               const wchar_t * src, int src_len)
{
    int buf_pos = 0;
    int src_pos = 0;
    char mbc[32];
    int p;

    while (true) {
        if ((src_len < 0 && src[src_pos] == 0) || src_pos == src_len)
            break;

        wchar_t wc = src[src_pos];
        ++src_pos;
        
        int char_len = wctomb(mbc, wc);
        if (char_len < 0 || buf_pos + char_len >= buf_len)
            return set_db_error(DB_EINVPATH);

        if (buf_pos + char_len >= buf_len)
            return set_db_error(DB_EINVPATH);

        for(p = 0; p < char_len; p++) {
            buf[buf_pos] = mbc[p];
            ++buf_pos;
        }
    }

    if (buf_pos < buf_len)
        buf[buf_pos] = 0;

    return buf_pos;
}


#ifndef _DEBUG
/*
#error "share this code with os_nls"
*/
#endif

#endif
