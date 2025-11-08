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
#include "ittia/os/os_mutex.h"
#include "os/freertos/ittia_freertos.h"

#include "semphr.h"
#include "projdefs.h"

DBDLL_API int os_mutex_init(os_mutex_t * mutex)
{
    *mutex = xSemaphoreCreateRecursiveMutex();
    // The only documented error condition is running out of memory
    return *mutex == NULL ? DB_ENOMEM : DB_NOERROR;
}

DBDLL_API int os_mutex_destroy(os_mutex_t * mutex)
{
    vSemaphoreDelete(*mutex);
    return DB_NOERROR;
}

DBDLL_API int os_mutex_trylock(os_mutex_t * mutex)
{
    // The only documented error condition is an expired timeout
    return xSemaphoreTakeRecursive(*mutex, 0) == pdTRUE ? DB_NOERROR : DB_ELOCKED;
}

DBDLL_API int os_mutex_lock(os_mutex_t * mutex)
{
    // The only documented error condition is an expired timeout
    return xSemaphoreTakeRecursive(*mutex, portMAX_DELAY) == pdTRUE ? DB_NOERROR : DB_ELOCKED;
}

DBDLL_API int os_mutex_unlock(os_mutex_t * mutex)
{
    // No error should occur if the mutex is used correctly
    return xSemaphoreGiveRecursive(*mutex) == pdTRUE ? DB_NOERROR : DB_EOSERROR;
}

#endif /* HAVE_FREERTOS_THREADS */
