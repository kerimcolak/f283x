//#############################################################################
//
// FILE:   dab_hal.h
//
// TITLE: solution hardware abstraction layer header file
//        This file consists of common variables and functions
//        for a particular hardware board, like functions to read current
//        and voltage signals on the board and functions to setup the
//        basic peripherals of the board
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

#ifndef DAB_HAL_H
#define DAB_HAL_H

#ifdef __cplusplus

extern "C" {
#endif

//
// the includes
//
#include <stdint.h>
#include "inc/hw_types.h"
#include "driverlib.h"
#include "device.h"
#include "dab_settings.h"
#include "dab_user_settings.h"
#include "sfo_v8.h"

//
// the function prototypes
//
void DAB_HAL_setupDevice(void);
void DAB_HAL_setupADC(void);
void DAB_HAL_setupSDFM(void);
void DAB_HAL_setupPWMforSDClk(void);
void DAB_HAL_setupSDFMReset(void);
void DAB_HAL_setupIprimSensedSignalChain(void);
void DAB_HAL_setupBoardProtection(void);
void DAB_HAL_setupTrigForADC(void);
void DAB_HAL_setupDMAForFastADC(void);
void DAB_HAL_setupLED1(void);
void DAB_HAL_toggleLED1(void);
uint16_t DAB_HAL_checkBoardID(void);


void DAB_HAL_disablePWMClkCounting(void);

void DAB_HAL_enablePWMClkCounting(void);

void DAB_HAL_setupPWM();

void DAB_HAL_setupBoardProtection();

void DAB_HAL_setupActionQualifierAndDeadBandForPrimPWM(uint32_t base1);

void DAB_HAL_setupActionQualifierAndDeadBandForSecPWM(uint32_t base1);

void DAB_HAL_setupProfilingGPIO(void);

void DAB_HAL_setupPWMEnableGPIO(void);

void DAB_HAL_setupRelayEnableGPIO(void);

void DAB_HAL_setupFanEnableGPIO(void);

void DAB_HAL_setupSCI(void);

void DAB_HAL_sendCommandOverSCI(uint16_t mode, uint16_t voltage_ref);

void DAB_HAL_setupTrigForADC(void);

void DAB_HAL_setupPWMpins();

void DAB_HAL_setupCLA(void);

void DAB_HAL_setupPWMinUpDownCountMode(uint32_t base1,
                                       float32_t pwmFreq_Hz,
                                       float32_t pwmSysClkFreq_Hz);

void PWM_HAL_setupUpDownCountModeWithoutDeadBand(uint32_t base1,
                                                 float32_t pwmFreq,
                                                 float32_t pwmSysClkFreq);

void PWM_HAL_setupUpDownCountModeWithDeadBand(uint32_t base1,
                                              float32_t pwmfreq,
                                              float32_t pwmSysClkFreq,
                                              float32_t red,
                                              float32_t fed);

void HRPWM_HAL_setupUpDownCountWithDeadBand(uint32_t base1,
                                            float32_t pwmFreq_Hz,
                                            float32_t pwmSysClkFreq_Hz,
                                            float32_t red_ns,
                                            float32_t fed_ns);

void PWM_HAL_setupPWMinUpDownCount(uint32_t base1,
                                   float32_t pwmFreq,
                                   float32_t pwmSysClkFreq);


void error (void);

//
//CLA C Tasks defined in Cla1Tasks_C.cla - Not used
//
__attribute__((interrupt))  void Cla1Task1();
__attribute__((interrupt))  void Cla1Task2();
__attribute__((interrupt))  void Cla1Task3();
__attribute__((interrupt))  void Cla1Task4();
__attribute__((interrupt))  void Cla1Task5();
__attribute__((interrupt))  void Cla1Task6();
__attribute__((interrupt))  void Cla1Task7();
__attribute__((interrupt))  void Cla1BackgroundTask();

extern uint16_t Cla1ProgLoadStart;
extern uint16_t Cla1ProgLoadEnd;
extern uint16_t Cla1ProgLoadSize;
extern uint16_t Cla1ProgRunStart;
extern uint16_t Cla1ProgRunEnd;
extern uint16_t Cla1ProgRunSize;

//
// ISR related
//
#if DAB_ISR1_RUNNING_ON == C28X_CORE

#ifndef __TMS320C28XX_CLA__
#pragma CODE_SECTION(ISR1,"isrcodefuncs");
#pragma INTERRUPT (ISR1, HPI)
interrupt void ISR1(void);
interrupt void ISR1_second(void);
static inline void DAB_HAL_clearISR1InterruputFlag(void);
#endif

#endif

#if DAB_ISR2_RUNNING_ON == C28X_CORE

#ifndef __TMS320C28XX_CLA__
#pragma INTERRUPT (ISR2, HPI)
#pragma CODE_SECTION(ISR2,"ramfuncs");
interrupt void ISR2(void);
static inline void DAB_HAL_clearISR2InterruputFlag(void);
#endif

#endif

#ifndef __TMS320C28XX_CLA__
#pragma CODE_SECTION(ISR3,"ramfuncs");
interrupt void ISR3(void);
#endif

extern volatile uint16_t phaseShiftTRREM;

//
// In-line functions UPDATED TO INCLUDE MORE PROTECTION FUNCTIONS
//
static inline int16_t DAB_HAL_readTripFlags(void)
{
    int16_t tripIndicator;

    if(XBAR_getInputFlagStatus(DAB_VPRIM_CMPSS_XBAR_FLAG1) == 1 && DAB_BOARD_PROTECTION_VPRIM_OVERVOLTAGE == 1)
    {
        tripIndicator = 1;
        XBAR_clearInputFlag(DAB_VPRIM_CMPSS_XBAR_FLAG1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }
    else if((XBAR_getInputFlagStatus(DAB_IPRIM_CMPSS_XBAR_FLAG1) == 1 ||
            XBAR_getInputFlagStatus(DAB_IPRIM_CMPSS_XBAR_FLAG2) == 1) && DAB_BOARD_PROTECTION_IPRIM == 1)
    {
        tripIndicator = 2;
        XBAR_clearInputFlag(DAB_IPRIM_CMPSS_XBAR_FLAG1);
        XBAR_clearInputFlag(DAB_IPRIM_CMPSS_XBAR_FLAG2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }

    else if ((XBAR_getInputFlagStatus(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG1) == 1 ||
            XBAR_getInputFlagStatus(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG2) == 1) && DAB_BOARD_PROTECTION_VSEC_OVERVOLTAGE == 1)
    {
        //Vsec
        tripIndicator = 3;
        XBAR_clearInputFlag(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG1);
        XBAR_clearInputFlag(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);

    }
    else if ((XBAR_getInputFlagStatus(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG1) == 1 ||
            XBAR_getInputFlagStatus(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG2) == 1) && DAB_BOARD_PROTECTION_IPRIM == 1)
    {
        //Isec
        tripIndicator = 4;
        XBAR_clearInputFlag(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG1);
        XBAR_clearInputFlag(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);

    }
    else if((EPWM_getOneShotTripZoneFlagStatus(DAB_PRIM_LEG1_PWM_BASE) & EPWM_TZ_OST_FLAG_OST1) != 0  && DAB_BOARD_PROTECTION_IPRIM_TANK == 1)
    {
        //Iprim tank HW
        tripIndicator = 5;
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_OST1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_OST1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_OST1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_OST1);

    }

    else if((EPWM_getOneShotTripZoneFlagStatus(DAB_PRIM_LEG1_PWM_BASE) & EPWM_TZ_OST_FLAG_OST2) != 0 && DAB_BOARD_PROTECTION_ISEC_TANK == 1)
    {
        //I sec tank HW
        tripIndicator = 6;
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_OST2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_OST2);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_OST2);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_OST2);
    }

    else if((XBAR_getInputFlagStatus(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG1) == 1 ||
            XBAR_getInputFlagStatus(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG2) == 1) && DAB_BOARD_PROTECTION_IPRIM_TANK == 1)
    {
        tripIndicator = 7;
        XBAR_clearInputFlag(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG1);
        XBAR_clearInputFlag(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }

    else if((XBAR_getInputFlagStatus(DAB_ISEC_TANK_CMPSS_XBAR_FLAG1) == 1 ||
            XBAR_getInputFlagStatus(DAB_ISEC_TANK_CMPSS_XBAR_FLAG2) == 1) && DAB_BOARD_PROTECTION_ISEC_TANK == 1)
    {
        tripIndicator = 8;
        XBAR_clearInputFlag(DAB_ISEC_TANK_CMPSS_XBAR_FLAG1);
        XBAR_clearInputFlag(DAB_ISEC_TANK_CMPSS_XBAR_FLAG2);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }

    else if(XBAR_getInputFlagStatus(DAB_DESAT_PRIM_XBAR_FLAG) == 1 && DAB_BOARD_PROTECTION_DESAT_PRIM == 1)
    {
        tripIndicator = 9;
        XBAR_clearInputFlag(DAB_DESAT_PRIM_XBAR_FLAG);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }

    else if(XBAR_getInputFlagStatus(DAB_DESAT_SEC_XBAR_FLAG) == 1 && DAB_BOARD_PROTECTION_DESAT_SEC == 1)
    {
        tripIndicator = 10;
        XBAR_clearInputFlag(DAB_DESAT_SEC_XBAR_FLAG);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }
    else if(XBAR_getInputFlagStatus(DAB_RDY_XBAR_FLAG) == 1 && DAB_BOARD_PROTECTION_ISO_SUPPLYS == 1)
    {
        tripIndicator = 11;
        XBAR_clearInputFlag(DAB_RDY_XBAR_FLAG);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG1_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
        EPWM_clearOneShotTripZoneFlag(DAB_SEC_LEG2_PWM_BASE,EPWM_TZ_OST_FLAG_DCAEVT1);
    }
    else{
        tripIndicator = 0;
    }

    return(tripIndicator);

}

