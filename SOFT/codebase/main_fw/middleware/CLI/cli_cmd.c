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
#define CLICMD_INVALID_ARG_ERR_SEE_HELP                        "Invalid arguments, see help"


#define CLICMD_TEST_EEPROM_ITERATION_QTY                        (1000U)
#define CLICMD_CONFIG_FRAME_SIZE                                sizeof(control_cfg_t)

#define CLI_CMD_TEST_EEPROM                                     (false)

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
#if (true == CLI_CMD_TEST_EEPROM)
static STD_RESULT CLICMD_TestEEPROMEmulation(char* args[], uint8_t num_arg);
#endif
static STD_RESULT CLICMD_ConfigPanel(char* args[], uint8_t num_arg);
static STD_RESULT CLICMD_UplConfigProcess(void);
static void CLICMD_PrintConfigEncoder(const table_t* const p_item,
                                      const char* const p_name_item);
static void CLICMD_PrintConfigButton(const table_t* const p_item,
                                     const char* const p_name_item);
static void CLICMD_UplConfigServiceTXByte(struct xmodem_server *xdm,
                                          uint8_t byte,
                                          void *cb_data);
static STD_RESULT CLICMD_UplCfgInit(void);



/******************************************************************************
 * PRIVATE DATA
 ******************************************************************************/

static CLICMD_cmd_struct_t CLICMD_CmdTable[] = {
    {"help",    "Call help",                 CLICMD_help},
    {"version", "Get firmware version",      CLICMD_version},
#if (true == CLI_CMD_TEST_EEPROM)
    {"test_eeprom", "Test eeprom emulation", CLICMD_TestEEPROMEmulation},
#endif
    {"cfg",         "Config panel: <set | get> <swID> ",          CLICMD_ConfigPanel},
    {0, 0, 0}
};

static stCIRCBUF* CLICMD_pInputbuf;
static struct xmodem_server upl_cfg_srvc_xdm;
static uint8_t upl_cfg_srvc_xmodem_resp[XMODEM_MAX_PACKET_SIZE];
static uint8_t CLICMD_SharedBuffer[CLICMD_SHARED_BUFFER_SIZE];

static char* clicmd_rotation[] = {"Right", "Left"};
static char* clicmd_sw8_pos[] = {"SW8_pos1", "SW8_pos2"};
static char* clicmd_sw11_pos[] = {"SW11_pos1", "SW11_pos2", "SW11_pos3"};
static char* clicmd_butA_pos[] = {"button_A_OFF", "button_A_ON"};
static char* clicmd_butB_pos[] = {"button_B_OFF", "button_B_ON"};
static uint8_t* p_cfg;
extern control_cfg_t control_cfg;
static char* clicmd_ctrl_names[] = {"sw7", "sw9", "sw10", "sw1", "sw2", "sw3", "sw4", "sw5", "sw6", "sw7_1", NULL};
static const uint32_t clicmd_ctrl_offset[] = {
    offsetof(control_cfg_t, sw7_fsm_table[0]),
    offsetof(control_cfg_t, sw9_fsm_table[0]),
    offsetof(control_cfg_t, sw10_fsm_table[0]),
    offsetof(control_cfg_t, sw1_fsm_table[0]),
    offsetof(control_cfg_t, sw2_fsm_table[0]),
    offsetof(control_cfg_t, sw3_fsm_table[0]),
    offsetof(control_cfg_t, sw4_fsm_table[0]),
    offsetof(control_cfg_t, sw5_fsm_table[0]),
    offsetof(control_cfg_t, sw6_fsm_table[0]),
    offsetof(control_cfg_t, sw7_1_fsm_table[0])
};

static uint8_t clicmd_ctrl_items_szie[] = {
	SW7_SIZE_FSM_TABLE,
	SW9_SIZE_FSM_TABLE,
	SW10_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE,
	SW1_SIZE_FSM_TABLE
};

/******************************************************************************
 * PRIVATE FUNCTIONS
 ******************************************************************************/
