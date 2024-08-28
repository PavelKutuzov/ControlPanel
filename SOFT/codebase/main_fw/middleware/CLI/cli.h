/**
  * @file      cli.h
  *
  * @brief     Module
  *
  * @date      2022-12-21
  *
  * @par
  * Copyright (C), 2022, YADRO Development Center, LLC («YADRO»).
  * All Rights Reserved.
  *
  * This software contains the intellectual property of YADRO
  * or is licensed to YADRO from third parties. Use of this
  * software and the intellectual property contained therein is expressly
  * limited to the terms and conditions of the License Agreement under which
  * it is provided by YADRO.
  *
  */

/** \addtogroup module
*  @{
*/

#ifndef __CLI_H_
#define __CLI_H_

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * INCLUDES
 ******************************************************************************/

#include "cli_cfg.h"
#include "general_types.h"
#include "general_macros.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>



/******************************************************************************
 * DEFINES
 ******************************************************************************/

// None.



/******************************************************************************
 * PUBLIC TYPES
 ******************************************************************************/

// None.



/******************************************************************************
 * PUBLIC TYPES
 ******************************************************************************/

typedef STD_RESULT (*CLI_GetInputChar_t) (char* const ch);
typedef STD_RESULT (*CLI_PrintChar_t) (const char ch);



/******************************************************************************
 * INLINE FUNCTIONS
 ******************************************************************************/

// None.



/******************************************************************************
 * PUBLIC FUNCTION PROTOTYPES
 ******************************************************************************/
void CLI_Init(void);
void CLI_PollService(void);
void CLI_task_main(void *pvParameters);



/******************************************************************************
 * END OF HEADER'S CODE
 ******************************************************************************/
#ifdef __cplusplus
}
#endif

#endif // __CLI_H_

/** @}*/