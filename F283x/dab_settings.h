//#############################################################################
//
// FILE:   dab_settings.h
//
// TITLE: This is the settings.h file, which contains all the project level
//        settings, in case of powerSUITE , powerSUITE related settings are
//        in this file and the other settings are located in 
//        dab_user_settings.h.
//        The User section is not over-written by powerSUITE
//
//#############################################################################
// $TI Release: TIDA_010054 v3.01.02.00 $
// $Release Date: Tue Aug 26 14:08:18 CDT 2025 $
// $Copyright:
// Copyright (C) 2025 Texas Instruments Incorporated - http://www.ti.com/
//
// ALL RIGHTS RESERVED
// $
//#############################################################################

#ifndef _DAB_PROJSETTINGS_H
#define _DAB_PROJSETTINGS_H

#ifdef __cplusplus

extern "C" {
#endif

//#############################################################################
//
// Includes
//
//#############################################################################
#include <stdint.h>

//#############################################################################
//
// Macro Definitions
//
//#############################################################################
#ifndef C2000_IEEE754_TYPES
    #define C2000_IEEE754_TYPES
    #ifdef __TI_EABI__
        typedef float         float32_t;
        typedef double        float64_t;
    #else // TI COFF
        typedef float         float32_t;
        typedef long double   float64_t;
    #endif // __TI_EABI__
#endif // C2000_IEEE754_TYPES


//
// Defines
//

//
// Device Related Defines
//
#define DAB_CPU_SYS_CLOCK_FREQ_HZ ((float32_t)120*1000000)
#define DAB_PWMSYSCLOCK_FREQ_HZ   ((float32_t)120*1000000)
#define DAB_ECAPSYSCLOCK_FREQ_HZ  ((float32_t)120*1000000)

//
// Project Options
//

//
// CONTROL MODE , voltage or current
// 1 -> Voltage
// 2 -> Current
//
#define DAB_VOLTAGE_MODE 1
#define DAB_CURRENT_MODE 2

//
// POWER FLOW ,
// 1 -> PRIM to SEC
// 2 -> SEC to PRIM
//
#define DAB_POWER_FLOW_PRIM_SEC 1
#define DAB_POWER_FLOW_SEC_PRIM 2
#define DAB_POWER_FLOW_TRANSTION_STAGE 3

//
// PROTECTION  ,
// 0 -> DISABLED
// 1 -> ENABLED
//
#define DAB_PROTECTION_ENABLED 1
#define DAB_PROTECTION_DISABLED 0

//
// BUILD
// 1 ->  Open Loop Check
// 2 ->  Closed Loop Check
//
#define DAB_OPEN_LOOP_BUILD 1
#define DAB_CLOSED_LOOP_BUILD 2

//
// TEST, (which side is output depends on power flow)
// 0 ->  Test with Res load at the output
// 1 ->  Test with Res Load and Voltage source connected at output
//
#define DAB_TEST_SETUP_RES_LOAD 0
#define DAB_TEST_SETUP_EMULATED_BATTERY 1

//
// CORE running the control loop
// 1 -> C28x
// 2 -> CLA
//
#ifndef C28X_CORE
#define C28X_CORE 1
#define CLA_CORE 2
#endif

//
// SFRA Options
// 0 -> disabled
// 1 -> Current
// 2 -> Voltage
//
#define DAB_SFRA_DISABLED 0
#define DAB_SFRA_CURRENT 1
#define DAB_SFRA_VOLTAGE 2

//
// SFRA injection amplitude, use higher injection in open loop  because plant
// response is low
//
#define DAB_SFRA_INJECTION_AMPLITUDE_LEVEL1 0.001
#define DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2 0.002
#define DAB_SFRA_INJECTION_AMPLITUDE_LEVEL3 0.003

//
// DAB LAB
// Power Flow Prim -> Sec
// 1 -> Open loop check for PWM drivers,
// 2 -> Open loop check for PWM drivers with protection,
// 3 -> Closed loop check with resistive load, voltage loop,
// 4 -> Closed loop check with resistive load, current loop
// Power Flow Sec -> Prim
// 5 -> Open loop check for PWM driver with protection,
//
#define DAB_LAB 1

#if DAB_LAB == 1
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_PRIM_SEC
#define DAB_INCR_BUILD DAB_OPEN_LOOP_BUILD
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_DISABLED
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2
#endif

#if DAB_LAB == 2
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_PRIM_SEC
#define DAB_INCR_BUILD DAB_OPEN_LOOP_BUILD
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2
#endif

#if DAB_LAB == 3
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_PRIM_SEC
#define DAB_INCR_BUILD DAB_CLOSED_LOOP_BUILD
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_CONTROL_MODE  DAB_VOLTAGE_MODE
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2
#endif

#if DAB_LAB == 4
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_PRIM_SEC
#define DAB_INCR_BUILD DAB_CLOSED_LOOP_BUILD
#define DAB_CONTROL_MODE  DAB_CURRENT_MODE
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL1
#endif

//Newly added lab

#if DAB_LAB == 5
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_SEC_PRI
#define DAB_INCR_BUILD DAB_OPEN_LOOP_BUILD
#define DAB_CONTROL_MODE  DAB_VOLTAGE_MODE
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2
#endif

#if DAB_LAB == 6
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_SEC_PRI
#define DAB_INCR_BUILD DAB_CLOSED_LOOP_BUILD
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_CONTROL_MODE  DAB_VOLTAGE_MODE
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL2
#endif

#if DAB_LAB == 7
#define DAB_CONTROL_RUNNING_ON C28X_CORE
#define DAB_POWER_FLOW DAB_POWER_FLOW_SEC_PRI
#define DAB_INCR_BUILD DAB_CLOSED_LOOP_BUILD
#define DAB_TEST_SETUP DAB_TEST_SETUP_RES_LOAD
#define DAB_PROTECTION DAB_PROTECTION_ENABLED
#define DAB_CONTROL_MODE  DAB_CURRENT_MODE
#define DAB_SFRA_TYPE  0
#define DAB_SFRA_AMPLITUDE (float32_t)DAB_SFRA_INJECTION_AMPLITUDE_LEVEL1
#endif

#define DAB_ISR1_RUNNING_ON C28X_CORE
#define DAB_ISR1_FREQUENCY_HZ ((float32_t)100*1000)

#define DAB_ISR2_FREQUENCY_HZ ((float32_t)10000)
#define DAB_SFRA_ISR_FREQ_HZ       DAB_ISR1_FREQUENCY_HZ

//
// Power Stage Related Values
//
#define DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ  ((float32_t)100*1000)
#define DAB_MAX_PWM_SWITCHING_FREQUENCY_HZ ((float32_t)120*1000)
#define DAB_MIN_PWM_SWITCHING_FREQUENCY_HZ ((float32_t)80*1000)

#define DAB_PRIM_PWM_DEADBAND_RED_NS ((float32_t)300)
#define DAB_PRIM_PWM_DEADBAND_FED_NS ((float32_t)300)
#define DAB_SEC_PWM_DEADBAND_RED_NS  ((float32_t)300)
#define DAB_SEC_PWM_DEADBAND_FED_NS  ((float32_t)300)

// Definitions for current / voltage sense and protection
#define DAB_VPRIM_MAX_SENSE     ((float32_t)1047.6)
#define DAB_VPRIM_TRIP_LIMIT    ((float32_t)1000)
#define DAB_VSEC_MAX_SENSE      ((float32_t)826.8)
#define DAB_VBAT_MAX_SENSE      ((float32_t)1910.9)     // When Relay is open
#define DAB_VBAT_MAX_SENSE_1      ((float32_t)956.1) //When Relay is closed
#define DAB_VSEC_NOMINAL        ((float32_t)50)
#define DAB_ISEC_NOMINAL        ((float32_t)1)
#define DAB_VSEC_TRIP_LIMIT     ((float32_t)550)
#define DAB_VSEC_OPTIMAL_RANGE  ((float32_t)826.8)
#define DAB_IPRIM_NOMINAL       ((float32_t)1)
#define DAB_VPRIM_NOMINAL       ((float32_t)50)
#define DAB_VPRIM_OPTIMAL_RANGE ((float32_t)1047.6)

#define DAB_ISEC_MAX_SENSE      ((float32_t)41.7)
#define DAB_ISEC_TRIP_LIMIT     ((float32_t)25)
#define DAB_IPRIM_MAX_SENSE     ((float32_t)16.7)
#define DAB_IPRIM_TRIP_LIMIT    ((float32_t)14)

#define DAB_IPRIM_TANK_MAX_SENSE    ((float32_t)66)
#define DAB_IPRIM_TANK_TRIP_LIMIT   ((float32_t)35)
#define DAB_ISEC_TANK_MAX_SENSE     ((float32_t)66)
#define DAB_ISEC_TANK_TRIP_LIMIT    ((float32_t)50)

//
// Control Loop Design
//
//LAB3/LAB6 - DF22 compensator values for 700Hz BW voltage loop

#define DAB_GV_2P2Z_A1    (float32_t) -1.8756665562
#define DAB_GV_2P2Z_A2    (float32_t) 0.8756665562
#define DAB_GV_2P2Z_B0    (float32_t) 1.4329852000
#define DAB_GV_2P2Z_B1    (float32_t) -2.7994568000
#define DAB_GV_2P2Z_B2    (float32_t) 1.3664965000

//LAB4/LAB7 - PI Compensator values for current loop
#define DAB_GI_KP   (float32_t) 0.5000000000
#define DAB_GI_KI   (float32_t) 0.0063029867
#define DAB_GI_UMAX (float32_t) 0.13
#define DAB_GI_UMIN (float32_t) -0.13
#define DAB_GI_IMAX (float32_t) 2.0
#define DAB_GI_IMIN ((float32_t) -2.0)

//=============================================================================
// User code settings file
//=============================================================================
#include "dab_user_settings.h"

#ifdef __cplusplus
}
#endif                                  /* extern "C" */

#endif //_PROJSETTINGS_H
