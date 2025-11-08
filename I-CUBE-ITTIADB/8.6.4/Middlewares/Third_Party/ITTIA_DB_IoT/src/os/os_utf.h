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

#ifndef OS_UTF_H
#define OS_UTF_H

#include "ittia/os/os_config.h"

#ifndef DB_EXCLUDE_UNICODE

#include "ittia/os/std/string.h"
#include "ittia/os/std/types.h"

C_HEADER_BEGIN

typedef unsigned char utfchar_t;

int db_utf2wcs(wchar_t * buf, int buf_len, const utfchar_t * src, int src_len);
int db_utf2mbs(char * buf, int buf_len, const utfchar_t * src, int src_len);
int db_mbs2wcs(wchar_t * buf, int buf_len, const char * src, int src_len);
int db_wcs2utf(utfchar_t * buf, int buf_len, const wchar_t * src, int src_len);
int db_mbs2utf(utfchar_t * buf, int buf_len, const char * src, int src_len);
int db_wcs2mbs(char * buf, int buf_len, const wchar_t * src, int src_len);

C_HEADER_END

#endif

#endif /* _OS_UTF_H_ */
