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



// #define dprintf(...) if (soft_uart_debug_switch) {\
// 						if (tx_initialized){\
// 							osf_mtx_get(&(dprintf_mutex),OSF_WAIT_FOREVER);\
// 							printf(__VA_ARGS__);\
// 							osf_mtx_put(&(dprintf_mutex)); }\
// 						else{\
// 							sprintf(__deb_str__, __VA_ARGS__);\
// 							debug_uart_send(__deb_str__);}}

// #define dprintf_pretty(...) if (soft_uart_debug_switch) {\
// 								if (tx_initialized){\
// 									osf_mtx_get(&(dprintf_mutex),OSF_WAIT_FOREVER);\
// 									printf_pretty(__VA_ARGS__);\
// 									osf_mtx_put(&(dprintf_mutex)); }\
// 								else{\
// 									__deb_pos__ = sprintf(__deb_str__, __VA_ARGS__);\
// 									sprintf(__deb_str__+__deb_pos__, "\r\n");\
// 									debug_uart_send(__deb_str__);}}
								

// #define dprintf_dump(arr, arr_len, bytes_in_line)       do { \
//                                                             int i; \
//                                                             for (i = 0; i < (arr_len); i++) { \
//                                                                 if (isalnum((arr)[i])) \
//                                                                     printf(" %c ", (arr)[i]); \
//                                                                 else \
//                                                                     printf("%02X ", (arr)[i]); \
//                                                                 if ((i+1)%bytes_in_line == 0) { \
//                                                                     printf("\r\n"); \
//                                                                 } \
//                                                             } \
//                                                             printf("\r\n"); \
//                                                         } while(0);

// // #endif // !EBOD_FIRMWARE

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