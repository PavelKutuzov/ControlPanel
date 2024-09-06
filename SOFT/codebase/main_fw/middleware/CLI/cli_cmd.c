/**
  * @file      cli_cmd.c
  *
  * @brief     Some module
  *
  * @date      2022-12-21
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
#include "stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "circ_buffer.h"
#include "general_types.h"
#include "general_macros.h"
#include "cli_cmd.h"
#include "eeprom_emulation.h"
#include "crc.h"
#include "time_app.h"
#include "control_drv.h"
#include "xmodem_server.h"



/******************************************************************************
 * DEFINES
 ******************************************************************************/

#define CLICMD_UNKNOWN_CMD                                     "Unknown command"
#define CLICMD_UNKNOWN_ERR                                     "Unknown error"
#define CLICMD_INVALID_ARG_ERR                                 "Invalid arguments"

#define CLICMD_TEST_EEPROM_ITERATION_QTY                        (1000U)
#define CLICMD_CONFIG_FRAME_SIZE                                sizeof(control_cfg_t)

// #define CLI_CMD_TEST_EEPROM

/******************************************************************************
 * PRIVATE TYPES
 ******************************************************************************/

typedef STD_RESULT (*cli_cmd)(char* args[], uint8_t num_arg);

typedef struct
{
    char* cmd_name;
    char* desc;
    cli_cmd cmd_hndl;
} CLICMD_cmd_struct_t;

typedef union
{
    uint8_t CLICMD_FrameCFG[CLICMD_CONFIG_FRAME_SIZE];
} clicmd_shared_buffer_t;

#define CLICMD_SHARED_BUFFER_SIZE            (sizeof(clicmd_shared_buffer_t))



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
static STD_RESULT CLICMD_version(char* args[], uint8_t num_arg);
static STD_RESULT CLICMD_help(char* args[], uint8_t num_arg);
#if CLI_CMD_TEST_EEPROM
static STD_RESULT CLICMD_TestEEPROMEmulation(char* args[], uint8_t num_arg);
#endif
static STD_RESULT CLICMD_ConfigPanel(char* args[], uint8_t num_arg);
static STD_RESULT CLICMD_UplConfigProcess(void);



/******************************************************************************
 * PRIVATE DATA
 ******************************************************************************/

static CLICMD_cmd_struct_t CLICMD_CmdTable[] = {
    {"help",    "Call help",                 CLICMD_help},
    {"version", "Get firmware version",      CLICMD_version},
#if CLI_CMD_TEST_EEPROM
    {"test_eeprom", "Test eeprom emulation", CLICMD_TestEEPROMEmulation},
#endif
    {"cfg",         "Config panel",          CLICMD_ConfigPanel},
    {0, 0, 0}
};

static stCIRCBUF* CLICMD_pInputbuf;
static struct xmodem_server upl_cfg_srvc_xdm;
static uint8_t upl_cfg_srvc_xmodem_resp[XMODEM_MAX_PACKET_SIZE];

static uint8_t CLICMD_SharedBuffer[CLICMD_SHARED_BUFFER_SIZE];
static void CLICMD_UplConfigServiceTXByte(struct xmodem_server *xdm,
                                          uint8_t byte,
                                          void *cb_data);
static STD_RESULT CLICMD_UplCfgInit(void);



/******************************************************************************
 * PRIVATE FUNCTIONS
 ******************************************************************************/
static void CLICMD_UplConfigServiceTXByte(struct xmodem_server *xdm,
                                          uint8_t byte,
                                          void *cb_data)
{
    _putchar(byte);
}

static STD_RESULT CLICMD_UplCfgInit(void)
{
	STD_RESULT retval = RESULT_OK;

	xmodem_server_init(&upl_cfg_srvc_xdm, CLICMD_UplConfigServiceTXByte, NULL);

	return retval;
}