//
//TODO setProfilingGPIO
//
#pragma FUNC_ALWAYS_INLINE(DAB_HAL_setProfilingGPIO1)
static inline void DAB_HAL_setProfilingGPIO1(void)
{
#pragma diag_suppress = 770
#pragma diag_suppress = 173
    HWREG(GPIODATA_BASE + DAB_GPIO_PROFILING1_SET_REG) =
            DAB_GPIO_PROFILING1_SET;
#pragma diag_warning = 770
#pragma diag_warning = 173
}

//
//TODO resetProfilingGPIO
//
#pragma FUNC_ALWAYS_INLINE(DAB_HAL_resetProfilingGPIO1)
static inline void DAB_HAL_resetProfilingGPIO1(void)
{
#pragma diag_suppress = 770
#pragma diag_suppress = 173
    HWREG(GPIODATA_BASE + DAB_GPIO_PROFILING1_CLEAR_REG) =
            DAB_GPIO_PROFILING1_CLEAR;
#pragma diag_warning = 770
#pragma diag_warning = 173
}

//
//TODO setProfilingGPIO
//
static inline void DAB_HAL_setProfilingGPIO2(void)
{
#pragma diag_suppress = 770
#pragma diag_suppress = 173
    HWREG(GPIODATA_BASE  +  DAB_GPIO_PROFILING2_SET_REG ) =
            DAB_GPIO_PROFILING2_SET;
#pragma diag_warning = 770
#pragma diag_warning = 173
}

