#ifndef GENERAL_TYPES_H
#define GENERAL_TYPES_H



//**************************************************************************************************
// Project Includes
//**************************************************************************************************

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>



//**************************************************************************************************
// Declarations of global (public) data types
//**************************************************************************************************

// True/False definition
#ifndef FALSE
#define FALSE               (0U)
#endif
#ifndef TRUE
#define TRUE                (1U)
#endif

// On/Off definition
#ifndef OFF
#define OFF                 (0U)
#endif
#ifndef ON
#define ON                  (1U)
#endif

// Logical signal state definitions
#ifndef LOGIC_0
#define LOGIC_0             (0U)
#endif
#ifndef LOGIC_1
#define LOGIC_1             (1U)
#endif

// Standard result type
typedef enum STD_RESULT_enum
{
    RESULT_OK     = (uint8_t)0U, // Function succeeded
    RESULT_NOT_OK = (uint8_t)1U  // Function not succeeded

} STD_RESULT;


// Physical values types

// Voltage
// Resolution: 1  millivolts / bit,   Offset: 0 volts,   Range: 0 - 65.535 volts
typedef uint16_t U16_PHYS_VOLT_1MV;
// Resolution: 10 millivolts / bit,   Offset: 0 volts,   Range: 0 - 655.35 volts
typedef uint16_t U16_PHYS_VOLT_10MV;
// Resolution: 1  millivolts / bit,   Offset: 0 volts,   Range: -32.767 - 32.768 volts
typedef int16_t S16_PHYS_VOLT_1MV;

// Amperage
// Resolution: 1  milliamps / bit,    Offset: 0 amps,   Range: 0 - 65.535 amps
typedef uint16_t U16_PHYS_AMP_1MA;
// Resolution: 10 milliamps / bit,    Offset: 0 amps,   Range: 0 - 655.35 amps
typedef uint16_t U16_PHYS_AMP_10MA;
// Resolution: 1  milliamps / bit,    Offset: 0 amps,   Range: -32.767 - 32.768 amps
typedef int16_t S16_PHYS_AMP_1MA;

// Temperature
// Resolution: 1 degrees / bit,    Offset: 0 deg,   Range: 0 - 255 deg
typedef uint8_t  U8_PHYS_TEMP_1DEG;
// Resolution: 1 degrees / bit,    Offset: 0 deg,   Range: -127 - 128 deg
typedef int8_t  S8_PHYS_TEMP_1DEG;
// Resolution: 1 degrees / bit,    Offset: 0 deg,   Range: -32767 - 32768 deg
typedef int16_t S16_PHYS_TEMP_1DEG;
// Resolution: 0.1 degrees / bit,  Offset: 0 deg,   Range: -3276.7 - 3276.8 deg
typedef int16_t S16_PHYS_TEMP_01DEG;
// Resolution: 1 degrees / bit,    Offset: 0 deg,   Range: 0 - 65535 deg
typedef uint16_t U16_PHYS_TEMP_1DEG;
// Resolution: 0.1 degrees / bit,  Offset: 0 deg,   Range: 0 - 6553.5 deg
typedef uint16_t U16_PHYS_TEMP_01DEG;

// Pressure
// Resolution: 10 kpa / bit,       Offset: 0 kpa,   Range: 0 - 2550 kpa
typedef uint8_t U8_PHYS_PRESS_10KPA;
// Resolution: 1 kpa / bit,        Offset: 0 kpa,   Range: 0 - 65535 kpa
typedef uint16_t U16_PHYS_PRESS_1KPA;
// Resolution: 0.1 kpa / bit,      Offset: 0 kpa,   Range: 0 - 6553.5 kpa
typedef uint16_t U16_PHYS_PRESS_01KPA;

// Signal strength
// Resolution: 1 dBm / bit,        Offset: 0 dBm,   Range: -127 - 128 dBm
typedef int8_t S8_PHYS_SS_1DBM;
// Resolution: 0.1 dBm / bit,      Offset: 0 dBm,   Range: -3276.7 - 3276.8 dBm
typedef int16_t S16_PHYS_SS_01DBM;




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

// None.



//**************************************************************************************************
// Declarations of interrupt service routines
//**************************************************************************************************

// None.



#endif // #ifndef GENERAL_TYPES_H

//****************************************** end of file *******************************************
