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

#if defined(HAVE_FREERTOS_THREADS)

#include "ittia/os/os_error.h"
#include "os/freertos/ittia_freertos.h"

#include "ittia/os/os_wait_time.h"
#include "os_utils.h"

#include "task.h"

#include <time.h>

#ifdef configTICK_RATE_HZ
// Use configTICK_RATE_HZ directly when available.
#define OS_TICK_HZ configTICK_RATE_HZ
#else
// Fall back on less precise portTICK_PERIOD_MS.
#define OS_TICK_HZ (1000 / portTICK_PERIOD_MS)
#endif

// Return milliseconds elapsed since an arbitrary point in time, with wrap around on overflow.
DBDLL_API os_wait_time_t
os_current_time(void)
{
	// Get current tick, with overflow
	TimeOut_t now;
	vTaskSetTimeOutState(&now);
	uint64_t ticks = now.xOverflowCount;
	ticks <<= 32;
	ticks |= now.xTimeOnEntering;

	// Convert from ticks to os_wait_time_t, discarding the most significant bytes.
    return SCALE_TIME( ticks, OS_TICK_HZ, OS_WAIT_TIME_PREC );
}

// Return microseconds elapsed since since epoch 1970-01-01T00:00:00Z.
DBDLL_API void
os_day_time(os_day_time_t * current_time)
{
    static os_day_time_t base_time = 0;

	// Get current tick, with overflow, called from an RTOS thread
	TimeOut_t now;
	vTaskSetTimeOutState(&now);
	uint64_t ticks = now.xOverflowCount;
	ticks <<= 32;
	ticks |= now.xTimeOnEntering;

    if (base_time == 0) {
        // Initialize base timestamp from time() function on first use
    	time_t now_time = time(NULL);
    	// Fall back on epoch if time() fails
        base_time = now_time != (time_t)-1 ? now_time : 0;
        base_time = SCALE_TIME(base_time, 1, OS_DAY_TIME_PREC);
        base_time -= SCALE_TIME(ticks, OS_TICK_HZ, OS_DAY_TIME_PREC);
    }

    *current_time = base_time + SCALE_TIME( ticks, OS_TICK_HZ, OS_DAY_TIME_PREC );
}

DBDLL_API void
os_sleep(os_wait_time_t time)
{
    vTaskDelay(SCALE_TIME( time, OS_WAIT_TIME_PREC, OS_TICK_HZ ));
}

DBDLL_API void
os_cpu_yield(void)
{
    taskYIELD();
}

#endif /* HAVE_FREERTOS_THREADS */
