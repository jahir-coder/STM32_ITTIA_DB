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
#include "ittia/os/os_sem.h"
#include "os/freertos/ittia_freertos.h"
#include "os_utils.h"

#include "semphr.h"
#include "projdefs.h"

DBDLL_API int os_sem_init(os_sem_t * sem, int navailable)
{
    *sem = xSemaphoreCreateCounting(DB_SEMAPHORE_MAX_COUNT, (UBaseType_t)navailable);
    // The only documented error condition is running out of memory
    return *sem == NULL ? DB_ENOMEM : DB_NOERROR;
}

DBDLL_API int os_sem_destroy(os_sem_t * sem)
{
    vSemaphoreDelete(*sem);
    return DB_NOERROR;
}

DBDLL_API int os_sem_wait(os_sem_t * sem, os_wait_time_t time)
{
    // TODO: SCALE_TIME is more precise with Hz than period
    TickType_t ticks_to_wait = SCALE_TIME(time, OS_WAIT_TIME_PREC, 1000 / portTICK_PERIOD_MS);
    // The only documented error condition is an expired timeout
    return xSemaphoreTake(*sem, ticks_to_wait) == pdTRUE ? DB_NOERROR : DB_ELOCKED;
}

DBDLL_API int os_sem_post(os_sem_t * sem, int how_many)
{
    while( how_many > 0 ) {
        if (xSemaphoreGive(*sem) == pdFALSE) {
            // An error should only occur if the semaphore is used incorrectly
            return DB_EOSERROR;
        }
        --how_many;
    }
    return DB_NOERROR;
}

#endif /* HAVE_FREERTOS_THREADS */
