//#############################################################################
//
// FILE:   dab.h
//
// TITLE: This is the solution header file.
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

#ifndef DAB_H
#define DAB_H

#ifdef __cplusplus

extern "C" {
#endif

//*****************************************************************************
//
// the includes
//
//*****************************************************************************
#include <stdint.h>

#ifndef __TMS320C28XX_CLA__
#include <math.h>
#else
#include <CLAmath.h>
#endif



#include "dab_settings.h"
#include "dab_hal.h"

#ifndef __TMS320C28XX_CLA__
#include "DCLF32.h"

//PI compensator for current loop
#define DAB_GI DCL_PI
#define DAB_GI_RUN DCL_runPI_C6

//DF22 compensator for voltage loop
#define DAB_GV DCL_DF22
#define DAB_GV_RUN  DCL_runDF22_C4
#define DAB_GV_IMMEDIATE_RUN  DCL_runDF22_C5
#define DAB_GV_PRECOMPUTE_RUN  DCL_runDF22_C6



#else
//CLA not used in the code
#include "DCLCLA.h"
#define DAB_GI DCL_DF13_CLA
#define DAB_GV DCL_DF13_CLA
//
// GI on C28x ,run DCL_DF13 routines
//
#define DAB_GI_IMMEDIATE_RUN DAB_runDF13_L5
#define DAB_GI_PRECOMPUTE_RUN DAB_runDF13_L6

//
// GV on C28x ,run DCL_DF13 routines
//
//#define DAB_GV_IMMEDIATE_RUN DAB_runDF13_L5
//#define DAB_GV_PRECOMPUTE_RUN DAB_runDF13_L6

#pragma FUNC_ALWAYS_INLINE(DAB_runDF13_L5)
#pragma FUNC_ALWAYS_INLINE(DAB_runDF13_L6)


//
//! \brief          Executes an immediate 3rd order Direct Form 1 controller on
//!                 the FPU32, Implemented as inline C function
//! \param[in] p    Pointer to the DCL_DF13 controller structure
//! \param[in] ek   The servo error
//! \param[in] vk   The partial pre-computed control effort
//! \return         The control effort
//!
static inline float32_t DAB_runDF13_L5(DCL_DF13_CLA *p,
                                       float32_t ek,
                                       float32_t vk)
{
    p->d4 = (ek * p->b0) + vk;

    return(p->d4);
}

//
//! \brief          Executes a partial pre-computed 3rd order
//!                 Direct Form 1 controller on the FPU32
//!                 Implemented as inline C function
//!                 Note: d0 not used
//! \param[in] p    Pointer to the DCL_DF13 controller structure
//! \param[in] ek   The servo error
//! \param[in] uk   The controller output in the previous sample interval
//! \return         The control effort
//!
//
static inline float32_t DAB_runDF13_L6(DCL_DF13_CLA *p,
                                       float32_t ek,
                                       float32_t uk)
{
    float32_t v9;

    v9 = (ek * p->b1) + (p->d1 * p->b2) + (p->d2 * p->b3)
                                                                                                                                                 - (uk * p->a1) - (p->d5 * p->a2) - (p->d6 * p->a3);
    p->d2 = p->d1;
    p->d1 = ek;
    p->d6 = p->d5;
    p->d5 = uk;

    return(v9);
}

#endif

#include "dlog_4ch.h"
#include "emavg.h"

#pragma FUNC_ALWAYS_INLINE(EPWM_setActionQualifierContSWForceAction)

#ifndef __TMS320C28XX_CLA__
#include "sfra_f32.h"
#include "sfra_gui_scicomms_driverlib.h"
#define DAB_SFRA_INJECT SFRA_F32_inject
#define DAB_SFRA_COLLECT SFRA_F32_collect
#else
#define DAB_SFRA_INJECT(m)    m
#define DAB_SFRA_COLLECT(m, n)
#endif

//
// Function to run the ISR3 ,Unused
//
void DAB_runISR3(void);

//
// Function initialize the global variables
//
void DAB_initGlobalVariables(void);

//
// Function reads the trip flags and updates the board status enum type variable
//
void DAB_updateBoardStatus(void);
void DAB_runSFRABackGroundTasks(void);
void DAB_setBuildLevelIndicatorVariable(void);

#ifndef __TMS320C28XX_CLA__
void DAB_setupSFRA();
#else
#endif

//
// SFRA Settings
//
#define SFRA_FREQ_START DAB_SFRA_FREQ_START
#define SFRA_FREQ_LENGTH DAB_SFRA_FREQ_LENGTH
#define SFRA_FREQ_STEP_MULTIPLY DAB_SFRA_FREQ_STEP_MULTIPLY
#define SFRA_AMPLITUDE DAB_SFRA_AMPLITUDE
#define SFRA_ISR_FREQ DAB_SFRA_ISR_FREQ_HZ

//*****************************************************************************
//
// typedefs
//
//*****************************************************************************

typedef union{
    enum
    {
        openLoopCheck = 0,
        openLoopCheck_CLA = 1,
        closedLoopCheck_Voltage = 2,
        closedLoopCheck_Voltage_CLA = 3,
        closedLoopCheck_Current = 4,
        closedLoopCheck_Current_CLA = 5,
        closedLoopCheck_Current_BatteryMode = 6,
        closedLoopCheck_Current_BatteryMode_CLA = 7,
        undefinedState = 8,
    }buildLevel;
    int32_t pad;
}DAB_buildLevel_enum;

extern  DAB_buildLevel_enum DAB_buildLevel;

typedef union{
    enum
    {
        revisionStatusOK = 0,
        revisionStatusFAIL = 1,

    }revisionStatus;
    int32_t pad;
}DAB_revisionStatus_enum;

extern  DAB_revisionStatus_enum DAB_revisionStatus;

typedef union{
    enum
    {
        noTrip = 0,
        primOverVoltageTrip = 1,
        primOverCurrentTrip = 2,
        secOverVoltageTrip = 3,
        secOverCurrentTrip = 4,
        primTankOverCurrentHWTrip = 5,
        secTankOverCurrentHWTrip = 6,
        primTankOverCurrentSWTrip = 7,
        secTankOverCurrentSWTrip = 8,
        desatPriTrip = 9,
        desatSecTrip = 10,
        isoSupplysBad = 11,
    }tripFlag;
    int32_t pad;
}DAB_tripFlag_enum;

extern  DAB_tripFlag_enum DAB_tripFlag;

typedef union{
    enum
    {
        pwmSwState_singlePhaseShiftControl = 0,
        pwmSwState_extendedPhaseShiftControl = 1,
        pwmSwState_dualPhaseShiftControl = 2,
        pwmSwState_triplePhaseShiftControl = 3,
    }pwmSwState;
    int32_t pad;
}DAB_pwmSwState_enum;

extern  DAB_pwmSwState_enum DAB_pwmSwStateActive, DAB_pwmSwState;

typedef union{
    enum
    {
        powerFlow_BatteryCharging = 0,
        powerFlow_intermediateState = 1,
        powerFlow_BatteryDischarging = 2,
    }powerFlowState;
    int32_t pad;
}DAB_powerFlowState_enum;

extern  DAB_powerFlowState_enum DAB_powerFlowStateActive,
DAB_powerFlowState;


//*****************************************************************************
//
// globals
//
//*****************************************************************************

//
// controller
//
extern DAB_GI DAB_gi;
extern float32_t DAB_giOut;
extern float32_t DAB_giError;
extern float32_t DAB_giPartialComputedValue;

extern DAB_GV DAB_gv;
extern float32_t DAB_gvOut;
extern float32_t DAB_gvError;
extern float32_t DAB_gvPartialComputedValue;

#if DAB_SFRA_TYPE != DAB_SFRA_DISABLED
extern float32_t plantMagVect[SFRA_FREQ_LENGTH];
extern float32_t plantPhaseVect[SFRA_FREQ_LENGTH];
extern float32_t olMagVect[SFRA_FREQ_LENGTH];
extern float32_t olPhaseVect[SFRA_FREQ_LENGTH];
extern float32_t freqVect[SFRA_FREQ_LENGTH];
#endif

//
//TODO  Control Variables
//

extern float32_t DAB_pwmFrequencyRef_Hz,DAB_pwmFrequencyPrev_Hz;
extern float32_t DAB_pwmFrequency_Hz;
extern float32_t DAB_pwmPeriodRef_pu;
extern float32_t DAB_pwmPeriod_pu,
DAB_pwmPeriodMin_pu,
DAB_pwmPeriodMax_pu,
DAB_pwmPeriodMax_ticks;
extern uint32_t DAB_pwmPeriod_ticks;

extern uint16_t DAB_revisionNumber;

//
// 1- Primary Side
//
extern float32_t DAB_iPrimSensed_Amps,
DAB_iPrimSensed_pu,
DAB_iPrimSensedOffset_pu,
DAB_iPrimSensedCalIntercept_pu,
DAB_iPrimSensedCalXvariable_pu;
extern EMAVG DAB_iPrimSensedAvg_pu;

extern float32_t DAB_iPrimTankSensed_Amps,
DAB_iPrimTankSensed_pu,
DAB_iPrimTankSensedOffset_pu,
DAB_iPrimTankSensedCalIntercept_pu,
DAB_iPrimTankSensedCalXvariable_pu;
extern EMAVG DAB_iPrimTankSensedAvg_pu;

extern float32_t DAB_vPrimSensed_pu,
DAB_vPrimSensedOffset_pu,
DAB_vPrimSensedCalXvariable_pu;
extern float32_t DAB_vPrimRef_Volts;
extern float32_t DAB_vPrimSensed_Volts;

extern float32_t DAB_vPrimRef_pu;
extern float32_t DAB_vPrimRefSlewed_pu;

extern float32_t DAB_iPrimRef_Amps;
extern float32_t DAB_iPrimRef_pu;
extern float32_t DAB_iPrimRefSlewed_pu;

extern float32_t DAB_iEfuseSensed_pu;
extern float32_t DAB_iEfuseSensed_Amps;

extern float32_t DAB_pwmDutyPrimRef_pu;
extern float32_t DAB_pwmDutyPrim_pu;
extern uint32_t DAB_pwmDutyAPrim_ticks;
extern uint32_t DAB_pwmDutyBPrim_ticks;

extern float32_t DAB_pwmDeadBandREDPrimRef_ns;
extern uint32_t DAB_pwmDeadBandREDPrim_ticks;

extern float32_t DAB_pwmDeadBandFEDPrimRef_ns;
extern uint32_t DAB_pwmDeadBandFEDPrim_ticks;

extern float32_t DAB_pwmPhaseShiftPrimSecRef_pu;
extern float32_t DAB_pwmPhaseShiftPrimSec_pu;
extern float32_t DAB_pwmPhaseShiftPrimSec_ns;
extern int32_t DAB_pwmPhaseShiftPrimSec_ticks;
extern int16_t DAB_pwmPhaseShiftPrimSec_countDirection;

extern uint16_t DAB_pwmPhaseShiftPrimSec_HiResticks;

extern uint16_t DAB_phaseSyncPrimToSecCountDirection;

extern uint16_t DAB_pwmPhaseShiftP1_P2_HiResticks;
extern uint16_t DAB_pwmPhaseShiftP1_S1_HiResticks;
extern uint16_t DAB_pwmPhaseShiftP1_S2_HiResticks;

extern uint16_t DAB_phaseSyncP1_P2CountDirection;
extern uint16_t DAB_phaseSyncP1_S1CountDirection;
extern uint16_t DAB_phaseSyncP1_S2CountDirection;

extern float32_t DAB_pwmEPSAlphaP_pu;
extern uint16_t DAB_pwmEPSAlphaP_ns;
extern float32_t DAB_pwmEPSAlphaS_pu;
extern uint16_t DAB_pwmEPSAlphaS_ns;

extern float32_t DAB_pwmEPSPhaseShift_P1_P2_ns;
extern float32_t DAB_pwmEPSPhaseShift_P1_S1_ns;
extern float32_t DAB_pwmEPSPhaseShift_P1_S2_ns;

extern float32_t DAB_pwmEPSAlphaPRef_pu;
extern float32_t DAB_pwmEPSAlphaSRef_pu;
extern float32_t DAB_pwmEPSAlphaPRef_ns;
extern float32_t DAB_pwmEPSAlphaSRef_ns;

extern int32_t DAB_pwmEPSPhaseShift_P1_P2_ticks;
extern int32_t DAB_pwmEPSPhaseShift_P1_S1_ticks;
extern int32_t DAB_pwmEPSPhaseShift_P1_S2_ticks;

//
// 2-Secondary side (Battery)
//
extern float32_t DAB_iSecSensed_Amps,
DAB_iSecSensed_pu,
DAB_iSecSensedOffset_pu,
DAB_iSecSensedCalIntercept_pu,
DAB_iSecSensedCalXvariable_pu;
extern EMAVG DAB_iSecSensedAvg_pu;

extern float32_t DAB_iSecRef_Amps;
extern float32_t DAB_iSecRef_pu,
DAB_iSecRefSlewed_pu;

extern float32_t DAB_vSecSensed_Volts,
DAB_vSecSensed_pu,
DAB_vSecSensedOffset_pu,
DAB_vSecSensedCalXvariable_pu;

extern float32_t DAB_vSecRef_Volts,
DAB_vSecRef_pu,
DAB_vSecRefSlewed_pu;

extern float32_t DAB_vBatSensed_Volts,
DAB_vBatSensed_pu,
DAB_vBatSensedOffset_pu,
DAB_vBatSensedCalXvariable_pu;

extern float32_t DAB_iSecTankSensed_Amps,
DAB_iSecTankSensed_pu,
DAB_iSecTankSensedOffset_pu,
DAB_iSecTankSensedCalIntercept_pu,
DAB_iSecTankSensedCalXvariable_pu;
extern EMAVG DAB_iSecTankSensedAvg_pu;

extern float32_t DAB_pwmDutySecRef_pu;
extern float32_t DAB_pwmDutySec_pu;
extern uint32_t DAB_pwmDutyASec_ticks;
extern uint32_t DAB_pwmDutyBSec_ticks;

extern float32_t DAB_pwmDeadbandREDSec_ns;
extern uint16_t DAB_pwmDeadbandREDSec_ticks;

extern float32_t DAB_pwmDeadBandFEDSec_ns;
extern uint16_t DAB_pwmDeadbandFEDSec_ticks;

extern float32_t DAB_pwmDeadBandREDSecRef_ns;
extern uint32_t DAB_pwmDeadBandREDSec_ticks;

extern float32_t DAB_pwmDeadBandFEDSecRef_ns;
extern uint32_t DAB_pwmDeadBandFEDSec_ticks;

//
// Flags for clearing trips and closing the loops
//
extern int32_t DAB_closeGiLoop;
extern int32_t DAB_closeGvLoop;
extern int32_t DAB_clearTrip;

//Flags for Enabling Relay and Fan

extern int32_t DAB_enableRelay;
extern int32_t DAB_enableFan;

#ifndef __TMS320C28XX_CLA__

//
// datalogger
//
extern DLOG_4CH DAB_dLog1;
extern float32_t DAB_dBuff1[100],
DAB_dBuff2[100],
DAB_dBuff3[100],
DAB_dBuff4[100];
extern float32_t DAB_dVal1,
DAB_dVal2,
DAB_dVal3,
DAB_dVal4;
extern float32_t DAB_dlogTrigger;

extern SFRA_F32 sfra1;

#endif


//*****************************************************************************
//
// the function prototypes
//
//*****************************************************************************

#pragma FUNC_ALWAYS_INLINE(DAB_readSensedSignals)
static inline void DAB_readSensedSignals()
{
    DAB_iPrimSensed_pu =  ((float32_t)DAB_IPRIM_ADCREAD *
            DAB_ADC_PU_SCALE_FACTOR
            - DAB_iPrimSensedOffset_pu) * (-2.0f);

    DAB_iPrimTankSensed_pu =  ((float32_t)DAB_IPRIM_TANK_ADCREAD
            * DAB_ADC_PU_SCALE_FACTOR
            - DAB_iPrimTankSensedOffset_pu) * 2.0;
    DAB_iSecTankSensed_pu =  ((float32_t)DAB_ISEC_TANK_ADCREAD *
            DAB_ADC_PU_SCALE_FACTOR
            - DAB_iSecTankSensedOffset_pu) * (-2.0f);

    DAB_vPrimSensed_pu =  ((float32_t)DAB_VPRIM_ADCREAD *
            DAB_ADC_PU_SCALE_FACTOR
            -DAB_vPrimSensedOffset_pu) *(2.0f);

    DAB_iEfuseSensed_pu =  ( (float32_t)DAB_I_EFUSE_ADCREAD *
            DAB_ADC_PU_SCALE_FACTOR);

    DAB_vSecSensed_pu = (float32_t)((int32_t)
            SDFM_getFilterData(DAB_VSEC_SDFM_BASE,
                               DAB_VSEC_SDFM_FILTER)*DAB_SDFM_PU_SCALE_FACTOR);

    DAB_iSecSensed_pu = (float32_t)((int32_t)
            SDFM_getFilterData(DAB_ISEC_SDFM_BASE,
                               DAB_ISEC_SDFM_FILTER)*DAB_SDFM_PU_SCALE_FACTOR)*(-1.0f);

    DAB_vBatSensed_pu = (float32_t)((int32_t)
            SDFM_getFilterData(DAB_VBATT_SDFM_BASE,
                               DAB_VBATT_SDFM_FILTER)*DAB_SDFM_PU_SCALE_FACTOR);

    /* Calibration not used at the moment
    DAB_iPrimSensed_pu = (DAB_iPrimSensed_pu *
            DAB_iPrimSensedCalXvariable_pu) +
                    DAB_iPrimSensedCalIntercept_pu;
    DAB_iPrimTankSensed_pu = (DAB_iPrimTankSensed_pu *
            DAB_iPrimTankSensedCalXvariable_pu) +
                    DAB_iPrimTankSensedCalIntercept_pu;
    DAB_vPrimSensed_pu = DAB_vPrimSensed_pu *
            DAB_vPrimSensedCalXvariable_pu +
            DAB_vPrimSensedOffset_pu;
    DAB_vSecSensed_pu = DAB_vSecSensed_pu *
            DAB_vSecSensedCalXvariable_pu +
            DAB_vSecSensedOffset_pu;
     */

}

#pragma FUNC_ALWAYS_INLINE(DAB_calculatePWMDutyPeriodPhaseShiftTicks)
static inline void DAB_calculatePWMDutyPeriodPhaseShiftTicks(void)
{
    uint32_t temp;
    //
    // Calculation for the period is done in high resolution
    // as it is used by the phase shift variable in high resolution
    //
    temp = ((uint32_t)(((float32_t)(DAB_pwmPeriod_pu *
            DAB_pwmPeriodMax_ticks) *
            (float32_t)65536.0)))>> 1;

    DAB_pwmPeriod_ticks = temp & 0xFFFFFF00;

    //
    // In high resolution phase shift,high resolution duty is not available
    // when using HRCFG.CTLMODE as 1 but the calculation below calculates the
    // CMPAHR value, it's easier to do so as the period ticks are in high
    // resolution format
    //
    DAB_pwmDutyAPrim_ticks = (uint32_t)((float32_t)DAB_pwmPeriod_ticks *
            (float32_t)
            (1.0f - fabsf(DAB_pwmDutyPrim_pu)));

    DAB_pwmDutyASec_ticks = (uint32_t)((float32_t)DAB_pwmPeriod_ticks *
            (float32_t)
            (1.0f - fabsf(DAB_pwmDutySec_pu)));

    //
    // the below is to make sure CMPAHR is never 0x00,
    //
    if((DAB_pwmDutyAPrim_ticks & 0x00FF00) == 0)
    {
        DAB_pwmDutyAPrim_ticks = DAB_pwmDutyAPrim_ticks | 0x000100;
    }

    if((DAB_pwmDutyASec_ticks & 0x00FF00) == 0)
    {
        DAB_pwmDutyASec_ticks = DAB_pwmDutyASec_ticks | 0x000100;
    }

    //
    // If EPS is enabled, subtract half the added delay (alpha p or alpha S) to get the fundamental phase shift.
    //
    if(DAB_pwmSwState.pwmSwState == pwmSwState_extendedPhaseShiftControl){

        float32_t phi_pu = DAB_pwmPhaseShiftPrimSec_pu - ((DAB_pwmEPSAlphaP_pu + DAB_pwmEPSAlphaS_pu) / 2);

        DAB_pwmEPSPhaseShift_P1_P2_ns = DAB_pwmEPSAlphaP_pu *
                ((float32_t)1.0 / DAB_pwmFrequency_Hz) *
                (1 / ONE_NANO_SEC);

        DAB_pwmEPSPhaseShift_P1_P2_ticks =
                (int32_t)((float32_t)DAB_pwmEPSPhaseShift_P1_P2_ns *
                        DAB_PWMSYSCLOCK_FREQ_HZ * ONE_NANO_SEC *
                        TWO_RAISED_TO_THE_POWER_SIXTEEN) - ((int32_t) 2 << 16);

        if(DAB_pwmEPSPhaseShift_P1_P2_ticks >= 0)
        {
            DAB_phaseSyncP1_P2CountDirection = EPWM_COUNT_MODE_DOWN_AFTER_SYNC;
            //
            // DAB_pwmPhaseShiftPrimSec_ticks has the correct value already
            //
        }
        else
        {
            DAB_phaseSyncP1_P2CountDirection =  EPWM_COUNT_MODE_UP_AFTER_SYNC;
            DAB_pwmEPSPhaseShift_P1_P2_ticks = DAB_pwmEPSPhaseShift_P1_P2_ticks * -1;

            DAB_pwmPhaseShiftP1_P2_HiResticks =  ((uint16_t) 0xFF - ((uint16_t)
                    (DAB_pwmEPSPhaseShift_P1_P2_ticks & 0x0000FFFF) >> 8));

            DAB_pwmEPSPhaseShift_P1_P2_ticks =
                    ((DAB_pwmEPSPhaseShift_P1_P2_ticks & 0xFFFF0000) + 0x10000) +
                    (DAB_pwmPhaseShiftP1_P2_HiResticks << 8);
        }


        DAB_pwmEPSPhaseShift_P1_S1_ns = (phi_pu + DAB_pwmEPSAlphaP_pu) *
                ((float32_t)1.0 / DAB_pwmFrequency_Hz) *
                (1 / ONE_NANO_SEC);

        DAB_pwmEPSPhaseShift_P1_S1_ticks =
                (int32_t)((float32_t)DAB_pwmEPSPhaseShift_P1_S1_ns *
                        DAB_PWMSYSCLOCK_FREQ_HZ * ONE_NANO_SEC *
                        TWO_RAISED_TO_THE_POWER_SIXTEEN) - ((int32_t)2 << 16);

        if(DAB_pwmEPSPhaseShift_P1_S1_ticks >= 0)
        {
            DAB_phaseSyncP1_S1CountDirection = EPWM_COUNT_MODE_DOWN_AFTER_SYNC;
            //
            // DAB_pwmPhaseShiftPrimSec_ticks has the correct value already
            //
        }
        else
        {
            DAB_phaseSyncP1_S1CountDirection =  EPWM_COUNT_MODE_UP_AFTER_SYNC;
            DAB_pwmEPSPhaseShift_P1_S1_ticks = DAB_pwmEPSPhaseShift_P1_S1_ticks * -1;

            DAB_pwmPhaseShiftP1_S1_HiResticks =  ((uint16_t) 0xFF - ((uint16_t)
                    (DAB_pwmEPSPhaseShift_P1_S1_ticks & 0x0000FFFF)>>8));

            DAB_pwmEPSPhaseShift_P1_S1_ticks =
                    ((DAB_pwmEPSPhaseShift_P1_S1_ticks & 0xFFFF0000) + 0x10000) +
                    (DAB_pwmPhaseShiftP1_S1_HiResticks << 8);
        }

        DAB_pwmEPSPhaseShift_P1_S2_ns = (phi_pu + DAB_pwmEPSAlphaP_pu + DAB_pwmEPSAlphaS_pu) *
                ((float32_t)1.0 / DAB_pwmFrequency_Hz) *
                (1 / ONE_NANO_SEC);

        DAB_pwmEPSPhaseShift_P1_S2_ticks =
                (int32_t)((float32_t)DAB_pwmEPSPhaseShift_P1_S2_ns *
                        DAB_PWMSYSCLOCK_FREQ_HZ * ONE_NANO_SEC *
                        TWO_RAISED_TO_THE_POWER_SIXTEEN) - ((int32_t)2 << 16);

        if(DAB_pwmEPSPhaseShift_P1_S2_ticks >= 0)
        {
            DAB_phaseSyncP1_S2CountDirection = EPWM_COUNT_MODE_DOWN_AFTER_SYNC;
            //
            // DAB_pwmPhaseShiftPrimSec_ticks has the correct value already
            //
        }
        else
        {
            DAB_phaseSyncP1_S2CountDirection =  EPWM_COUNT_MODE_UP_AFTER_SYNC;
            DAB_pwmEPSPhaseShift_P1_S2_ticks = DAB_pwmEPSPhaseShift_P1_S2_ticks * -1;

            DAB_pwmPhaseShiftP1_S2_HiResticks =  ((uint16_t) 0xFF - ((uint16_t)
                    (DAB_pwmEPSPhaseShift_P1_S2_ticks & 0x0000FFFF) >> 8));

            DAB_pwmEPSPhaseShift_P1_S2_ticks =
                    ((DAB_pwmEPSPhaseShift_P1_S2_ticks & 0xFFFF0000) + 0x10000) +
                    (DAB_pwmPhaseShiftP1_S2_HiResticks << 8);
        }
    }
    else
    {
        //
        // first the phase shift in pu is converter to ns
        // this is done for better debug and user friendliness
        //
        DAB_pwmEPSPhaseShift_P1_S1_ns = DAB_pwmPhaseShiftPrimSec_pu *
                ((float32_t)1.0 / DAB_pwmFrequency_Hz) *
                (1 / ONE_NANO_SEC);

        //
        // next this ns is simply converted to ticks
        //
        DAB_pwmEPSPhaseShift_P1_S1_ticks =
                (int32_t)((float32_t)DAB_pwmEPSPhaseShift_P1_S1_ns *
                        DAB_PWMSYSCLOCK_FREQ_HZ * ONE_NANO_SEC *
                        TWO_RAISED_TO_THE_POWER_SIXTEEN) - ((int32_t)2 << 16);

        //
        // due to the delay line implementation depending on whether it is
        // a phase delay or an advance we need to adjust the
        // HR phase shift ticks calculations
        //
        if(DAB_pwmEPSPhaseShift_P1_S1_ticks >= 0)
        {
            DAB_phaseSyncP1_S1CountDirection = EPWM_COUNT_MODE_DOWN_AFTER_SYNC;

            //
            // DAB_pwmPhaseShiftPrimSec_ticks has the correct value already
            //
        }
        else
        {
            DAB_phaseSyncP1_S1CountDirection =  EPWM_COUNT_MODE_UP_AFTER_SYNC;
            DAB_pwmEPSPhaseShift_P1_S1_ticks = DAB_pwmEPSPhaseShift_P1_S1_ticks * -1;

            DAB_pwmPhaseShiftP1_S1_HiResticks =  ((uint16_t) 0xFF - ((uint16_t)
                    (DAB_pwmEPSPhaseShift_P1_S1_ticks & 0x0000FFFF) >> 8));

            DAB_pwmEPSPhaseShift_P1_S1_ticks =
                    ((DAB_pwmEPSPhaseShift_P1_S1_ticks & 0xFFFF0000) + 0x10000) +
                    (DAB_pwmPhaseShiftP1_S1_HiResticks << 8);
        }

        DAB_pwmEPSPhaseShift_P1_P2_ticks = 261888; // Hardcoded offset, equivalent to the phase shift in ticks for input of 0.0ns
        DAB_phaseSyncP1_P2CountDirection = EPWM_COUNT_MODE_UP_AFTER_SYNC; // Hard coded to correct offset
        DAB_pwmEPSPhaseShift_P1_S2_ticks = DAB_pwmEPSPhaseShift_P1_S1_ticks;
        DAB_phaseSyncP1_S2CountDirection = DAB_phaseSyncP1_S1CountDirection;
    }
    DAB_pwmPhaseShiftPrimSec_ns = DAB_pwmEPSPhaseShift_P1_S1_ns; //just for gui
}


#pragma FUNC_ALWAYS_INLINE(DAB_calculatePWMDeadBandPrimTicks)
static inline void DAB_calculatePWMDeadBandPrimTicks(void)
{
    uint32_t ticks;
    //
    // 65536 denotes 2^16, 0.000000001 for ns
    // 2.0f is needed due to half-cycle clocking mode 
    //
    ticks = ((uint32_t)(DAB_pwmDeadBandREDPrimRef_ns *
            (float32_t)65536 * ((float32_t)0.000000001) *
            DAB_PWMSYSCLOCK_FREQ_HZ * 2.0f));
    DAB_pwmDeadBandREDPrim_ticks = ( ticks & 0xFFFFFE00);

    ticks = ((uint32_t)(DAB_pwmDeadBandFEDPrimRef_ns *
            (float32_t)65536 * ((float32_t)0.000000001) *
            DAB_PWMSYSCLOCK_FREQ_HZ * 2.0f));
    DAB_pwmDeadBandFEDPrim_ticks = ( ticks & 0xFFFFFE00);

}

#pragma FUNC_ALWAYS_INLINE(DAB_calculatePWMDeadBandSecTicks)
static inline void DAB_calculatePWMDeadBandSecTicks(void)
{
    uint32_t ticks;

    //
    // 65536 denotes 2^16, 0.000000001 for ns
    // 2.0f is needed due to half-cycle clocking mode 
    //
    ticks = ((uint32_t)(DAB_pwmDeadBandREDSecRef_ns * (float32_t)65536 *
            ((float32_t)0.000000001) * DAB_PWMSYSCLOCK_FREQ_HZ * 2.0f));
    DAB_pwmDeadBandREDSec_ticks = ( ticks & 0xFFFFFE00);

    ticks = ((uint32_t)(DAB_pwmDeadBandFEDSecRef_ns * (float32_t)65536 *
            ((float32_t)0.000000001) * DAB_PWMSYSCLOCK_FREQ_HZ * 2.0f));
    DAB_pwmDeadBandFEDSec_ticks = ( ticks & 0xFFFFFE00);

}

#pragma FUNC_ALWAYS_INLINE(EPWM_enablePhaseShiftLoad)
#pragma FUNC_ALWAYS_INLINE(DAB_runISR1)
static inline void DAB_runISR1()
{
    //
    // Read Current and Voltage Measurements
    //

    float32_t temp1, temp2, temp3;

    DAB_readSensedSignals();

    if(DAB_clearTrip == 1)
    {
        DAB_HAL_setPWMEnableGPIO();
        PWM_HAL_clearAllTripFlags(DAB_PRIM_LEG1_PWM_BASE);
        PWM_HAL_clearAllTripFlags(DAB_PRIM_LEG2_PWM_BASE);
        PWM_HAL_clearAllTripFlags(DAB_SEC_LEG1_PWM_BASE);
        PWM_HAL_clearAllTripFlags(DAB_SEC_LEG2_PWM_BASE);

        DAB_clearTrip = 0;
    }

#if DAB_POWER_FLOW == DAB_POWER_FLOW_PRIM_SEC


    if(DAB_closeGvLoop == 1)
    {
#if DAB_SFRA_TYPE == DAB_SFRA_VOLTAGE

        DAB_gvError =  (DAB_SFRA_INJECT(DAB_vSecRefSlewed_pu) - \
                DAB_vSecSensed_pu);
#else
        DAB_gvError = (DAB_vSecRefSlewed_pu - DAB_vSecSensed_pu);
#endif

        DAB_gvOut = DAB_GV_RUN(&DAB_gv, DAB_gvError);

        //Limit the phase shift to under 0.1 as a safety precaution - need to be
        // adjusted based on operating conditions
        //  negative phase shift is necessary for light load conditions and lower output voltages
        if (DAB_gvOut > 0.13f)
        {
            DAB_gvOut = 0.13f;
        }
        if  (DAB_gvOut < -0.05f)
        {
            DAB_gvOut = -0.05f;
        }
        DAB_pwmPhaseShiftPrimSec_pu =  DAB_gvOut;
    }

    else if(DAB_closeGiLoop == 1)
    {
        // Run PI Loop
#if DAB_SFRA_TYPE == DAB_SFRA_CURRENT
        DAB_giOut =
                DAB_GI_RUN(&DAB_gi,DAB_SFRA_INJECT(DAB_iSecRefSlewed_pu),
                           DAB_iSecSensed_pu);
#else
        DAB_giOut =
                DAB_GI_RUN(&DAB_gi,DAB_iSecRefSlewed_pu,
                           DAB_iSecSensed_pu);
#endif
        // Limit the phase shift to under 0.1 as a safety precaution - -
        // need to be adjusted based on operating conditions
        // negative phase shift is necessary for light load conditions and lower output voltages
        if (DAB_giOut > 0.13f)
        {
            DAB_giOut = 0.13f;
        }
        if  (DAB_giOut < -0.05f)
        {
            DAB_giOut = -0.05f;
        }
        DAB_pwmPhaseShiftPrimSec_pu =  DAB_giOut;
    }

#elif DAB_POWER_FLOW == DAB_POWER_FLOW_SEC_PRI
    if(DAB_closeGvLoop == 1)
    {

#if DAB_SFRA_TYPE == DAB_SFRA_VOLTAGE

        DAB_gvError =  (DAB_SFRA_INJECT(DAB_vPrimRefSlewed_pu) - \
                DAB_vPrimSensed_pu);
#else
        DAB_gvError = (DAB_vPrimRefSlewed_pu - DAB_vPrimSensed_pu);
#endif

        DAB_gvOut = DAB_GV_RUN(&DAB_gv, DAB_gvError);

        //Limit the phase shift to under 0.1 as a safety precaution - need to be
        // adjusted based on operating conditions
        //  negative phase shift is necessary for light load conditions and lower output voltages
        if (DAB_gvOut > 0.13f)
        {
            DAB_gvOut = 0.13f;
        }
        if  (DAB_gvOut < -0.05f)
        {
            DAB_gvOut = -0.05f;
        }
        DAB_pwmPhaseShiftPrimSec_pu =  -(DAB_gvOut);
    }

    else if(DAB_closeGiLoop == 1)
    {

        // Run PI Loop
#if DAB_SFRA_TYPE == DAB_SFRA_CURRENT
        DAB_giOut =
                DAB_GI_RUN(&DAB_gi,DAB_SFRA_INJECT(DAB_iPrimRefSlewed_pu),
                           DAB_iPrimSensed_pu);
#else
        DAB_giOut =
                DAB_GI_RUN(&DAB_gi,DAB_iPrimRefSlewed_pu,
                           DAB_iPrimSensed_pu);
#endif




        // Limit the phase shift to under 0.13 as a safety precaution - -
        // need to be adjusted based on operating conditions
        // negative phase shift is necessary for light load conditions and lower output voltages
        if (DAB_giOut > 0.05f)
        {
            DAB_giOut = 0.05f;
        }
        if  (DAB_giOut < -0.13f)
        {
            DAB_giOut = -0.13f;
        }
        DAB_pwmPhaseShiftPrimSec_pu =  DAB_giOut;

    }
#endif

    else
    {
        DAB_gvPartialComputedValue = DAB_pwmPeriod_pu;
#if DAB_INCR_BUILD==1 && DAB_SFRA_TYPE != DAB_SFRA_DISABLED

        DAB_pwmPeriod_pu = DAB_pwmPeriodRef_pu;

#if DAB_SFRA_TYPE == DAB_SFRA_VOLTAGE
        //Inverting SFRA injection since increase in phase shift will lead to decrease in primary side voltage for backwards power flow

        temp1 = DAB_SFRA_INJECT(DAB_pwmPhaseShiftPrimSecRef_pu);

        if(temp1 == DAB_pwmPhaseShiftPrimSecRef_pu){
            DAB_pwmPhaseShiftPrimSec_pu = temp1;
        }
        else{
            temp2 = temp1 - DAB_pwmPhaseShiftPrimSecRef_pu;
            temp3 = - temp2;
            DAB_pwmPhaseShiftPrimSec_pu = DAB_pwmPhaseShiftPrimSecRef_pu + temp3;
        }
#else
        DAB_pwmPhaseShiftPrimSec_pu = DAB_SFRA_INJECT(DAB_pwmPhaseShiftPrimSecRef_pu);

#endif

#else
        DAB_pwmPeriod_pu = DAB_pwmPeriodRef_pu;
        //Limit change in phase shift if controlled manually

        if(DAB_pwmPhaseShiftPrimSec_pu - DAB_pwmPhaseShiftPrimSecRef_pu > 0.0000001f || DAB_pwmPhaseShiftPrimSec_pu - DAB_pwmPhaseShiftPrimSecRef_pu < - 0.0000001f )
        {
            if(DAB_pwmPhaseShiftPrimSec_pu < DAB_pwmPhaseShiftPrimSecRef_pu){
                DAB_pwmPhaseShiftPrimSec_pu += 0.0000001f;
            }
            else{
                DAB_pwmPhaseShiftPrimSec_pu -= 0.0000001f;
            }
        }
        else{
            DAB_pwmPhaseShiftPrimSec_pu = DAB_pwmPhaseShiftPrimSecRef_pu;
        }

#endif
        if(DAB_pwmPeriod_pu < DAB_pwmPeriodMin_pu)
        {
            DAB_pwmPeriod_pu = DAB_pwmPeriodMin_pu;
        }
        else if(DAB_pwmPeriod_pu > 1.0f)
        {
            DAB_pwmPeriod_pu = 1.0f;
        }
    }

    DAB_pwmFrequency_Hz = (DAB_PWMSYSCLOCK_FREQ_HZ /
            (DAB_pwmPeriod_pu *
                    DAB_pwmPeriodMax_ticks));

    DAB_pwmDutyPrim_pu = DAB_pwmDutyPrimRef_pu;
    DAB_pwmDutySec_pu = DAB_pwmDutySecRef_pu;

    //Calculate Reference values for AlphaP and AlphaS
    if(DAB_pwmSwState.pwmSwState == pwmSwState_extendedPhaseShiftControl)
    {
        if(DAB_closeGvLoop == 1)
        {
            float32_t m = 1.6f * DAB_vSecSensed_Volts/DAB_vPrimSensed_Volts;
            if(m > 0.5f && m < 1.0f)
            {

                DAB_pwmEPSAlphaPRef_pu = (1.0f - m)/2.0f;
                DAB_pwmEPSAlphaSRef_pu  = 0.0f;

            }
            else if(m > 1.0f && m < 2.0f)
            {

                DAB_pwmEPSAlphaSRef_pu = 0.5f - (0.5f/m);
                DAB_pwmEPSAlphaPRef_pu  = 0.0f;
            }
        }

        if(DAB_closeGiLoop == 1)
        {
            float32_t m = 1.6f * DAB_vSecSensed_Volts/DAB_vPrimSensed_Volts;
            if(m > 0.5f && m < 1.0f)
            {

                DAB_pwmEPSAlphaPRef_pu = (1.0f - m)/2.0f;
                DAB_pwmEPSAlphaSRef_pu  = 0.0f;

            }
            else if(m > 1.0f && m < 2.0f)
            {

                DAB_pwmEPSAlphaSRef_pu = 0.5f - (0.5f/m);
                DAB_pwmEPSAlphaPRef_pu  = 0.0f;
            }
        }
        if(DAB_pwmEPSAlphaP_pu < DAB_pwmEPSAlphaPRef_pu){
            DAB_pwmEPSAlphaP_pu += 0.0000001f;
        }
        else if(DAB_pwmEPSAlphaP_pu > DAB_pwmEPSAlphaPRef_pu){
            DAB_pwmEPSAlphaP_pu -= 0.0000001f;
        }
        if(DAB_pwmEPSAlphaS_pu < DAB_pwmEPSAlphaSRef_pu){
            DAB_pwmEPSAlphaS_pu += 0.0000001f;
        }
        else if(DAB_pwmEPSAlphaS_pu > DAB_pwmEPSAlphaSRef_pu){
            DAB_pwmEPSAlphaS_pu -= 0.0000001f;
        }
    }
    else
    {
        DAB_pwmEPSAlphaPRef_pu = 0.0f;
        DAB_pwmEPSAlphaSRef_pu = 0.0f;

        if(DAB_pwmEPSAlphaP_pu < DAB_pwmEPSAlphaPRef_pu)
        {
            DAB_pwmEPSAlphaP_pu += 0.0000001f;
        }
        else if(DAB_pwmEPSAlphaP_pu > DAB_pwmEPSAlphaPRef_pu)
        {
            DAB_pwmEPSAlphaP_pu -= 0.0000001f;
        }
        if(DAB_pwmEPSAlphaS_pu < DAB_pwmEPSAlphaSRef_pu)
        {
            DAB_pwmEPSAlphaS_pu += 0.0000001f;
        }
        else if(DAB_pwmEPSAlphaS_pu > DAB_pwmEPSAlphaSRef_pu)
        {
            DAB_pwmEPSAlphaS_pu -= 0.0000001f;
        }
    }

    DAB_calculatePWMDutyPeriodPhaseShiftTicks();

    DAB_HAL_updatePWMDutyPeriodPhaseShift(DAB_pwmPeriod_ticks,
                                          DAB_pwmDutyAPrim_ticks,
                                          DAB_pwmDutyASec_ticks,
                                          DAB_pwmEPSPhaseShift_P1_P2_ticks,
                                          DAB_phaseSyncP1_P2CountDirection,
                                          DAB_pwmEPSPhaseShift_P1_S1_ticks,   
                                          DAB_phaseSyncP1_S1CountDirection,
                                          DAB_pwmEPSPhaseShift_P1_S2_ticks,
                                          DAB_phaseSyncP1_S2CountDirection
    ); 

    DAB_calculatePWMDeadBandPrimTicks();
    DAB_calculatePWMDeadBandSecTicks();

    DAB_HAL_updatePWMDeadBandPrim(DAB_pwmDeadBandREDPrim_ticks,
                                  DAB_pwmDeadBandFEDPrim_ticks);
    DAB_HAL_updatePWMDeadBandSec(DAB_pwmDeadBandREDSec_ticks,
                                 DAB_pwmDeadBandFEDSec_ticks);

#if DAB_SFRA_TYPE != DAB_SFRA_DISABLED
#if DAB_POWER_FLOW == DAB_POWER_FLOW_PRIM_SEC
#if DAB_SFRA_TYPE == DAB_SFRA_CURRENT
    DAB_SFRA_COLLECT((float32_t *)&DAB_pwmPhaseShiftPrimSec_pu,
                     (float32_t *)&DAB_iSecSensed_pu);
#else
    DAB_SFRA_COLLECT((float32_t *)&DAB_pwmPhaseShiftPrimSec_pu ,
                     (float32_t *)&DAB_vSecSensed_pu);
#endif
#else
#if DAB_SFRA_TYPE == DAB_SFRA_CURRENT
    DAB_SFRA_COLLECT((float32_t *)&DAB_pwmPhaseShiftPrimSec_pu,
                     (float32_t *)&DAB_iPrimSensed_pu);
#else
    if(DAB_closeGvLoop){
        DAB_SFRA_COLLECT((float32_t *)&DAB_pwmPhaseShiftPrimSec_pu ,
                         (float32_t *)&DAB_vPrimSensed_pu);
    }//SAFRA Inverting is only necessary for open loop testing
    else{
        DAB_SFRA_COLLECT((float32_t *)&temp1 ,
                         (float32_t *)&DAB_vPrimSensed_pu);
    }
#endif
#endif
#endif
    //
    //    Connect inputs of the Datalogger module / Not used
    //
#ifndef __TMS320C28XX_CLA__
#if INCR_BUILD == 1

#elif INCR_BUILD == 2
    DAB_dVal1 = DAB_closeGvLoop;
    DAB_dVal2 = DAB_pwmPeriodWithInjection_pu;
    DAB_dVal3 = DAB_vSecRef_pu;
    DAB_dVal4 = DAB_vSecSensed_pu;
#else

#endif

#endif

    DAB_HAL_clearISR1PeripheralInterruptFlag();

}


#ifdef __cplusplus
}
#endif                                  /* extern "C" */


#endif