static void CLICMD_UplConfigServiceTXByte(struct xmodem_server *xdm,
                                          uint8_t byte,
                                          void *cb_data)
{
    _putchar(byte);
    (void)cb_data;
    (void) xdm;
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
        uint32_t rx_data_len = 0;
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
            else
            {
                memcpy(&CLICMD_SharedBuffer[qty_store_bytes], upl_cfg_srvc_xdm.packet_data, sizeof(CLICMD_SharedBuffer) - qty_store_bytes);
                qty_store_bytes += rx_data_len;
            }
        }
    }

    if (xmodem_server_get_state(&upl_cfg_srvc_xdm) == XMODEM_STATE_FAILURE)
    {
        printf("\r\nFAIL, configuration NOT updated because prompt timeout");
        xmodem_server_init(&upl_cfg_srvc_xdm, CLICMD_UplConfigServiceTXByte, NULL);
    }
    else if (xmodem_server_get_state(&upl_cfg_srvc_xdm) == XMODEM_STATE_SUCCESSFUL)
    {
        // Check CRC
        // TODO

        // Write to EEPROM
        if (RESULT_OK == EMEEP_Store(0,
                                     (uint8_t*)&CLICMD_SharedBuffer[0U],
                                     CTRL_CFG_DATA_SIZE))
        {
            control_init();
            printf("Configuration updated\r\n");
        }
        else
        {
            printf("FAIL, configuration NOT updated\r\n");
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
// > cfg set sw7 var 0 cc 10 data 20
static STD_RESULT CLICMD_ConfigPanel(char* args[], uint8_t num_arg)
{
    STD_RESULT retval = RESULT_OK;
    bool found_sw = false;

    if (0U == num_arg)
    {
        p_cfg = (uint8_t*)&control_cfg;

        for (uint8_t i = 0U; clicmd_ctrl_names[i] != NULL; i++)
        {
            p_cfg = (uint8_t*)&control_cfg + clicmd_ctrl_offset[i];

            if ((0 == strcmp("sw7", clicmd_ctrl_names[i])) || (0 == strcmp("sw9", clicmd_ctrl_names[i])) || (0 == strcmp("sw10", clicmd_ctrl_names[i])))
            {
                CLICMD_PrintConfigEncoder((table_t*)p_cfg, clicmd_ctrl_names[i]);
            }
            else
            {
                CLICMD_PrintConfigButton((table_t*)p_cfg, clicmd_ctrl_names[i]);
            }
        }
    }
    else if ((8U == num_arg) || ((2U == num_arg)))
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
                uint8_t var_num = 0U;
                char* temp;
                uint8_t cc = 0U;
                uint8_t data = 0U;
                uint8_t item_index = 0;

                for (item_index = 0U; clicmd_ctrl_names[item_index] != NULL; item_index++)
                {
                    if (0 == strcmp(clicmd_ctrl_names[item_index], args[1]))
                    {
                        found_sw = true;

                        if (0 == strcmp("var", args[2]))
                        {
                            var_num = (uint8_t)strtoul(args[3], &temp, 10);

                            if ((*temp != '\0') && ((clicmd_ctrl_items_szie[item_index] - 1U) >= var_num))
                            {
                                printf(CLICMD_INVALID_ARG_ERR);
                                break;
                            }
                            else
                            {
                                if (0 == strcmp("cc", args[4]))
                                {
                                    cc = (uint8_t)strtoul(args[5], &temp, 10);

                                    if (*temp != '\0')
                                    {
                                        printf(CLICMD_INVALID_ARG_ERR);
                                        break;
                                    }
                                    else
                                    {
                                        if (0 == strcmp("data", args[6]))
                                        {
                                            data = (uint8_t)strtoul(args[7], &temp, 10);

                                            if (*temp != '\0')
                                            {
                                                printf(CLICMD_INVALID_ARG_ERR);
                                                break;
                                            }
                                            else
                                            {
                                                table_t* p_item_cfg = NULL;

                                                printf("var%d cc = %d, data = %d\r\n", var_num, cc, data);

                                                // Read configs
                                                if (RESULT_OK == EMEEP_Load(0,
                                                                            CLICMD_SharedBuffer,
                                                                            CTRL_CFG_DATA_SIZE))
                                                {
                                                    // Modify configs
                                                    p_item_cfg = (table_t*)(CLICMD_SharedBuffer + clicmd_ctrl_offset[item_index]);
                                                    p_item_cfg[var_num].prm.cc = cc;
                                                    p_item_cfg[var_num].prm.data = data;

                                                    // Calculate crc32
                                                    // TODO

                                                    // Write to EEPROM
                                                    if (RESULT_OK == EMEEP_Store(0,
                                                                                 CLICMD_SharedBuffer,
                                                                                 CTRL_CFG_DATA_SIZE))
                                                    {
                                                        printf("Configuration updated\r\n");
                                                        control_init();
                                                    }
                                                    else
                                                    {
                                                        printf("Error store config\r\n");
                                                    }
                                                }
                                                else
                                                {
                                                    printf("Error load config\r\n");
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                if (false == found_sw)
                {
                    printf("Unknown sw");
                }
            }
        }
        else if (0 == strcmp("get", args[0]))
        {
            for (uint8_t i = 0U; clicmd_ctrl_names[i] != NULL; i++)
            {
                if (0 == strcmp(clicmd_ctrl_names[i], args[1]))
                {
                    found_sw = true;

                    p_cfg = (uint8_t*)&control_cfg + clicmd_ctrl_offset[i];

                    if ((0 == strcmp("sw7", clicmd_ctrl_names[i])) || (0 == strcmp("sw9", clicmd_ctrl_names[i])) || (0 == strcmp("sw10", clicmd_ctrl_names[i])))
                    {
                        CLICMD_PrintConfigEncoder((table_t*)p_cfg, clicmd_ctrl_names[i]);
                    }
                    else
                    {
                        CLICMD_PrintConfigButton((table_t*)p_cfg, clicmd_ctrl_names[i]);
                    }
                }
            }

            if (false == found_sw)
            {
                printf("Unknown sw");
            }
        }
        else
        {
            printf(CLICMD_INVALID_ARG_ERR_SEE_HELP);
        }
    }
    else
    {
        printf(CLICMD_INVALID_ARG_ERR_SEE_HELP);
    }

    return retval;
}

static void CLICMD_PrintConfigEncoder(const table_t* const p_item,
                                      const char* const p_name_item)
{
    uint16_t ch = 0U;

    if (NULL != p_cfg)
    {
        printf(" _____________________________________________________________________________________________ \r\n");

        for (uint8_t i_sw11 = 0U; i_sw11 < CONTROL_SW11_POS_QTY; i_sw11++)
        {
            for (uint8_t i_butB = 0U; i_butB < CONTROL_BUTTON_B_POS_QTY; i_butB++)
            {
                for (uint8_t i_butA = 0U; i_butA < CONTROL_BUTTON_A_POS_QTY; i_butA++)
                {
                    for (uint8_t i_sw8 = 0U; i_sw8 < CONTROL_SW8_POS_QTY; i_sw8++)
                    {
                        for (uint8_t i_rot = 0U; i_rot < CONTROL_ROTATION_QTY; i_rot++)
                        {
                            printf("|            |          |            |                                                        |\r\n");


                            printf("| %4s_VAR%02d | CC = %03d | DATA = %03d | %5s  %s  %s  %12s  %12s |\r\n", p_name_item,
                                                                                                  ch,
                                                                                                  p_item[ch].prm.cc,
                                                                                                  p_item[ch].prm.data,
                                                                                                  clicmd_rotation[i_rot],
                                                                                                  clicmd_sw11_pos[i_sw11],
                                                                                                  clicmd_sw8_pos[i_sw8],
                                                                                                  clicmd_butB_pos[i_butB],
                                                                                                  clicmd_butA_pos[i_butA]);
                            // printf("|       |         |           |                                                      |\r\n");

                            printf("|____________|__________|____________|________________________________________________________|\r\n");
                            ch++;
                        }
                    }

                }
            }
        }
    }
    else
    {
        //TODO
    }
}

static void CLICMD_PrintConfigButton(const table_t* const p_item,
                                     const char* const p_name_item)
{
    uint16_t ch = 0U;

    if (NULL != p_cfg)
    {
        printf(" ______________________________________________________________________________________________ \r\n");

        for (uint8_t i_sw11 = 0U; i_sw11 < CONTROL_SW11_POS_QTY; i_sw11++)
        {
            for (uint8_t i_sw8 = 0U; i_sw8 < CONTROL_SW8_POS_QTY; i_sw8++)
            {
                for (uint8_t i_butB = 0U; i_butB < CONTROL_BUTTON_B_POS_QTY; i_butB++)
                {
                    for (uint8_t i_butA = 0U; i_butA < CONTROL_BUTTON_A_POS_QTY; i_butA++)
                    {
                        printf("|             |          |            |                                                        |\r\n");


                        printf("| %5s_VAR%02d | CC = %03d | DATA = %03d | %s  %s  %12s  %12s        |\r\n", p_name_item,
                                                                                                            ch,
                                                                                                            p_item[ch].prm.cc,
                                                                                                            p_item[ch].prm.data,
                                                                                                            clicmd_sw11_pos[i_sw11],
                                                                                                            clicmd_sw8_pos[i_sw8],
                                                                                                            clicmd_butB_pos[i_butB],
                                                                                                            clicmd_butA_pos[i_butA]);
                        printf("|_____________|__________|____________|________________________________________________________|\r\n");
                        ch++;
                    }
                }
            }
        }
    }
    else
    {
        //TODO
    }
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