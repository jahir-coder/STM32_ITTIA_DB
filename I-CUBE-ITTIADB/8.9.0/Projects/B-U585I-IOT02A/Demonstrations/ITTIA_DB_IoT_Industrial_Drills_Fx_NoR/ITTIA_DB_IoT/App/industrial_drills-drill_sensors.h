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

/** @file industrial_drills-drill_sensors.h
 */

#ifndef INDUSTRIAL_DRILLS_DRILL_SENSORS_H
#define INDUSTRIAL_DRILLS_DRILL_SENSORS_H

/* ITTIA DB stream processing */
#include <ittia/db/db_stream.h>

/* Fields of the `drill_sensors` real-time stream */
enum {
    kSpindleId,     // uint32
    kStartTime,     // timestamp
    kEndTime,       // timestamp
    kTemperatureC,  // float32
    kPressure_kPa   // float32
};

struct drill_sensors_t
{
    db_stream_graph_t graph;
    db_stream_node_t input_node;
};

int init_drill_sensors(struct drill_sensors_t * state, db_stream_environment_t stream_env);

void destroy_drill_sensors(struct drill_sensors_t * state);

#endif // INDUSTRIAL_DRILLS_DRILL_SENSORS_H
