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

#if defined(HAVE_THREADS) && defined(HAVE_FREERTOS_THREADS)

#include "ittia/os/os_error.h"
#include "ittia/os/os_thread.h"
#include "os/freertos/ittia_freertos.h"

#include "semphr.h"
#include "projdefs.h"

DBDLL_API uintptr_t
os_thread_id()
{
#if ( configUSE_TRACE_FACILITY == 1 )
    return uxTaskGetTaskNumber(xTaskGetCurrentTaskHandle());
#else
    return (uintptr_t)(void*)xTaskGetCurrentTaskHandle();
#endif
}

DBDLL_API os_thread_t * os_thread_self(void)
{
    return xTaskGetCurrentTaskHandle();
}

DBDLL_API int os_thread_attach(void)
{
    return DB_NOERROR;
}

DBDLL_API int os_thread_detach(void)
{
    return DB_NOERROR;
}

#endif /* HAVE_FREERTOS_THREADS */