static STD_RESULT CLICMD_UplConfigProcess(void)
{
	STD_RESULT retval = RESULT_OK;
    uint16_t qty_store_bytes = 0;
    TIME_struct_t time;

    while (false == xmodem_server_is_done(&upl_cfg_srvc_xdm))
    {
        uint32_t block_nr = 0U;
        int rx_data_len   = 0;
        uint8_t rx_byte   = 0U;

        if (0 != CIRCBUF_GetNumberOfItems(CLICMD_pInputbuf))
        {
            CIRCBUF_GetData(&rx_byte, CLICMD_pInputbuf);
            xmodem_server_rx_byte(&upl_cfg_srvc_xdm, rx_byte);
        }

        time = TIME_GetTime();
        rx_data_len = xmodem_server_process(&upl_cfg_srvc_xdm,
                                            upl_cfg_srvc_xmodem_resp,
                                            &block_nr,
                                            time.ms);

        if (rx_data_len > 0)
        {
            if ((qty_store_bytes + rx_data_len) < sizeof(CLICMD_SharedBuffer))
            {
                memcpy(&CLICMD_SharedBuffer[qty_store_bytes], upl_cfg_srvc_xdm.packet_data, rx_data_len);
                qty_store_bytes += rx_data_len;
            }

            // TODO
            //handle_incoming_packet(upl_cfg_srvc_xmodem_resp, rx_data_len, block_nr);
        }
    }

    if (xmodem_server_get_state(&upl_cfg_srvc_xdm) == XMODEM_STATE_FAILURE)
    {
        // TODO
        //handle_transfer_failure();
        printf("\r\nFAIL, configuration NOT updated because prompt timeout");
        xmodem_server_init(&upl_cfg_srvc_xdm, CLICMD_UplConfigServiceTXByte, NULL);
    }
    else if (xmodem_server_get_state(&upl_cfg_srvc_xdm) == XMODEM_STATE_SUCCESSFUL)
    {
        uint16_t len_payload = 0U;

        len_payload = CLICMD_SharedBuffer[0U] << 8U;
        len_payload |= CLICMD_SharedBuffer[1U];

        if (len_payload == (CTRL_CFG_DATA_SIZE - 4U))
        {
            // Check CRC
            // TODO

            // Write to EEPROM
            if (RESULT_OK == EMEEP_Store(0,
                                         (uint8_t*)&CLICMD_SharedBuffer[2U],
                                         CTRL_CFG_DATA_SIZE))
            {
                control_init();
                printf("Configuration updated\r\n");
            }
            else
            {
                printf("FAIL, configuration NOT updated\r\n");
            }
        }

        memset(CLICMD_SharedBuffer, 0, sizeof(CLICMD_SharedBuffer));
        xmodem_server_init(&upl_cfg_srvc_xdm, CLICMD_UplConfigServiceTXByte, NULL);
    }
    else
    {
        // Do nothing
    }

	return retval;
}



static STD_RESULT CLICMD_help(char* args[], uint8_t num_arg)
{
    STD_RESULT retval = RESULT_OK;
    uint16_t index = 0U;

    // Help aor all commands
    if (0U == num_arg)
    {
        while (CLICMD_CmdTable[index].cmd_name != 0)
        {
            printf("%s: ", CLICMD_CmdTable[index].cmd_name);
            printf("%s\r\n", CLICMD_CmdTable[index].desc);
            index++;
        }
    }
    // Help for specifed command
    else if (1U == num_arg)
    {
        while (CLICMD_CmdTable[index].cmd_name != 0)
        {
            if (0 == strcmp(CLICMD_CmdTable[index].cmd_name, args[0]))
            {
                printf("%s: ", CLICMD_CmdTable[index].cmd_name);
                printf("%s\r\n", CLICMD_CmdTable[index].desc);
            }

            index++;
        }
    }
    else
    {
        printf("Please specify only one command or without parameters fow see help for all commands\r\n");
    }

    return retval;
}

static STD_RESULT CLICMD_version(char* args[], uint8_t num_arg)
{
    STD_RESULT retval = RESULT_OK;

    if (num_arg != 0U)
    {
        printf(CLICMD_INVALID_ARG_ERR);
    }
    else
    {
        printf("Version 0.0.1\r\n");
        printf("size control_cfg: %d\r\n", sizeof(control_cfg_t));
    }

    return retval;
}

