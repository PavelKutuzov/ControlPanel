/**
  * @file      cli_cfg.h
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

#ifndef __CLI_CFG_H_
#define __CLI_CFG_H_

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * INCLUDES
 ******************************************************************************/

// None.



/******************************************************************************
 * DEFINES
 ******************************************************************************/

#define CLI_THREAD_CFG_STACK_DEPTH                                         (256U)
#define CLI_TASK_NAME                                                      ("CLI_THREAD")
#define CLI_THREAD_CFG_PARAMETERS                                          (NULL)
#define CLI_THREAD_CFG_PRIORITY                                            (1U)
#define CLI_TASK_DELAY_MS                                                  (10U)
#define CLI_QTY_INPUT_SYMBOL_MAX                                           (100U)
#define CLI_INPUT_CIRC_BUFFER_SIZE_BYTES                                   (512U)
#define CLI_PROMT_STRING                                                   "panel:>"



/******************************************************************************
 * PUBLIC TYPES
 ******************************************************************************/

// None.



/******************************************************************************
 * INLINE FUNCTIONS
 ******************************************************************************/

// None.



/******************************************************************************
 * PUBLIC FUNCTION PROTOTYPES
 ******************************************************************************/

// None.



/******************************************************************************
 * END OF HEADER'S CODE
 ******************************************************************************/
#ifdef __cplusplus
}
#endif

#endif // __CLI_CFG_H_

/** @}*/