//
//TODO resetProfilingGPIO
//
static inline void DAB_HAL_resetProfilingGPIO2(void)
{
#pragma diag_suppress = 770
#pragma diag_suppress = 173
    HWREG(GPIODATA_BASE  +  DAB_GPIO_PROFILING2_CLEAR_REG ) =
            DAB_GPIO_PROFILING2_CLEAR;
#pragma diag_warning = 770
#pragma diag_warning = 173
}

#pragma FUNC_ALWAYS_INLINE(DAB_HAL_updatePWMDutyPeriodPhaseShift)
static inline void DAB_HAL_updatePWMDutyPeriodPhaseShift(uint32_t period_ticks,
                                                         uint32_t dutyAPrim_ticks,
                                                         uint32_t dutyASec_ticks,
                                                         uint32_t phaseShiftP1_P2_ticks,        
                                                         uint16_t phaseShiftP1_P2_direction,    
                                                         uint32_t phaseShiftP1_S1_ticks,        
                                                         uint16_t phaseShiftP1_S1_direction,    
                                                         uint32_t phaseShiftP1_S2_ticks,        
                                                         uint16_t phaseShiftP1_S2_direction)    
{

    HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_TBPRDHR) = period_ticks;

    HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_CMPA) = dutyAPrim_ticks;
    HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyAPrim_ticks;

    HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPA) = dutyASec_ticks;
    HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyASec_ticks ;

    EALLOW;

    if(phaseShiftP1_P2_direction == EPWM_COUNT_MODE_UP_AFTER_SYNC)
    {
        HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyAPrim_ticks + ((uint32_t)2<<16);
        HWREG(DAB_PRIM_LEG2_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000001001100000; // CBD nothing, CBU set, CAD clear, CAU, set, PRD nothing, ZRO nothing
    }
    else
    {
        HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyAPrim_ticks - ((uint32_t)2<<16);
        HWREG(DAB_PRIM_LEG2_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000010001100000; // CBD clear, CBU nothing, CAD clear, CAU, set, PRD nothing, ZRO nothing
    }


    HWREG(DAB_PRIM_LEG2_PWM_BASE + HRPWM_O_TBPHS) = phaseShiftP1_P2_ticks; //Add phase shift between PRI_LEG 1 and PRI LEG2 for alphaP  for EPS


    if(phaseShiftP1_S1_direction == EPWM_COUNT_MODE_UP_AFTER_SYNC)
    {
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyASec_ticks + ((uint32_t)2<<16);
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000001001100000; // CBD nothing, CBU set, CAD clear, CAU, set, PRD nothing, ZRO nothing
    }
    else
    {
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyASec_ticks - ((uint32_t)2<<16);
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000010001100000; // CBD clear, CBU nothing, CAD clear, CAU, set, PRD nothing, ZRO nothing
    }


    HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_TBPHS) = phaseShiftP1_S1_ticks;


    if(phaseShiftP1_S2_direction == EPWM_COUNT_MODE_UP_AFTER_SYNC)
    {
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyASec_ticks + ((uint32_t)2<<16);
        HWREG(DAB_SEC_LEG2_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000001001100000; // CBD nothing, CBU set, CAD clear, CAU, set, PRD nothing, ZRO nothing

    }
    else
    {
        HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_CMPB) = dutyASec_ticks - ((uint32_t)2<<16);
        HWREG(DAB_SEC_LEG2_PWM_BASE + HRPWM_O_AQCTLA) = 0b0000010001100000; // CBD clear, CBU nothing, CAD clear, CAU, set, PRD nothing, ZRO nothing
    }


    HWREG(DAB_SEC_LEG2_PWM_BASE + HRPWM_O_TBPHS) = phaseShiftP1_S2_ticks ; //Add phase shift between SEC_LEG1 and LEG to EPS

    EDIS;

    EPWM_setCountModeAfterSync(DAB_PRIM_LEG2_PWM_BASE,
                               (EPWM_SyncCountMode)phaseShiftP1_P2_direction);
    EPWM_setCountModeAfterSync(DAB_SEC_LEG1_PWM_BASE,
                               (EPWM_SyncCountMode)phaseShiftP1_S1_direction);
    EPWM_setCountModeAfterSync(DAB_SEC_LEG2_PWM_BASE,
                               (EPWM_SyncCountMode)phaseShiftP1_S2_direction);

}

