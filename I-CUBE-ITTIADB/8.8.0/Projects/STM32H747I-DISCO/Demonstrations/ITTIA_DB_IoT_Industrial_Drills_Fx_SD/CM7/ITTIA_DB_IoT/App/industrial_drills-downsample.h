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
/*  http://www.ittia.com                                                  */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

/** @file industrial_drills-downsample.h
 */

#ifndef INDUSTRIAL_DRILLS_DOWNSAMPLE_H
#define INDUSTRIAL_DRILLS_DOWNSAMPLE_H

/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>

struct downsample_t
{
    db_stream_graph_t graph;
};

/* Fields of the `downsample` real-time materialized view */
enum {
    kDownsampleSpindleId,     // uint32
    kDownsampleSampleTime,    // timestamp
    kDownsampleTemperatureC,  // float32
    kDownsamplePressure_kPa   // float32
};

int init_downsample(struct downsample_t * state, db_stream_environment_t stream_env, db_t db_conn);

void destroy_downsample(struct downsample_t * state);

#endif // INDUSTRIAL_DRILLS_DOWNSAMPLE_H
