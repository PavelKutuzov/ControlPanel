/**
  * @file      cli.c
  *
  * @brief     Some module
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

/******************************************************************************
 * INCLUDES
 ******************************************************************************/

#include "cli.h"
#include "printf.h"
#include "string.h"
#include "FreeRTOS.h"
#include "task.h"
#include "circ_buffer.h"
#include "general_types.h"
#include "general_macros.h"
#include "cli_cmd.h"



/******************************************************************************
 * DEFINES
 ******************************************************************************/

#define CLI_CMD_INPUT_BUFFER_SIZE                           CLI_QTY_INPUT_SYMBOL_MAX
#define CLI_CMD_MAX_ARG                                     (32U)
#define CLI_DEPTH_QUEUE                                     (3U)

// ESC sequences
#define CLI_ESC_SEQUENCE_CR                                 '\r'


// Error messages
#define CLI_LONG_STRING_ERR                                 "Line too long"
#define CLI_TOO_MANY_ARG_ERR                                "Too many arg"

/*
** Key value for multiple characters key, composed of three chars
** e.g. {0x1B, 0x5B, 0x41} represents up key.
*/
#define CLI_KEY_VALUE_COMBINE_1ST_CHAR                  (0x1BU)
#define CLI_KEY_VALUE_COMBINE_2ND_CHAR                  (0x5BU)
#define CLI_KEY_VALUE_COMBINE_UP                        (0x41U)
#define CLI_KEY_VALUE_COMBINE_DOWN                      (0x42U)
#define CLI_KEY_VALUE_COMBINE_RIGHT	                    (0x43U)
#define CLI_KEY_VALUE_COMBINE_LEFT                      (0x44U)
#define CLI_KEY_VALUE_SINGLE_BACKSPACE                  (0x08U)
#define CLI_ASSCI_PRINT_CHAR_CODE_BEGIN                 (0x20U)
#define CLI_ASSCI_PRINT_CHAR_CODE_END                   (0x7EU)

#define CLI_PUT_COMBINE_KEY(char_3rd) \
        do \
        { \
            _putchar(CLI_KEY_VALUE_COMBINE_1ST_CHAR); \
            _putchar(CLI_KEY_VALUE_COMBINE_2ND_CHAR); \
            _putchar(char_3rd); \
        } \
        while (0)

#define CLI_CLEAR_CHAR(count) \
    do \
    { \
        while ((count) > 0) \
        { \
            _putchar('\b');	\
		    _putchar(' ');  \
		    _putchar('\b'); \
                       \
            (count)--; \
        } \
    } while(0)



/******************************************************************************
 * PRIVATE TYPES
 ******************************************************************************/

typedef struct
{
    bool b_initialized;
    bool b_echo_en;
} CLI_config_t;

typedef struct
{
    char buf[CLI_CMD_INPUT_BUFFER_SIZE];
    uint16_t buf_pos;
    uint16_t cursor_pos;
    bool isStringEnter;
} CLI_console_state_t;

typedef struct
{
    char* p_cmd;
    char* p_args[CLI_CMD_MAX_ARG];
    uint8_t num_arg;
} CLI_arg_t;

typedef enum
{
    CLI_WAIT_KEY_VALUE_IDLE             = 0U,
    CLI_WAIT_KEY_VALUE_COMBINE_2ST_CHAR = 1U,
    CLI_WAIT_KEY_VALUE_COMBINE_3ST_CHAR = 2U,
} CLI_combine_key_fsm_t;

typedef struct
{
    char* p_buffer[CLI_DEPTH_QUEUE];
    uint8_t push_pos;
    uint8_t pop_pos;
    uint8_t last_dir;
    bool isFetchCmd;
} CLI_queue_last_cmd_t;


/******************************************************************************
 * PRIVATE DATA
 ******************************************************************************/

static CLI_config_t CLI_Config;
static CLI_console_state_t CLI_console;
static CLI_arg_t CLI_arg;
static stCIRCBUF CLI_circ_buff_hdl;
static uint8_t CLI_cicr_buffer[CLI_INPUT_CIRC_BUFFER_SIZE_BYTES];
static CLI_combine_key_fsm_t CLI_rxchar_fsm_state = CLI_WAIT_KEY_VALUE_IDLE;
static char CLI_buffer_queue_last_cmd[CLI_DEPTH_QUEUE][CLI_QTY_INPUT_SYMBOL_MAX];
static CLI_queue_last_cmd_t CLI_queue_last_cmd;



/******************************************************************************
 * PUBLIC DATA
 ******************************************************************************/

