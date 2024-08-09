//**************************************************************************************************
// @Module        EEPROM Emulation
// @Filename      eeprom_emulation.h
//--------------------------------------------------------------------------------------------------
// @Description   Interface of the EEPROM Emulation module.
//--------------------------------------------------------------------------------------------------
// @Version       
//--------------------------------------------------------------------------------------------------
// @Date          
//--------------------------------------------------------------------------------------------------
// @History       Version  Author      Comment

//**************************************************************************************************

#ifndef EEPROM_EMULATION_H
#define EEPROM_EMULATION_H



//**************************************************************************************************
// Project Includes
//**************************************************************************************************

// Get configuration of the program module
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "eeprom_emulation_cfg.h"
#include <general_types.h>
#include <general_macros.h>
#include "memory_types.h"



//**************************************************************************************************
// Declarations of global (public) data types
//**************************************************************************************************

// None.



//**************************************************************************************************
// Definitions of global (public) constants
//**************************************************************************************************

// None.



//**************************************************************************************************
// Declarations of global (public) variables
//**************************************************************************************************

// None.



//**************************************************************************************************
// Declarations of global (public) functions
//**************************************************************************************************

// Initializes SW and HW resources of the program module
extern void EMEEP_Init(void);

// Deinitializes SW and HW resources of the program module
extern void EMEEP_DeInit(void);

// Sets "end of job" callback function pointer(s) for the specified job type
// (Load / Store)
extern STD_RESULT EMEEP_SetJobCallback(const uint8_t nJobType,
                                       const uint8_t nEventID,
                                       const MEM_END_OF_JOB_CALLBACK pCallback);

// Loads the last valid data image from the emulated EEPROM memory to the specified buffer
extern STD_RESULT EMEEP_Load(const uint32_t nSourceAddress,
                             uint8_t* const pDataBuffer,
                             const uint32_t nDataQty);

// Stores a new data image to the emulated EEPROM memory from the specified buffer
extern STD_RESULT EMEEP_Store(const uint32_t nTargetAddress,
                              const uint8_t* const pDataBuffer,
                              const uint32_t nDataQty);

// Returns the last emulated EEPROM job result
extern uint8_t EMEEP_GetJobResult(void);

// Returns memory status mask
extern uint32_t EMEEP_GetMemoryStatus(void);

// Sets a new memory status mask
extern void EMEEP_SetMemoryStatus(const uint32_t nStatusMask);



#endif // #ifndef EEPROM_EMULATION_H

//****************************************** end of file *******************************************
