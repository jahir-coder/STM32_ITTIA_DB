/**************************************************************************/
/*                                                                        */
/*      Copyright (c) 2005-2021 by ITTIA L.L.C. All rights reserved.      */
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

#include "ittia/os/os_config.h"

#if defined(HAVE_FREERTOS_THREADS)

#include "ittia/os/os_error.h"
#include "os/freertos/ittia_freertos.h"

#include "ittia/os/os_wait_time.h"
#include "os_utils.h"

#include "task.h"

#include <time.h>

// Return milliseconds since an arbitrary time, with wrap around on overflow
DBDLL_API os_wait_time_t
os_current_time(void)
{
    return SCALE_TIME( xTaskGetTickCount(), 1000 / portTICK_PERIOD_MS, OS_WAIT_TIME_PREC );
}

// Return microseconds elapsed since an arbitrary time or, for an accurate
// database-generated current timestamp, since epoch 1970-01-01T00:00:00Z.
DBDLL_API void
os_day_time(os_day_time_t * current_time)
{
    static os_day_time_t base_time = 0;
    if (base_time == 0) {
        // Initialize base timestamp from time() function on first use
        base_time = time(NULL);
        base_time = SCALE_TIME(base_time, 1, OS_DAY_TIME_PREC);
        base_time -= SCALE_TIME(xTaskGetTickCount(), 1000 / portTICK_PERIOD_MS, OS_DAY_TIME_PREC);
    }
    *current_time = base_time + SCALE_TIME( xTaskGetTickCount(), 1000 / portTICK_PERIOD_MS, OS_DAY_TIME_PREC );
}

DBDLL_API void
os_sleep(os_wait_time_t time)
{
    vTaskDelay(SCALE_TIME( time, OS_DAY_TIME_PREC, 1000 / portTICK_PERIOD_MS ));
}

DBDLL_API void
os_cpu_yield(void)
{
    taskYIELD();
}

#endif /* HAVE_FREERTOS_THREADS */