// None.



/******************************************************************************
 * EXTERNAL DATA
 ******************************************************************************/

// None.



/******************************************************************************
 * EXTERNAL FUNCTION PROTOTYPES
 ******************************************************************************/

// None.



/******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 ******************************************************************************/
static bool CLI_GetInputString(void);
static bool CLI_ParsingArg(void);
static void CLI_FetchLastCMD(const uint8_t direction);



/******************************************************************************
 * PRIVATE FUNCTIONS
 ******************************************************************************/

static bool CLI_GetInputString(void)
{
    bool result = false;
    char ch = 0;
    uint16_t index = 0U;

    if (true == CLI_Config.b_initialized)
    {
        if (CIRCBUF_NO_ERR == CIRCBUF_GetData(&ch, &CLI_circ_buff_hdl))
        {
            if (true == CLI_Config.b_echo_en)
            {
                switch (CLI_rxchar_fsm_state)
                {
                    case CLI_WAIT_KEY_VALUE_IDLE:
                        if (CLI_KEY_VALUE_SINGLE_BACKSPACE == ch)
                        {
                            if (CLI_console.cursor_pos != 0U)
                            {
                                _putchar('\b');
                                CLI_console.cursor_pos--;

                                /*
                                    ** Screen: 012345678
                                    **            -
                                    ** Memory: 012345678
                                    **             -
                                */

                                for (uint16_t i = CLI_console.cursor_pos + 1U; i < CLI_console.buf_pos; i++)
                                {
                                    printf("%c", CLI_console.buf[i]);
                                }

                                /*
                                    ** Screen: 012456788
                                    **                 -
                                    ** Memory: 012345678
                                    **             -
                                */

                                _putchar(' ');

                                /*
                                    ** Screen: 01245678
                                    **                  -
                                    ** Memory: 012345678
                                    **             -
                                */

                                for (uint16_t i = 0; i < (CLI_console.buf_pos - CLI_console.cursor_pos); i++)
                                {
                                    _putchar('\b');
                                }


                                /*
                                    ** Screen: 01245678
                                    **            -
                                    ** Memory: 012345678
                                    **             -
                                */

                                memcpy(&CLI_console.buf[CLI_console.cursor_pos],
                                       &CLI_console.buf[CLI_console.cursor_pos + 1U],
                                       CLI_console.buf_pos - CLI_console.cursor_pos - 1U);

                                CLI_console.buf_pos--;
                                CLI_console.buf[CLI_console.buf_pos] = '\0';

                                /*
                                    ** Screen: 01245678
                                    **            -
                                    ** Memory: 01245678
                                    **            -
                                */
                            }
                        }
                        else if (CLI_KEY_VALUE_COMBINE_1ST_CHAR == ch)
                        {
                            CLI_rxchar_fsm_state = CLI_WAIT_KEY_VALUE_COMBINE_2ST_CHAR;
                        }
                        else
                        {
                            if (CLI_console.buf_pos < (CLI_QTY_INPUT_SYMBOL_MAX - 1U))
                            {
                                if ((CLI_ESC_SEQUENCE_CR == ch) && (0U == CLI_console.buf_pos))
                                {
                                    printf("\r\n%s", CLI_PROMT_STRING);
                                }
                                else if (CLI_ESC_SEQUENCE_CR == ch)
                                {
                                    CLI_console.buf[CLI_console.buf_pos] = '\0';
                                    CLI_console.isStringEnter = true;
                                    printf("\r\n");

                                    if (false == CLI_queue_last_cmd.isFetchCmd)
                                    {
                                        // Store cmd string

                                        if (CLI_queue_last_cmd.push_pos < (CLI_DEPTH_QUEUE - 1U))
                                        {
                                            CLI_queue_last_cmd.push_pos++;
                                        }
                                        else
                                        {
                                            CLI_queue_last_cmd.push_pos = 0U;
                                        }

                                        memcpy(CLI_queue_last_cmd.p_buffer[CLI_queue_last_cmd.push_pos], CLI_console.buf, CLI_console.buf_pos);
                                    }
                                    else
                                    {
                                        CLI_queue_last_cmd.isFetchCmd = false;
                                    }

                                    CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.push_pos;

                                    result = true;
                                }
                                // ASCII code beyond 32-126 is controlled char
                                else if ((ch >= CLI_ASSCI_PRINT_CHAR_CODE_BEGIN) || (ch <= CLI_ASSCI_PRINT_CHAR_CODE_END))
                                {
                                    _putchar(ch);
                                    index = CLI_console.cursor_pos;

                                    while (index != CLI_console.buf_pos)
                                    {
                                        _putchar(CLI_console.buf[index]);
                                        index++;
                                    }

                                    while (CLI_console.cursor_pos < index)
                                    {
                                        _putchar('\b');
                                        CLI_console.buf[index] = CLI_console.buf[index - 1U];
                                        index--;
                                    }

                                    CLI_console.buf[CLI_console.cursor_pos++] = ch;
                                    CLI_console.buf_pos++;
                                }
                                else
                                {
                                    // Do nothing
                                }
                            }
                            else
                            {
                                printf(CLI_LONG_STRING_ERR);
                                CLI_console.buf_pos = 0U;
                                CLI_console.cursor_pos = 0U;;
                            }
                        }
                        break;

                    case CLI_WAIT_KEY_VALUE_COMBINE_2ST_CHAR:

                        if (CLI_KEY_VALUE_COMBINE_2ND_CHAR == ch)
                        {
                            CLI_rxchar_fsm_state = CLI_WAIT_KEY_VALUE_COMBINE_3ST_CHAR;
                        }
                        break;

                    case CLI_WAIT_KEY_VALUE_COMBINE_3ST_CHAR:
                        if (CLI_KEY_VALUE_COMBINE_UP == ch)
                        {
                            CLI_FetchLastCMD(CLI_KEY_VALUE_COMBINE_UP);
                        }
                        else if (CLI_KEY_VALUE_COMBINE_DOWN == ch)
                        {
                            CLI_FetchLastCMD(CLI_KEY_VALUE_COMBINE_DOWN);
                        }
                        else if (CLI_KEY_VALUE_COMBINE_LEFT == ch)
                        {
                            if (CLI_console.cursor_pos > 0U)
                            {
                                // Adjust Screen
                                CLI_PUT_COMBINE_KEY(CLI_KEY_VALUE_COMBINE_LEFT);

                                // Adjust memory
                                CLI_console.cursor_pos--;
                            }
                        }
                        else if (CLI_KEY_VALUE_COMBINE_RIGHT == ch)
                        {
                            if (CLI_console.cursor_pos < CLI_console.buf_pos)
                            {
                                // Adjust Screen
                                CLI_PUT_COMBINE_KEY(CLI_KEY_VALUE_COMBINE_RIGHT);

                                // Adjust memory
                                CLI_console.cursor_pos++;
                            }
                        }

                        CLI_rxchar_fsm_state = CLI_WAIT_KEY_VALUE_IDLE;

                        break;

                    default:
                        break;
                }
            }
        }
        else
        {
            // TODO
        }
    }
    else
    {
        result = RESULT_NOT_OK;
    }

    return result;
}

