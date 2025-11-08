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

#ifndef RANDOM_UINT32_H
#define RANDOM_UINT32_H

#include <inttypes.h>

static uint32_t random_uint32_init(uint32_t seed)
{
    return seed + 47594118;
}

static uint32_t random_uint32(uint32_t * state)
{
    const uint32_t A = 23;
    const uint32_t B = 0;
    const uint32_t M = 100000001;

    uint32_t v = *state = (A * (*state) + B) % M;
    return v;
}

#endif // RANDOM_UINT32_H
