[#ftl]
/* USER CODE BEGIN Header */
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
/* USER CODE END Header */

#include "ittia/os/os_crypto.h"

[#list SWIPdatas as SWIP]
    [#if SWIP.defines??]
        [#list SWIP.defines as definition]
            [#if definition.name?contains("DB_HARDWARE_CRYPTO")]
                [#assign DB_HARDWARE_CRYPTO = definition.value]
            [/#if]
        [/#list]
    [/#if]
[/#list]

[#if DB_HARDWARE_CRYPTO == "true"]

#include "${FamilyName?lower_case}xx_hal.h"
#include "${FamilyName?lower_case}xx_hal_cryp.h"

#define RIJNDAEL_BLOCK_SIZE     16
#define TIMEOUT_VALUE           0xFFF

void * os_hardware_aes_init(const void * cipher_data, size_t cipher_data_size)
{
    if (cipher_data == NULL || cipher_data_size != sizeof(CRYP_HandleTypeDef)) {
        return NULL;
    }

    CRYP_HandleTypeDef * hcryp = (CRYP_HandleTypeDef *) cipher_data;

    CRYP_ConfigTypeDef Conf;
    HAL_StatusTypeDef status;

    /* Get the Secure AES parameters */
    status = HAL_CRYP_GetConfig(hcryp, &Conf);
    if (status != HAL_OK) {
        return NULL;
    }

    /* Set required CRYP parameters. */
    Conf.DataType   = CRYP_NO_SWAP;
    Conf.Algorithm  = CRYP_AES_ECB;
    Conf.DataWidthUnit = CRYP_DATAWIDTHUNIT_WORD;

    /* Set the CRYP Configuration */
    status = HAL_CRYP_SetConfig(hcryp, &Conf);
    if (status != HAL_OK) {
        return NULL;
    }

    return (void*)cipher_data;
}

dbstatus_t os_hardware_aes_encrypt_block(void * data, uint32_t ctr[4], uint32_t ev[4])
{
    CRYP_HandleTypeDef * hcryp = (CRYP_HandleTypeDef *) data;

    /* Encrypt one block of data. */
    if (HAL_CRYP_Encrypt(
            hcryp,
            ctr,
            RIJNDAEL_BLOCK_SIZE / sizeof(uint32_t),
            ev,
            TIMEOUT_VALUE)
        != HAL_OK)
    {
        return DB_EOSERROR;
    }

    return DB_NOERROR;
}

[#else]

void * os_hardware_aes_init(const void * cipher_data, size_t cipher_data_size)
{
    return NULL;
}

dbstatus_t os_hardware_aes_encrypt_block(void * data, uint32_t ctr[4], uint32_t ev[4])
{
    return DB_ENOTIMPL;
}

[/#if]

