/**
 * @file      app.c
 *
 * @brief     Application
 *
 * @date      2023-01-20
 *
 *
 */

/** \addtogroup app
 *  @{
 */

/******************************************************************************
 * INCLUDES
 ******************************************************************************/

#include "app.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "bsp.h"
#include "encoder_drv.h"
#include "buttons_drv.h"
#include "control_drv.h"
#include "stm32f10x.h"
#include "string.h"
#include "circ_buffer.h"
#include "FreeRTOS.h"
#include "task.h"
#include "manager.h"
#include "debug_print.h"
#include "cli.h"
#include "eeprom_emulation.h"



/******************************************************************************
 * DEFINES
 ******************************************************************************/

/******************************************************************************
 * PRIVATE TYPES
 ******************************************************************************/

/******************************************************************************
 * PRIVATE DATA
 ******************************************************************************/

/******************************************************************************
 * PUBLIC DATA
 ******************************************************************************/

/******************************************************************************
 * EXTERNAL DATA
 ******************************************************************************/

/******************************************************************************
 * EXTERNAL FUNCTION PROTOTYPES
 ******************************************************************************/

/******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 ******************************************************************************/

/******************************************************************************
 * PRIVATE FUNCTIONS
 ******************************************************************************/

/******************************************************************************
 * PUBLIC FUNCTIONS
 ******************************************************************************/
/**
 * @brief Application entry point
 *
 * @warning no exit from this function!
 *
 */
uint32_t addr = 0;
uint8_t data[20] = {"data reacor test aa"};
void app_entry_point(void)
{
    bsp_init();
    EMEEP_Init();

    xTaskCreate(MGMT_task_main,
                MGMT_TASK_NAME,
                MGMT_TASK_STACK_SIZE,
                NULL,
                MGMT_TASK_PRIORITY,
                NULL);

    xTaskCreate(CLI_task_main,
                CLI_TASK_NAME,
                CLI_THREAD_CFG_STACK_DEPTH,
                NULL,
                CLI_THREAD_CFG_PRIORITY,
                NULL);

    /* Start scheduler */
    vTaskStartScheduler();

    for (;;)
    {

    }
}

/**
 * @brief IRQ of TIM3
 *
 */
void TIM3_IRQHandler(void)
{
    encoder_calculate_rotations();
    TIM_ClearFlag(TIM3, TIM_FLAG_Update);
}

void HardFault_Handler(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    USART_InitTypeDef USART_InitStruct;
    USART_InitStruct.USART_BaudRate            = 31250;
    USART_InitStruct.USART_WordLength          = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits            = USART_StopBits_1;
    USART_InitStruct.USART_Parity              = USART_Parity_No;
    USART_InitStruct.USART_Mode                = USART_Mode_Tx;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &USART_InitStruct);
    USART_Cmd(USART1, ENABLE);

    char msg[] = {"Hard Fault\n\r"};

    while (true)
    {
        USART_SendData(USART1, 0xf0);
        while (RESET == USART_GetFlagStatus(USART1, USART_FLAG_TXE))
            ;
        for (uint16_t i = 0; i < strlen(msg); i++)
        {
            USART_SendData(USART1, msg[i]);
            while (RESET == USART_GetFlagStatus(USART1, USART_FLAG_TXE))
                ;
        }
        USART_SendData(USART1, 0xf7);

        for (uint32_t i = 0; i < 0xfffff; i++)
            ;
    }
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName )
{

    while(1)
    {
        USART_SendData(USART1, 0xf0);
        while (RESET == USART_GetFlagStatus(USART1, USART_FLAG_TXE));
    }

    (void) xTask;
    (void) pcTaskName;
}


void _putchar(char character)
{
    while (RESET == USART_GetFlagStatus(USART3, USART_FLAG_TXE));
    USART_SendData(USART3, character);
}

/******************************************************************************
 * END OF SOURCE'S CODE
 ******************************************************************************/
/** @}*/