#if CLI_CMD_TEST_EEPROM
uint8_t test_frame[628];
uint8_t test_frame_read_back[628];
// Need config eeprom in eeprom_emulation_cfg.h !!!
static STD_RESULT CLICMD_TestEEPROMEmulation(char* args[], uint8_t num_arg)
{
    STD_RESULT retval = RESULT_OK;
    uint16_t qty_interations = 0U;
    char* temp;

    if (num_arg != 0U)
    {
        qty_interations = (uint16_t)strtoul(args[0], temp, 10);

        if (*temp != '\0')
        {
            printf(CLICMD_INVALID_ARG_ERR);
        }
        else if (qty_interations > CLICMD_TEST_EEPROM_ITERATION_QTY)
        {
            printf("The number of test iterations cannot be greater %d\r\n", CLICMD_TEST_EEPROM_ITERATION_QTY);
            printf(CLICMD_INVALID_ARG_ERR);
            qty_interations = 0U;
        }
        else
        {
            // Do nothing
        }
    }
    else
    {
        qty_interations = CLICMD_TEST_EEPROM_ITERATION_QTY;
    }

    if (0 != qty_interations)
    {
        for (uint32_t i = 0; i < qty_interations; i++)
        {
            memcpy(test_frame, (uint8_t*)0x20000000, 628);

            if (RESULT_OK == EMEEP_Store(0,
                                        (uint8_t*)&test_frame,
                                        sizeof(test_frame)))
            {
                if (RESULT_OK == EMEEP_Load(0,
                                            (uint8_t*)&test_frame_read_back,
                                            sizeof(test_frame_read_back)))
                {
                    if (0 == memcmp((uint8_t*)&test_frame, (uint8_t*)&test_frame_read_back, sizeof(test_frame_read_back)))
                    {
                        printf("Test iteration %d\r", i + 1U);
                    }
                }
            }
            else
            {
                printf("\r\nTest iteration %d: FAIL!!!", i);
                retval = RESULT_OK;
                break;
            }
        }
    }

    return retval;
}
#endif

// > cfg set file
// > cfg ...
static STD_RESULT CLICMD_ConfigPanel(char* args[], uint8_t num_arg)
{
    STD_RESULT retval = RESULT_OK;

    if (num_arg != 0U)
    {
        if (0 == strcmp("set", args[0]))
        {
            if (0 == strcmp("file", args[1]))
            {
                // Receive xmodem packages
                CLICMD_UplCfgInit();
                CLICMD_UplConfigProcess();
            }
            else
            {
                //TODO
            }
        }
    }
    else
    {
        // TODO
        // print all config
    }


    return retval;
}


/******************************************************************************
 * PUBLIC FUNCTIONS
 ******************************************************************************/



STD_RESULT CLICMD_MatchCMD(const char* const p_cmd,
    					   const char* p_args[],
    					   const uint8_t num_arg,
                           stCIRCBUF* p_buf)
{
    STD_RESULT retval = RESULT_NOT_OK;
    bool is_cmd_found = false;
	uint16_t cmd_idx = 0U;

    CLICMD_pInputbuf = p_buf;

	while (NULL != CLICMD_CmdTable[cmd_idx].cmd_name)
    {
        if (0 == strcmp(p_cmd, CLICMD_CmdTable[cmd_idx].cmd_name))
        {
            is_cmd_found = true;

            if (RESULT_OK != CLICMD_CmdTable[cmd_idx].cmd_hndl(p_args, num_arg))
            {
                printf("%s\r\n", CLICMD_UNKNOWN_ERR);
                retval = RESULT_NOT_OK;
            }
            else
            {
                retval = RESULT_OK;
            }
        }

		cmd_idx++;
    }

    if (false == is_cmd_found)
    {
        printf("\r\n%s", CLICMD_UNKNOWN_CMD);
    }

    return retval;
}

/******************************************************************************
 * END OF SOURCE'S CODE
 ******************************************************************************/
/** @}*/