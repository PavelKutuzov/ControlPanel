/**
  * @file      app.h
  *
  * @brief     Application
  *
  * @date      2023-01-20

  */

/** \addtogroup app
*  @{
*/

#ifndef __APP_H_
#define __APP_H_

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * PUBLIC FUNCTION PROTOTYPES
 ******************************************************************************/

void app_entry_point(void);
void TIM3_IRQHandler(void);
void HardFault_Handler(void);


/******************************************************************************
 * END OF HEADER'S CODE
 ******************************************************************************/
#ifdef __cplusplus
}
#endif

#endif // __APP_H_

/** @}*/