static bool CLI_ParsingArg(void)
{
    bool retval = false;
    bool b_next_arg = false;

    memset(&CLI_arg, 0U, sizeof(CLI_arg));

    for (uint16_t pos = 0U; pos < CLI_console.buf_pos; pos++)
    {
        if (CLI_console.buf[pos] == ' ')
        {
            CLI_console.buf[pos] = '\0';
            b_next_arg = true;
        }
        else if (NULL == CLI_arg.p_cmd)
        {
            CLI_arg.p_cmd = &CLI_console.buf[pos];
        }
        else if (true == b_next_arg)
        {
            CLI_arg.p_args[CLI_arg.num_arg] = &CLI_console.buf[pos];
            CLI_arg.num_arg++;

            if (CLI_arg.num_arg > CLI_CMD_MAX_ARG)
            {
                printf("%s, max qty args is %d\r\n", CLI_TOO_MANY_ARG_ERR, CLI_CMD_MAX_ARG);
                break;
            }

            b_next_arg = false;
        }
        else
        {
            // Do nothing
        }
    }

    CLI_console.isStringEnter = false;
    CLI_console.buf_pos = 0U;
    CLI_console.cursor_pos = 0U;

    if ((NULL != CLI_arg.p_cmd) && (CLI_arg.num_arg <= CLI_CMD_MAX_ARG))
    {
        retval = true;
    }

    return retval;
}

