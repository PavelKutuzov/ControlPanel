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
#include "FreeRTOS.h"
#include "task.h"
#include "circ_buffer.h"
#include "general_types.h"
#include "general_macros.h"
#include "cli_cmd.h"



/******************************************************************************
 * DEFINES
 ******************************************************************************/

#define CLICMD_UNKNOWN_CMD                                     "Unknown command"
#define CLICMD_UNKNOWN_ERR                                     "Unknown error"
#define CLICMD_INVALID_ARG_ERR                                 "Invalid arguments"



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



/******************************************************************************
 * PRIVATE DATA
 ******************************************************************************/

static CLICMD_cmd_struct_t CLICMD_CmdTable[] = {
    {"help",    "Call help",            CLICMD_help},
    {"version", "Get firmware version", CLICMD_version},
    {0, 0, 0}
};



/******************************************************************************
 * PRIVATE FUNCTIONS
 ******************************************************************************/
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
        printf("Version 0.0.1");
    }

    return retval;
}



/******************************************************************************
 * PUBLIC FUNCTIONS
 ******************************************************************************/



STD_RESULT CLICMD_MatchCMD(const char* const p_cmd,
    					   const char* p_args[],
    					   const uint8_t num_arg)
{
    STD_RESULT retval = RESULT_NOT_OK;
    bool is_cmd_found = false;
	uint16_t cmd_idx = 0U;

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