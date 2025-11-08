[#ftl]
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_I-CUBE-ITTIADB.c
  * @author  ITTIA L.L.C.
  * @brief   ITTIA DB application implementation file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2005-2023 by ITTIA L.L.C. All rights reserved.
  *
  * This software is copyrighted by and is the sole property of ITTIA
  * L.L.C.  All rights, title, ownership, or other interests in the
  * software remain the property of ITTIA L.L.C.  This software may only
  * be used in accordance with the corresponding license agreement.  Any
  * unauthorized use, duplication, transmission, distribution, or
  * disclosure of this software is expressly forbidden.
  *
  * This Copyright notice may not be removed or modified without prior
  * written consent of ITTIA L.L.C.
  *
  * ITTIA L.L.C. reserves the right to modify this software without
  * notice.
  *
  * info@ittia.com
  * http://www.ittia.com
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "app_ittia.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

  /**
  * @brief  MX_ITTIA_Init
  * @param  None
  * @retval None
  */
void MX_ITTIA_Init(void)
{
  /* USER CODE BEGIN  Before_Kernel_Start */

  /* USER CODE END  Before_Kernel_Start */

  db_init_ex(DB_API_VER, NULL);

  /* USER CODE BEGIN  Kernel_Start_Error */

  /* USER CODE END  Kernel_Start_Error */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