static void CLI_FetchLastCMD(const uint8_t direction)
{
    char* p_buf = NULL;

    if (CLI_queue_last_cmd.last_dir != direction)
    {
        if (CLI_KEY_VALUE_COMBINE_UP == direction)
        {
            CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos > 0U ? CLI_queue_last_cmd.pop_pos - 1 : (CLI_DEPTH_QUEUE - 1U);
            CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos > 0U ? CLI_queue_last_cmd.pop_pos - 1 : (CLI_DEPTH_QUEUE - 1U);
        }
        else if (CLI_KEY_VALUE_COMBINE_DOWN == direction)
        {
            CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos < (CLI_DEPTH_QUEUE - 1U) ? CLI_queue_last_cmd.pop_pos + 1 : 0U;
            CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos < (CLI_DEPTH_QUEUE - 1U) ? CLI_queue_last_cmd.pop_pos + 1 : 0U;

        }
    }

    p_buf = CLI_queue_last_cmd.p_buffer[CLI_queue_last_cmd.pop_pos];

    if (CLI_KEY_VALUE_COMBINE_UP == direction)
    {
        CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos > 0 ? CLI_queue_last_cmd.pop_pos - 1 : (CLI_DEPTH_QUEUE - 1U);
        CLI_queue_last_cmd.last_dir = CLI_KEY_VALUE_COMBINE_UP;
    }
    else if (CLI_KEY_VALUE_COMBINE_DOWN == direction)
    {
        CLI_queue_last_cmd.pop_pos = CLI_queue_last_cmd.pop_pos < (CLI_DEPTH_QUEUE - 1U) ? CLI_queue_last_cmd.pop_pos + 1 : 0;
        CLI_queue_last_cmd.last_dir = CLI_KEY_VALUE_COMBINE_DOWN;
    }
    else
    {
        // Do nothing
    }

    for (uint16_t i = 0; i < CLI_QTY_INPUT_SYMBOL_MAX; i++)
    {
        if (('\0' == p_buf[i]) && (0 == i))
        {
            break;
        }
        else if ('\0' == p_buf[i])
        {
            CLI_CLEAR_CHAR(CLI_console.cursor_pos);
            memcpy(CLI_console.buf, p_buf, i + 1U);

            for (uint16_t j = 0; j < i; j++)
            {
                _putchar(p_buf[j]);
            }

            CLI_console.cursor_pos = i;
            CLI_console.buf_pos = i;
            CLI_queue_last_cmd.isFetchCmd = true;
            break;
        }
        else
        {
            // Do nothing
        }
    }
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 ******************************************************************************/
void CLI_Init(void)
{
    if (false == CLI_Config.b_initialized)
    {
        CLI_console.buf_pos = 0U;
        CLI_console.cursor_pos = 0U;
        memset(CLI_console.buf, 0, sizeof(CLI_console.buf));
	    CIRCBUF_Init(&CLI_circ_buff_hdl, CLI_cicr_buffer, CLI_INPUT_CIRC_BUFFER_SIZE_BYTES);
        printf("\r\n%s", CLI_PROMT_STRING);
        CLI_Config.b_echo_en = true;

        for (uint8_t i = 0; i < CLI_DEPTH_QUEUE; i++)
        {
            CLI_queue_last_cmd.p_buffer[i] = CLI_buffer_queue_last_cmd[i];
            memset(CLI_queue_last_cmd.p_buffer[i], 0U, CLI_QTY_INPUT_SYMBOL_MAX);
        }

        CLI_queue_last_cmd.isFetchCmd = false;
        CLI_queue_last_cmd.pop_pos = 0;
        CLI_queue_last_cmd.push_pos = 0;
        CLI_Config.b_initialized = true;
    }
}

void CLI_PollService(void)
{
    // Get cmd
    if(true == CLI_GetInputString())
    {
        // Arg extract
        if (true == CLI_ParsingArg())
        {
            // Execute command
            if (RESULT_OK != CLICMD_MatchCMD(CLI_arg.p_cmd,
                                             &CLI_arg.p_args,
                                             CLI_arg.num_arg,
                                             &CLI_circ_buff_hdl))
            {
                // TODO
            }

            printf("\r\n\r\n%s", CLI_PROMT_STRING);
        }
    }
}

void CLI_task_main(void *pvParameters)
{
    CLI_Init();

    while (true)
    {
        CLI_PollService();

        vTaskDelay(CLI_TASK_DELAY_MS / portTICK_RATE_MS);
    }
}

void USART3_IRQHandler(void)
{
	uint8_t rx_data = 0U;

	if (SET == USART_GetFlagStatus(USART3, USART_FLAG_RXNE))
	{
		rx_data = (uint8_t)USART_ReceiveData(USART3);
		CIRCBUF_PutData(&rx_data, &CLI_circ_buff_hdl);
	}
}



/******************************************************************************
 * END OF SOURCE'S CODE
 ******************************************************************************/
/** @}*/