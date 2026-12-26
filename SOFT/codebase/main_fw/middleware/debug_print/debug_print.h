/**
  * @file      debug_print.h
  *
  * @brief     Module
  *
  * @date      2022-12-21
  *
  */

/** \addtogroup module
*  @{
*/

#ifndef __DEBUG_PRINT_H_
#define __DEBUG_PRINT_H_

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * INCLUDES
 ******************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>
#include "printf.h"
#include "time_app.h"



/******************************************************************************
 * DEFINES
 ******************************************************************************/

typedef enum
{
    DBG_CRIT      = 0U,
    DBG_ERR       = 1U,
    DBG_WARN      = 2U,
    DBG_INFO      = 3U,
    DBG_DEBUG     = 4U,
    DBG_QTY_LEVEL = 5U
} DBG_level_t;

extern DBG_level_t DBG_current_debug_level;

#define printf_pretty(...) 	{TIME_struct_t times = TIME_GetTime();\
                             printf("[%s; %u:%02u:%02u:%02u.%u]: ", __PRETTY_FUNCTION__, times.days, times.h, times.m, times.s, times.ms % 1000);\
                             printf(__VA_ARGS__);\
                             printf("\n\r");}

#define DBG_MSG(verbose_lv, fmt, ...) {if (DBG_current_debug_level >= verbose_lv) { printf_pretty(fmt, ##__VA_ARGS__);}}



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

void DBG_SetDebugLevel(const DBG_level_t level);



/******************************************************************************
 * END OF HEADER'S CODE
 ******************************************************************************/
#ifdef __cplusplus
}
#endif

#endif // __DEBUG_PRINT_H_

/** @}*/