#pragma FUNC_ALWAYS_INLINE(DAB_HAL_updatePWMDeadBandPrim)
static inline void DAB_HAL_updatePWMDeadBandPrim(uint32_t dbRED_ticks,
                                                 uint32_t dbFED_ticks)
{
    EALLOW;
    HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_DBREDHR) = dbRED_ticks;
    HWREG(DAB_PRIM_LEG1_PWM_BASE + HRPWM_O_DBFEDHR) = dbFED_ticks;
    HWREG(DAB_PRIM_LEG2_PWM_BASE + HRPWM_O_DBREDHR) = dbRED_ticks;
    HWREG(DAB_PRIM_LEG2_PWM_BASE + HRPWM_O_DBFEDHR) = dbFED_ticks;
    EDIS;
}


#pragma FUNC_ALWAYS_INLINE(DAB_HAL_updatePWMDeadBandSec)
static inline void DAB_HAL_updatePWMDeadBandSec(uint32_t dbRED_ticks,
                                                uint32_t dbFED_ticks)
{
    EALLOW;
    HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_DBREDHR) = dbRED_ticks;
    HWREG(DAB_SEC_LEG1_PWM_BASE + HRPWM_O_DBFEDHR) = dbFED_ticks;
    HWREG(DAB_SEC_LEG2_PWM_BASE + HRPWM_O_DBREDHR) = dbRED_ticks;
    HWREG(DAB_SEC_LEG2_PWM_BASE + HRPWM_O_DBFEDHR) = dbFED_ticks;
    EDIS;
}



//
//TODO clearPWMTrip
//
static inline void PWM_HAL_clearAllTripFlags(uint32_t base)
{

    //
    // clear all the configured trip sources for the PWM module
    //
    EPWM_clearTripZoneFlag(base,
                           ( EPWM_TZ_INTERRUPT_OST |
                                   EPWM_TZ_INTERRUPT_CBC |
                                   EPWM_TZ_INTERRUPT_DCAEVT1 )
    );

    EPWM_clearOneShotTripZoneFlag(base,(EPWM_TZ_OST_FLAG_OST1|EPWM_TZ_OST_FLAG_OST2));
}

static inline void PWM_HAL_clearOneShotTripFlag(uint32_t base)
{

    //
    // clear all the configured trip sources for the PWM module
    //
    EPWM_clearTripZoneFlag(base, EPWM_TZ_INTERRUPT_OST);
}

static inline void PWM_HAL_forceOneShotTrip(uint32_t base)
{
    EPWM_forceTripZoneEvent(base, EPWM_TZ_FORCE_EVENT_OST);
}

//
//TODO clearPWM Interrupt Flag
//
static inline void DAB_HAL_clearISR1PeripheralInterruptFlag()
{
    EPWM_clearEventTriggerInterruptFlag(DAB_ISR1_PERIPHERAL_TRIG_BASE);
}

static inline void DAB_HAL_setupISR1Trigger(float32_t freq)
{

    //
    //now enable the ISR1 interrupt so it can be updated
    //
    EPWM_setCounterCompareValue(DAB_ISR1_PERIPHERAL_TRIG_BASE,
                                EPWM_COUNTER_COMPARE_C,
                                ((TICKS_IN_PWM_FREQUENCY(freq, DAB_PWMSYSCLOCK_FREQ_HZ) >> 1) - 20));
}

#ifndef __TMS320C28XX_CLA__

//
//TODO clearInterrupt
//
static inline void DAB_HAL_clearISR1InterruputFlag()
{
    Interrupt_clearACKGroup(DAB_ISR1_PIE_GROUP);
}


static inline void DAB_HAL_setupInterrupt(void)
{

    EPWM_setInterruptSource(DAB_ISR1_PERIPHERAL_TRIG_BASE,
                            EPWM_INT_TBCTR_U_CMPC);
    DAB_HAL_setupISR1Trigger(DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ );
    EPWM_setInterruptEventCount(DAB_ISR1_PERIPHERAL_TRIG_BASE, 1);
    EPWM_clearEventTriggerInterruptFlag(DAB_ISR1_PERIPHERAL_TRIG_BASE);
    EPWM_enableInterrupt(DAB_ISR1_PERIPHERAL_TRIG_BASE);

    CPUTimer_enableInterrupt(DAB_ISR2_TIMEBASE);
    CPUTimer_clearOverflowFlag(DAB_ISR2_TIMEBASE);

#if DAB_ISR1_RUNNING_ON == C28X_CORE
    Interrupt_register(DAB_ISR1_TRIG, &ISR1);
    DAB_HAL_clearISR1InterruputFlag();
    Interrupt_enable(DAB_ISR1_TRIG);
#endif

    Interrupt_register(DAB_ISR2_TRIG, &ISR2);
    Interrupt_enable(DAB_ISR2_TRIG);

#if(DAB_ISR1_RUNNING_ON == CLA_CORE || DAB_ISR2_RUNNING_ON == CLA_CORE)
    DAB_setupCLA();
#endif

    EALLOW;
    EINT;  // Enable Global interrupt INTM
    ERTM;  // Enable Global real-time interrupt DBGM
    EDIS;
}

static inline void DAB_HAL_setPWMEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_PWM_SET_REG ) =
            DAB_GPIO_ENABLE_PWM_SET;

}

static inline void DAB_HAL_resetPWMEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_PWM_CLEAR_REG ) =
            DAB_GPIO_ENABLE_PWM_CLEAR;

}

static inline void DAB_HAL_setRelayPEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_RELAY_P_SET_REG ) =
            DAB_GPIO_ENABLE_RELAY_P_SET;

}

static inline void DAB_HAL_resetRelayPEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_RELAY_P_CLEAR_REG ) =
            DAB_GPIO_ENABLE_RELAY_P_CLEAR;

}

static inline void DAB_HAL_setRelayNEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_RELAY_N_SET_REG ) =
            DAB_GPIO_ENABLE_RELAY_N_SET;

}

static inline void DAB_HAL_resetRelayNEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_RELAY_N_CLEAR_REG ) =
            DAB_GPIO_ENABLE_RELAY_N_CLEAR;

}

static inline void DAB_HAL_setFanEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_FAN_SET_REG ) =
            DAB_GPIO_ENABLE_FAN_SET;

}

static inline void DAB_HAL_resetFanEnableGPIO(void)
{

    HWREG(GPIODATA_BASE  +  DAB_GPIO_ENABLE_FAN_CLEAR_REG ) =
            DAB_GPIO_ENABLE_FAN_CLEAR;

}


#endif

#ifdef __cplusplus
}
#endif                                  /* extern "C" */


#endif
