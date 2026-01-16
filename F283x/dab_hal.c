//#############################################################################
//
// FILE:  dab_hal.c
//
// TITLE: solution hardware abstraction layer,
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

#include <dab_hal.h>

//
// Global variables used that are applicable to this board
//
// Global variable used by the SFO library
// Result can be used for all HRPWM channels
// This variable is also copied to HRMSTEP
// register by SFO(0) function.
//
int16_t MEP_ScaleFactor;


volatile uint32_t ePWM[9] = {0,
                             EPWM1_BASE,
                             EPWM2_BASE,
                             EPWM3_BASE,
                             EPWM4_BASE,
                             EPWM5_BASE,
                             EPWM6_BASE,
                             EPWM7_BASE,
                             EPWM8_BASE};

//
//  This routine sets up the basic device configuration such as initializing PLL
//  CPU timers and copying code from FLASH to RAM
//
void DAB_HAL_setupDevice(void)
{

    //
    // Initialize device clock and peripherals
    //
    Device_init();

    //
    // Disable pin locks and enable internal pull-ups.
    //
    Device_initGPIO();

    //
    // Initialize PIE and clear PIE registers. Disables CPU interrupts.
    //
    Interrupt_initModule();

    //
    // Initialize the PIE vector table with pointers to the shell Interrupt
    // Service Routines (ISR).
    //
    Interrupt_initVectorTable();

    //
    // initialize CPU timers
    // Initialize timer period to rate at which they will be used
    // to slice of task
    // TASK A FREQUENCY
    //
    CPUTimer_setPeriod(DAB_TASKA_CPUTIMER_BASE,
                       DEVICE_SYSCLK_FREQ / DAB_TASKA_FREQ);

    //
    // TASK B FREQUENCY
    //
    CPUTimer_setPeriod(DAB_TASKB_CPUTIMER_BASE,
                       DEVICE_SYSCLK_FREQ / DAB_TASKB_FREQ);

    //
    // TASK C FREQUENCY
    //
    CPUTimer_setPeriod(DAB_TASKC_CPUTIMER_BASE,
                       DEVICE_SYSCLK_FREQ / DAB_TASKC_FREQ);

    //
    // Initialize pre-scale counter to divide by 1 (SYSCLKOUT)
    //
    CPUTimer_setPreScaler(DAB_TASKA_CPUTIMER_BASE, 0);

    //
    // Initialize pre-scale counter to divide by 1 (SYSCLKOUT)
    //
    CPUTimer_setPreScaler(DAB_TASKB_CPUTIMER_BASE, 0);

    //
    // Initialize pre-scale counter to divide by 1 (SYSCLKOUT)
    //
    CPUTimer_setPreScaler(DAB_TASKC_CPUTIMER_BASE, 0);

    //
    // Make sure timer is stopped
    //
    CPUTimer_stopTimer(DAB_TASKA_CPUTIMER_BASE);
    CPUTimer_stopTimer(DAB_TASKB_CPUTIMER_BASE);
    CPUTimer_stopTimer(DAB_TASKC_CPUTIMER_BASE);
    CPUTimer_setEmulationMode(DAB_TASKA_CPUTIMER_BASE,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    CPUTimer_setEmulationMode(DAB_TASKB_CPUTIMER_BASE,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    CPUTimer_setEmulationMode(DAB_TASKC_CPUTIMER_BASE,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);

    //
    // Reload all counter register with period value
    //
    CPUTimer_reloadTimerCounter(DAB_TASKA_CPUTIMER_BASE);
    CPUTimer_reloadTimerCounter(DAB_TASKB_CPUTIMER_BASE);
    CPUTimer_reloadTimerCounter(DAB_TASKC_CPUTIMER_BASE);

    CPUTimer_resumeTimer(DAB_TASKA_CPUTIMER_BASE);
    CPUTimer_resumeTimer(DAB_TASKB_CPUTIMER_BASE);
    CPUTimer_resumeTimer(DAB_TASKC_CPUTIMER_BASE);

}

//TODO over current protection
void DAB_HAL_setupCMPSS(uint32_t base1,
                        float32_t current_limit,
                        float32_t current_max_sense)
{
    //
    // Enable CMPSS1
    //
    CMPSS_enableModule(base1);

    //
    // Use VDDA as the reference for comparator DACs
    //
    CMPSS_configDAC(base1,
                    CMPSS_DACVAL_SYSCLK |
                    CMPSS_DACREF_VDDA |
                    CMPSS_DACSRC_SHDW);

    //
    //
    //
    CMPSS_setDACValueHigh(base1, 2048 + (int16_t)((float32_t)current_limit *
            (float32_t)2048.0f / (float32_t)current_max_sense));
    CMPSS_setDACValueLow(base1, 2048 - (int16_t)((float32_t)current_limit *
            (float32_t)2048.0f / (float32_t)current_max_sense));

    //
    // Make sure the asynchronous path compare high and low event
    // does not go to the OR gate with latched digital filter output
    // hence no additional parameter CMPSS_OR_ASYNC_OUT_W_FILT  is passed
    // comparator oputput is "not" inverted for high compare event
    //
    CMPSS_configHighComparator(base1, CMPSS_INSRC_DAC);

    //
    // Comparator output is inverted for for low compare event
    //
    CMPSS_configLowComparator(base1, CMPSS_INSRC_DAC | CMPSS_INV_INVERTED);	

    //
    // Filter for comparator outputs is configured, to avoid trips beacuse of noise.
    // Clock divider of 8 for sampling (15 MHz)
    // 30 samples are evaluated
    // if 20 out or 20 samples are high filter output goues high
    // This results in a delay of 1.3 us for OC Protection
    //	
    CMPSS_configFilterHigh(base1, 8, 30, 20);
    CMPSS_configFilterLow(base1, 8, 30, 20);

    //
    // Reset filter logic & start filtering
    //
    CMPSS_initFilterHigh(base1);
    CMPSS_initFilterLow(base1);

    //
    // Configure CTRIPOUT path
    //
    CMPSS_configOutputsHigh(base1, CMPSS_TRIP_FILTER | CMPSS_TRIP_FILTER);
    CMPSS_configOutputsLow(base1, CMPSS_TRIP_FILTER | CMPSS_TRIP_FILTER);

    //
    // Comparator hysteresis control , set to 2x typical value
    //
    CMPSS_setHysteresis(base1, 2);

    //
    // Clear the latched comparator events
    //
    CMPSS_clearFilterLatchHigh(base1);
    CMPSS_clearFilterLatchLow(base1);
}

// TODO Over voltage protection
void DAB_HAL_setupCMPSS_OV(uint32_t base1,
                           float32_t voltage_limit,
                           float32_t voltage_max_sense)
{
    //
    // Enable CMPSS1
    //
    CMPSS_enableModule(base1);

    //
    // Use VDDA as the reference for comparator DACs
    //
    CMPSS_configDAC(base1,
                    CMPSS_DACVAL_SYSCLK |
                    CMPSS_DACREF_VDDA |
                    CMPSS_DACSRC_SHDW);

    //
    // Primary voltage also uses 1.65V offset in this HW revision
    //
    CMPSS_setDACValueHigh(base1, 2048 + (int16_t)((float32_t)voltage_limit *
            (float32_t)2048.0f / (float32_t)voltage_max_sense));

    //
    // Make sure the asynchronous path compare high and low event
    // does not go to the OR gate with latched digital filter output
    // hence no additional parameter CMPSS_OR_ASYNC_OUT_W_FILT  is passed
    // comparator oputput is "not" inverted for high compare event
    //
    CMPSS_configHighComparator(base1, CMPSS_INSRC_DAC);

    //
    // Filter for comparator outputs is configured, to avoid trips beacuse of noise.
    // Clock divider of 100 for sampling (120kHz)
    // 30 samples are evaluated
    // if 20 out or 20 samples are high filter output goues high
    // This results in a delay of 16.7 us for OV Protection
    CMPSS_configFilterHigh(base1, 100, 30, 20);

    //
    // Reset filter logic & start filtering
    //
    CMPSS_initFilterHigh(base1);

    //
    // Configure CTRIPOUT path
    //
    CMPSS_configOutputsHigh(base1, CMPSS_TRIP_FILTER | CMPSS_TRIP_FILTER);

    //
    // Comparator hysteresis control , set to 2x typical value
    //
    CMPSS_setHysteresis(base1, 2);

    //
    // Clear the latched comparator events
    //
    CMPSS_clearFilterLatchHigh(base1);
}

void DAB_HAL_setupADC(void)
{

    ADC_setVREF(ADCA_BASE, ADC_REFERENCE_INTERNAL, ADC_REFERENCE_3_3V);
    ADC_setVREF(ADCB_BASE, ADC_REFERENCE_INTERNAL, ADC_REFERENCE_3_3V);
    ADC_setVREF(ADCC_BASE, ADC_REFERENCE_INTERNAL, ADC_REFERENCE_3_3V);

    ADC_setPrescaler(ADCA_BASE, ADC_CLK_DIV_2_0);
    ADC_setPrescaler(ADCB_BASE, ADC_CLK_DIV_2_0);
    ADC_setPrescaler(ADCC_BASE, ADC_CLK_DIV_2_0);

    ADC_enableConverter(ADCA_BASE);
    ADC_enableConverter(ADCB_BASE);
    ADC_enableConverter(ADCC_BASE);

    DEVICE_DELAY_US(1000);

    //
    // setup ADC conversions for current and voltage signals
    //
    // IPRIM
    //
    ADC_setupSOC(DAB_IPRIM_ADC_MODULE,
                 DAB_IPRIM_ADC_SOC_NO,
                 DAB_IPRIM_ADC_TRIG_SOURCE,
                 DAB_IPRIM_ADC_PIN,
                 DAB_IPRIM_ADC_ACQPS_SYS_CLKS);

    //
    // ISEC TANK
    //
    ADC_setupSOC(DAB_ISEC_TANK_ADC_MODULE,
                 DAB_ISEC_TANK_ADC_SOC_NO,
                 DAB_ISEC_TANK_ADC_TRIG_SOURCE,
                 DAB_ISEC_TANK_ADC_PIN,
                 DAB_ISEC_TANK_ADC_ACQPS_SYS_CLKS);

    //
    // VPRIM
    //
    ADC_setupSOC(DAB_VPRIM_ADC_MODULE,
                 DAB_VPRIM_ADC_SOC_NO,
                 DAB_VPRIM_ADC_TRIG_SOURCE,
                 DAB_VPRIM_ADC_PIN,
                 DAB_VPRIM_ADC_ACQPS_SYS_CLKS);

    //
    // IPRIM Tank
    //
    ADC_setupSOC(DAB_IPRIM_TANK_ADC_MODULE,
                 DAB_IPRIM_TANK_ADC_SOC_NO,
                 DAB_IPRIM_TANK_ADC_TRIG_SOURCE,
                 DAB_IPRIM_TANK_ADC_PIN,
                 DAB_IPRIM_TANK_ADC_ACQPS_SYS_CLKS);

    //
    // IMON EFUSE
    //
    ADC_setupSOC(DAB_I_EFUSE_ADC_MODULE,
                 DAB_I_EFUSE_ADC_SOC_NO,
                 DAB_I_EFUSE_TRIG_SOURCE,
                 DAB_I_EFUSE_ADC_PIN,
                 DAB_I_EFUSE_ADC_ACQPS_SYS_CLKS);

    //
    // Board Identification
    //
    ADC_setupSOC(DAB_BOARD_ID_ADC_MODULE,
                 DAB_BOARD_ID_ADC_SOC_NO,
                 DAB_BOARD_ID_TRIG_SOURCE,
                 DAB_BOARD_ID_ADC_PIN,
                 DAB_BOARD_ID_ADC_ACQPS_SYS_CLKS);
}


void DAB_HAL_setupBoardProtection()
{

    //
    // Disable all the muxes first
    //
    XBAR_enableEPWMMux(XBAR_TRIP4, 0x00);

#if DAB_BOARD_PROTECTION_VPRIM_OVERVOLTAGE == 1
    ASysCtl_selectCMPHPMux(DAB_VPRIM_CMPSS_ASYSCTRL_CMPHPMUX,
                           DAB_VPRIM_CMPSS_ASYSCTRL_MUX_VALUE);

    DAB_HAL_setupCMPSS_OV(DAB_VPRIM_CMPSS_BASE,
                          DAB_VPRIM_TRIP_LIMIT,
                          DAB_VPRIM_MAX_SENSE);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_VPRIM_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_VPRIM_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_VPRIM_CMPSS_XBAR_FLAG1);
#else
#warning BOARD_PROTECTION_VPRIM is disabled
#endif

#if DAB_BOARD_PROTECTION_IPRIM == 1
    ASysCtl_selectCMPHPMux(DAB_IPRIM_CMPSS_ASYSCTRL_CMPHPMUX,
                           DAB_IPRIM_CMPSS_ASYSCTRL_MUX_VALUE);
    ASysCtl_selectCMPLPMux(DAB_IPRIM_CMPSS_ASYSCTRL_CMPLPMUX,
                           DAB_IPRIM_CMPSS_ASYSCTRL_MUX_VALUE);

    DAB_HAL_setupCMPSS(DAB_IPRIM_CMPSS_BASE,
                       DAB_IPRIM_TRIP_LIMIT,
                       DAB_IPRIM_MAX_SENSE);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_IPRIM_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_IPRIM_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_IPRIM_CMPSS_XBAR_FLAG1);
    XBAR_clearInputFlag(DAB_IPRIM_CMPSS_XBAR_FLAG2);
#else
#warning BOARD_PROTECTION_IPRIM is disabled
#endif

#if DAB_BOARD_PROTECTION_ISEC == 1

    SDFM_setCompFilterHighThreshold(DAB_ISEC_SDFM_BASE,
                                    DAB_ISEC_SDFM_FILTER,
                                    ((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)+ (int32_t)(DAB_ISEC_TRIP_LIMIT*((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)/DAB_ISEC_MAX_SENSE));


    SDFM_setCompFilterLowThreshold(DAB_ISEC_SDFM_BASE,
                                   DAB_ISEC_SDFM_FILTER,
                                   ((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)- (int32_t)(DAB_ISEC_TRIP_LIMIT*((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)/DAB_ISEC_MAX_SENSE));

    SDFM_CompEventFilterConfig filterConfig;
    filterConfig.clkPrescale = 4;
    filterConfig.sampleWindow = 30;
    filterConfig.threshold = 20;

    SDFM_initCompEventHighFilter(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER);
    SDFM_initCompEventLowFilter(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER);
    SDFM_configCompEventLowFilter(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER,&filterConfig);
    SDFM_configCompEventHighFilter(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER,&filterConfig);
    SDFM_selectCompEventLowSource(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER,SDFM_COMPLOUT_SOURCE_FILTER);
    SDFM_selectCompEventHighSource(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER,SDFM_COMPHOUT_SOURCE_FILTER);

    SDFM_clearInterruptFlag(DAB_ISEC_SDFM_BASE,0x8000FFFF);
    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_ISEC_SDFM_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_ISEC_SDFM_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG1);
    XBAR_clearInputFlag(DAB_ISEC_SDFM_CMPSS_XBAR_FLAG2);


#else
#warning BOARD_PROTECTION_ISEC is disabled
#endif

#if DAB_BOARD_PROTECTION_IPRIM_TANK == 1
    //Protection by c2000 comparator
    ASysCtl_selectCMPHPMux(DAB_IPRIM_TANK_CMPSS_ASYSCTRL_CMPHPMUX,
                           DAB_IPRIM_TANK_CMPSS_ASYSCTRL_MUX_VALUE);
    ASysCtl_selectCMPLPMux(DAB_IPRIM_TANK_CMPSS_ASYSCTRL_CMPLPMUX,
                           DAB_IPRIM_TANK_CMPSS_ASYSCTRL_MUX_VALUE);

    DAB_HAL_setupCMPSS(DAB_IPRIM_TANK_CMPSS_BASE,
                       DAB_IPRIM_TANK_TRIP_LIMIT,
                       DAB_IPRIM_TANK_MAX_SENSE);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_IPRIM_TANK_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_IPRIM_TANK_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG1);
    XBAR_clearInputFlag(DAB_IPRIM_TANK_CMPSS_XBAR_FLAG2);


    // HW protection from TMCS1133 integrated OC pin
    GPIO_setPadConfig(DAB_I_PRIM_TANK_OC, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(DAB_I_PRIM_TANK_OC, GPIO_QUAL_6SAMPLE);
    GPIO_setQualificationPeriod(DAB_I_PRIM_TANK_OC, 8);
    GPIO_setDirectionMode(DAB_I_PRIM_TANK_OC, GPIO_DIR_MODE_IN);
    GPIO_setControllerCore(DAB_I_PRIM_TANK_OC, GPIO_CORE_CPU1);
    GPIO_setPinConfig(DAB_I_PRIM_TANK_OC_PIN_CONFIG);

    XBAR_setInputPin(INPUTXBAR_BASE,DAB_I_PRIM_TANK_OC_XBAR_INPUT,DAB_I_PRIM_TANK_OC);

#else
#warning BOARD_PROTECTION_IPRIM_TANK is disabled
#endif

#if DAB_BOARD_PROTECTION_ISEC_TANK == 1

    //Protection by c2000 comparator
    ASysCtl_selectCMPHPMux(DAB_ISEC_TANK_CMPSS_ASYSCTRL_CMPHPMUX,
                           DAB_ISEC_TANK_CMPSS_ASYSCTRL_MUX_VALUE);
    ASysCtl_selectCMPLPMux(DAB_ISEC_TANK_CMPSS_ASYSCTRL_CMPLPMUX,
                           DAB_ISEC_TANK_CMPSS_ASYSCTRL_MUX_VALUE);

    DAB_HAL_setupCMPSS(DAB_ISEC_TANK_CMPSS_BASE,
                       DAB_ISEC_TANK_TRIP_LIMIT,
                       DAB_ISEC_TANK_MAX_SENSE);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_ISEC_TANK_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_ISEC_TANK_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_ISEC_TANK_CMPSS_XBAR_FLAG1);
    XBAR_clearInputFlag(DAB_ISEC_TANK_CMPSS_XBAR_FLAG2);


    // HW protection from TMCS1133 integrated OC pin


    GPIO_setPadConfig(DAB_I_SEC_TANK_OC, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(DAB_I_SEC_TANK_OC, GPIO_QUAL_6SAMPLE);
    GPIO_setQualificationPeriod(DAB_I_SEC_TANK_OC, 8);
    GPIO_setDirectionMode(DAB_I_SEC_TANK_OC, GPIO_DIR_MODE_IN);
    GPIO_setControllerCore(DAB_I_SEC_TANK_OC, GPIO_CORE_CPU1);
    GPIO_setPinConfig(DAB_I_SEC_TANK_OC_PIN_CONFIG);


    XBAR_setInputPin(INPUTXBAR_BASE,DAB_I_SEC_TANK_OC_XBAR_INPUT,DAB_I_SEC_TANK_OC);


#else
#warning BOARD_PROTECTION_ISEC_TANK is disabled
#endif


    // Code for Secondary OVER VOLTAGE protection
#if DAB_BOARD_PROTECTION_VSEC_OVERVOLTAGE == 1
    SDFM_setCompFilterHighThreshold(DAB_VSEC_SDFM_BASE,
                                    DAB_VSEC_SDFM_FILTER,
                                    ((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)+ (int32_t)(DAB_VSEC_TRIP_LIMIT*((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)/DAB_VSEC_MAX_SENSE));


    SDFM_setCompFilterLowThreshold(DAB_VSEC_SDFM_BASE,
                                   DAB_VSEC_SDFM_FILTER,
                                   ((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)- (int32_t)(DAB_VSEC_TRIP_LIMIT*((int32_t)DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR*DAB_SDFM_CMPSS_OSR/2)/DAB_VSEC_MAX_SENSE));

    SDFM_clearInterruptFlag(DAB_VSEC_SDFM_BASE,0x8000FFFF);
    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_VSEC_SDFM_CMPSS_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_VSEC_SDFM_CMPSS_XBAR_MUX);
    XBAR_clearInputFlag(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG1);
    XBAR_clearInputFlag(DAB_VSEC_SDFM_CMPSS_XBAR_FLAG2);
#else
#warning BOARD_PROTECTION_VSEC_OVERVOLTAGE is disabled
#endif

#if DAB_BOARD_PROTECTION_DESAT_PRIM == 1

    GPIO_setPadConfig(DAB_DESAT_PRIM_GPIO, GPIO_PIN_TYPE_INVERT | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(DAB_DESAT_PRIM_GPIO, GPIO_QUAL_ASYNC);
    GPIO_setDirectionMode(DAB_DESAT_PRIM_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setControllerCore(DAB_DESAT_PRIM_GPIO, GPIO_CORE_CPU1);
    GPIO_setPinConfig(DAB_DESAT_PRIM_PIN_CONFIG);

    XBAR_setInputPin(INPUTXBAR_BASE,DAB_DESAT_PRIM_XBAR_INPUT,DAB_DESAT_PRIM_GPIO);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_DESAT_PRIM_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_DESAT_PRIM_XBAR_MUX);
    XBAR_clearInputFlag(DAB_DESAT_PRIM_XBAR_FLAG);

#else
#warning DAB_BOARD_PROTECTION_DESAT_PRIM is disabled
#endif

#if DAB_BOARD_PROTECTION_DESAT_SEC == 1

    GPIO_setPadConfig(DAB_DESAT_SEC_GPIO, GPIO_PIN_TYPE_INVERT | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(DAB_DESAT_SEC_GPIO, GPIO_QUAL_ASYNC);
    GPIO_setDirectionMode(DAB_DESAT_SEC_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setControllerCore(DAB_DESAT_SEC_GPIO, GPIO_CORE_CPU1);
    GPIO_setPinConfig(DAB_DESAT_SEC_PIN_CONFIG);

    XBAR_setInputPin(INPUTXBAR_BASE,DAB_DESAT_SEC_XBAR_INPUT,DAB_DESAT_SEC_GPIO);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_DESAT_SEC_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_DESAT_SEC_XBAR_MUX);
    XBAR_clearInputFlag(DAB_DESAT_SEC_XBAR_FLAG);
#else
#warning DAB_BOARD_PROTECTION_DESAT_SEC is disabled
#endif
#if  DAB_BOARD_PROTECTION_ISO_SUPPLYS == 1

    GPIO_setPadConfig(DAB_RDY_GPIO, GPIO_PIN_TYPE_INVERT | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(DAB_RDY_GPIO, GPIO_QUAL_ASYNC);
    GPIO_setDirectionMode(DAB_RDY_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setControllerCore(DAB_RDY_GPIO, GPIO_CORE_CPU1);
    GPIO_setPinConfig(DAB_RDY_PIN_CONFIG);

    XBAR_setInputPin(INPUTXBAR_BASE,DAB_RDY_XBAR_INPUT,DAB_RDY_GPIO);

    XBAR_setEPWMMuxConfig(XBAR_TRIP4, DAB_RDY_XBAR_MUX_VAL);
    XBAR_enableEPWMMux(XBAR_TRIP4, DAB_RDY_XBAR_MUX);
    XBAR_clearInputFlag(DAB_RDY_XBAR_FLAG);
#else
#warning DAB_BOARD_PROTECTION_ISO_SUPPLYS is disabled
#endif



#if (   DAB_BOARD_PROTECTION_VPRIM_OVERVOLTAGE == 1 || \
        DAB_BOARD_PROTECTION_IPRIM == 1 || \
        DAB_BOARD_PROTECTION_IPRIM_TANK == 1 || \
        DAB_BOARD_PROTECTION_ISEC_TANK == 1 || \
        DAB_BOARD_PROTECTION_ISEC == 1 || \
        DAB_BOARD_PROTECTION_VSEC_OVERVOLTAGE == 1 || \
        DAB_BOARD_PROTECTION_DESAT_PRIM == 1 || \
        DAB_BOARD_PROTECTION_DESAT_SEC == 1 || \
        DAB_BOARD_PROTECTION_ISO_SUPPLYS == 1)
    //
    //Trip 4 is the input to the DCAHCOMPSEL
    //
    EPWM_selectDigitalCompareTripInput(DAB_PRIM_LEG1_PWM_BASE,
                                       EPWM_DC_TRIP_TRIPIN4,
                                       EPWM_DC_TYPE_DCAH);
    EPWM_setTripZoneDigitalCompareEventCondition(DAB_PRIM_LEG1_PWM_BASE,
                                                 EPWM_TZ_DC_OUTPUT_A1,
                                                 EPWM_TZ_EVENT_DCXH_HIGH);
    EPWM_setDigitalCompareEventSource(DAB_PRIM_LEG1_PWM_BASE,
                                      EPWM_DC_MODULE_A,
                                      EPWM_DC_EVENT_1,
                                      EPWM_DC_EVENT_SOURCE_ORIG_SIGNAL);
    EPWM_setDigitalCompareEventSyncMode(DAB_PRIM_LEG1_PWM_BASE,
                                        EPWM_DC_MODULE_A ,
                                        EPWM_DC_EVENT_1,
                                        EPWM_DC_EVENT_INPUT_NOT_SYNCED);

    EPWM_selectDigitalCompareTripInput(DAB_PRIM_LEG2_PWM_BASE,
                                       EPWM_DC_TRIP_TRIPIN4,
                                       EPWM_DC_TYPE_DCAH);
    EPWM_setTripZoneDigitalCompareEventCondition(DAB_PRIM_LEG2_PWM_BASE,
                                                 EPWM_TZ_DC_OUTPUT_A1,
                                                 EPWM_TZ_EVENT_DCXH_HIGH);
    EPWM_setDigitalCompareEventSource(DAB_PRIM_LEG2_PWM_BASE,
                                      EPWM_DC_MODULE_A,
                                      EPWM_DC_EVENT_1,
                                      EPWM_DC_EVENT_SOURCE_ORIG_SIGNAL);
    EPWM_setDigitalCompareEventSyncMode(DAB_PRIM_LEG2_PWM_BASE,
                                        EPWM_DC_MODULE_A ,
                                        EPWM_DC_EVENT_1,
                                        EPWM_DC_EVENT_INPUT_NOT_SYNCED);

    EPWM_selectDigitalCompareTripInput(DAB_SEC_LEG1_PWM_BASE,
                                       EPWM_DC_TRIP_TRIPIN4,
                                       EPWM_DC_TYPE_DCAH);
    EPWM_setTripZoneDigitalCompareEventCondition(DAB_SEC_LEG1_PWM_BASE,
                                                 EPWM_TZ_DC_OUTPUT_A1,
                                                 EPWM_TZ_EVENT_DCXH_HIGH);
    EPWM_setDigitalCompareEventSource(DAB_SEC_LEG1_PWM_BASE,
                                      EPWM_DC_MODULE_A,
                                      EPWM_DC_EVENT_1,
                                      EPWM_DC_EVENT_SOURCE_ORIG_SIGNAL);
    EPWM_setDigitalCompareEventSyncMode(DAB_SEC_LEG1_PWM_BASE,
                                        EPWM_DC_MODULE_A ,
                                        EPWM_DC_EVENT_1,
                                        EPWM_DC_EVENT_INPUT_NOT_SYNCED);

    EPWM_selectDigitalCompareTripInput(DAB_SEC_LEG2_PWM_BASE,
                                       EPWM_DC_TRIP_TRIPIN4,
                                       EPWM_DC_TYPE_DCAH);
    EPWM_setTripZoneDigitalCompareEventCondition(DAB_SEC_LEG2_PWM_BASE,
                                                 EPWM_TZ_DC_OUTPUT_A1,
                                                 EPWM_TZ_EVENT_DCXH_HIGH);
    EPWM_setDigitalCompareEventSource(DAB_SEC_LEG2_PWM_BASE,
                                      EPWM_DC_MODULE_A,
                                      EPWM_DC_EVENT_1,
                                      EPWM_DC_EVENT_SOURCE_ORIG_SIGNAL);
    EPWM_setDigitalCompareEventSyncMode(DAB_SEC_LEG2_PWM_BASE,
                                        EPWM_DC_MODULE_A ,
                                        EPWM_DC_EVENT_1,
                                        EPWM_DC_EVENT_INPUT_NOT_SYNCED);

    //
    // Enable the following trips Emulator Stop, TZ1-3 and DCAEVT1
    //
    EPWM_enableTripZoneSignals(DAB_PRIM_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_DCAEVT1);
    EPWM_enableTripZoneSignals(DAB_PRIM_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_DCAEVT1);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_DCAEVT1);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_DCAEVT1);


    EPWM_enableTripZoneSignals(DAB_PRIM_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT1);
    EPWM_enableTripZoneSignals(DAB_PRIM_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT1);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT1);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT1);

    EPWM_enableTripZoneSignals(DAB_PRIM_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT2);
    EPWM_enableTripZoneSignals(DAB_PRIM_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT2);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG1_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT2);
    EPWM_enableTripZoneSignals(DAB_SEC_LEG2_PWM_BASE,
                               EPWM_TZ_SIGNAL_OSHT2);




#else
#warning All current comparator based protections are disabled
#endif


    EPWM_setTripZoneAction(DAB_PRIM_LEG1_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZA,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_PRIM_LEG1_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZB,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_PRIM_LEG2_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZA,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_PRIM_LEG2_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZB,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_SEC_LEG1_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZA,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_SEC_LEG1_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZB,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_SEC_LEG2_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZA,
                           EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(DAB_SEC_LEG2_PWM_BASE,
                           EPWM_TZ_ACTION_EVENT_TZB,
                           EPWM_TZ_ACTION_LOW);


    EPWM_clearTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE, EPWM_TZ_FLAG_DCAEVT1);
    EPWM_clearTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE, EPWM_TZ_FLAG_DCAEVT1);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG1_PWM_BASE, EPWM_TZ_FLAG_DCAEVT1);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG2_PWM_BASE, EPWM_TZ_FLAG_DCAEVT1);

    EPWM_clearTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG1_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG2_PWM_BASE, EPWM_TZ_FLAG_OST);

    EPWM_clearTripZoneFlag(DAB_PRIM_LEG1_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_PRIM_LEG2_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG1_PWM_BASE, EPWM_TZ_FLAG_OST);
    EPWM_clearTripZoneFlag(DAB_SEC_LEG2_PWM_BASE, EPWM_TZ_FLAG_OST);

    EPWM_forceTripZoneEvent(DAB_PRIM_LEG1_PWM_BASE , EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(DAB_PRIM_LEG2_PWM_BASE , EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(DAB_SEC_LEG1_PWM_BASE , EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(DAB_SEC_LEG2_PWM_BASE , EPWM_TZ_FORCE_EVENT_OST);

}


void DAB_HAL_setupTrigForADC(void)
{

    //
    //PWM module is used to trigger the SOC in this application
    //As control is carried out in ISR1,
    //The PWM used for ISR1 is configured below
    //Select SOC from counter at ctr =CMPBD
    //
    EPWM_setADCTriggerSource(DAB_ISR1_PERIPHERAL_TRIG_BASE,
                             EPWM_SOC_A, EPWM_SOC_TBCTR_ZERO);

    //
    // Generate pulse on 1st even
    //
    EPWM_setADCTriggerEventPrescale(DAB_ISR1_PERIPHERAL_TRIG_BASE,
                                    EPWM_SOC_A, 1);

    //
    // Enable SOC on A group
    //
    EPWM_enableADCTrigger(DAB_ISR1_PERIPHERAL_TRIG_BASE,
                          EPWM_SOC_A);
}

//
//TODO setupLED()
//
void DAB_HAL_setupLED1(void)
{
    GPIO_setDirectionMode(DAB_GPIO_LED1, GPIO_DIR_MODE_OUT);
    GPIO_setQualificationMode(DAB_GPIO_LED1, GPIO_QUAL_SYNC);
    GPIO_setPinConfig(DAB_GPIO_LED1_PIN_CONFIG);
}

void DAB_HAL_toggleLED1(void)
{
    static uint16_t ledCnt1 = 0;

    if(ledCnt1 == 0)
    {
        GPIO_togglePin(DAB_GPIO_LED1);
        ledCnt1 = 5;
    }
    else
    {
        ledCnt1--;
    }

}

//
//TODO setupProfilingGPIO()
//
void DAB_HAL_setupProfilingGPIO(void)
{
    GPIO_setDirectionMode(DAB_GPIO_PROFILING1, GPIO_DIR_MODE_OUT);
    GPIO_setDirectionMode(DAB_GPIO_PROFILING2, GPIO_DIR_MODE_OUT);

    GPIO_setQualificationMode(DAB_GPIO_PROFILING1, GPIO_QUAL_SYNC);
    GPIO_setQualificationMode(DAB_GPIO_PROFILING2, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(DAB_GPIO_PROFILING1_PIN_CONFIG);
    GPIO_setPinConfig(DAB_GPIO_PROFILING2_PIN_CONFIG);

#if DAB_CONTROL_RUNNING_ON == CLA_CORE
    GPIO_setMasterCore(DAB_GPIO_PROFILING1, GPIO_CORE_CPU1_CLA1);
    GPIO_setMasterCore(DAB_GPIO_PROFILING2, GPIO_CORE_CPU1_CLA1);
#endif
}

void DAB_HAL_setupPWMEnableGPIO(void){
    GPIO_setDirectionMode(DAB_GPIO_ENABLE_PWM, GPIO_DIR_MODE_OUT);

    GPIO_setQualificationMode(DAB_GPIO_ENABLE_PWM, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(DAB_GPIO_ENABLE_PWM_PIN_CONFIG);
}

void DAB_HAL_setupRelayEnableGPIO(void)
{
    GPIO_setDirectionMode(DAB_GPIO_ENABLE_RELAY_P, GPIO_DIR_MODE_OUT);
    GPIO_setDirectionMode(DAB_GPIO_ENABLE_RELAY_N, GPIO_DIR_MODE_OUT);

    GPIO_setQualificationMode(DAB_GPIO_ENABLE_RELAY_P, GPIO_QUAL_SYNC);
    GPIO_setQualificationMode(DAB_GPIO_ENABLE_RELAY_N, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(DAB_GPIO_ENABLE_RELAY_P_PIN_CONFIG);
    GPIO_setPinConfig(DAB_GPIO_ENABLE_RELAY_N_PIN_CONFIG);
}

void DAB_HAL_setupFanEnableGPIO(void){
    GPIO_setDirectionMode(DAB_GPIO_ENABLE_FAN, GPIO_DIR_MODE_OUT);

    GPIO_setQualificationMode(DAB_GPIO_ENABLE_FAN, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(DAB_GPIO_ENABLE_FAN_PIN_CONFIG);
}


void DAB_HAL_setupSCI()
{

    //
    // setup Gpio for SCI comms for SFRA
    //
    GPIO_setPinConfig(GPIO_28_SCIA_RX);
    GPIO_setPinConfig(GPIO_29_SCIA_TX);
    GPIO_setQualificationMode(28, GPIO_QUAL_ASYNC);
    GPIO_setQualificationMode(29, GPIO_QUAL_ASYNC);
    EDIS;

    //
    // Initialize SCIA and its FIFO.
    //
    SCI_performSoftwareReset(SCIA_BASE);

    //
    // 50000000 is the LSPCLK or the Clock used for the SCI Module
    // 57600 is the Baudrate desired of the SCI module
    // 1 stop bit,  No parity, 8 char bits,
    //
    SCI_setConfig(SCIA_BASE, 50000000, 57600,
                  (SCI_CONFIG_WLEN_8 |
                          SCI_CONFIG_STOP_ONE |
                          SCI_CONFIG_PAR_NONE)
    );

    //
    //No loopback
    //
    SCI_disableLoopback(SCIA_BASE);
    SCI_resetChannels(SCIA_BASE);
    SCI_resetRxFIFO(SCIA_BASE);
    SCI_resetTxFIFO(SCIA_BASE);
    SCI_clearInterruptStatus(SCIA_BASE, SCI_INT_TXFF | SCI_INT_RXFF);
    SCI_enableFIFO(SCIA_BASE);
    SCI_enableModule(SCIA_BASE);
    SCI_performSoftwareReset(SCIA_BASE);

    SCI_enableInterrupt(SCIA_BASE, SCI_INT_RXRDY_BRKDT | SCI_INT_TXRDY);

    //
    // Disable RX ERR, SLEEP, TXWAKE
    //
    SCI_clearInterruptStatus(SCIA_BASE, SCI_INT_TXRDY | SCI_INT_RXRDY_BRKDT );

}

//
// the following routines sends the command packet to the PFC stage
// the command packet is organized as follows
// /r/n{Mode}{Voltage ref}
// in total 4 hex values are transmitted ,
// first two are /r and /n which signify start of packet
// next is a hex ASCII for P or I depending on the mode ,
// if mode is 0 that is. PFC/Inveretr is off O is transmitted
// if mode is 1 that is. PFC then P is transmitted
// if mode is 2 that is. Inverter I is transmitted
// the next value is hex that represents the voltage reference
// the hex value is determined as follows (voltage_ref - 400 +32)
// +30 is done to avoid special hex characters
// -400 is done to keep the range of this message in 8 bits
//
void DAB_HAL_sendCommandOverSCI(uint16_t mode, uint16_t voltage_ref)
{

    //
    // below is usefull for debug
    // return, 13 decimal
    //SCI_writeCharBlockingFIFO(SCIA_BASE, 13);
    // new line, 10 decimal
    //SCI_writeCharBlockingFIFO(SCIA_BASE, 10);
    //
    if(mode == 2)
    {

        //
        // Inverter Mode I-73 decimal
        //
        SCI_writeCharBlockingFIFO(SCIA_BASE, 2);
    }
    else if(mode == 1)
    {

        //
        // PFC mode P - 80 decimal
        //
        SCI_writeCharBlockingFIFO(SCIA_BASE, 1);
    }
    else
    {

        //
        // OFF 0 - 80 decimal
        //
        SCI_writeCharBlockingFIFO(SCIA_BASE, 0);
    }

    SCI_writeCharBlockingFIFO(SCIA_BASE, voltage_ref - 400 + 32);
}

//
//TODO configurePWM1chUpCnt()
//
void PWM_HAL_setupPWMinUpDownCount(uint32_t base1,
                                   float32_t pwmFreq_Hz,
                                   float32_t pwmSysClkFreq_Hz)
{

    uint32_t pwmPeriod_ticks;

    pwmPeriod_ticks = TICKS_IN_PWM_FREQUENCY(pwmFreq_Hz, pwmSysClkFreq_Hz);

    //
    // Time Base SubModule Registers
    //
    EPWM_setPeriodLoadMode(base1, EPWM_PERIOD_DIRECT_LOAD);
    EPWM_setTimeBasePeriod(base1, pwmPeriod_ticks >> 1);
    EPWM_setTimeBaseCounter(base1, 0);
    EPWM_setPhaseShift(base1, 0);
    EPWM_setTimeBaseCounterMode(base1, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(base1, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    //
    // configure PWM 1 as master and Phase 2 as slaves and
    // let it pass the sync in pulse from PWM1
    //
    EPWM_disablePhaseShiftLoad(base1);
    EPWM_enableSyncOutPulseSource(base1, EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);

    //
    // Counter Compare Submodule Registers
    // set duty 0% initially
    //
    EPWM_setCounterCompareValue(base1, EPWM_COUNTER_COMPARE_A, 0);
    EPWM_setCounterCompareShadowLoadMode(base1, EPWM_COUNTER_COMPARE_A,
                                         EPWM_COMP_LOAD_ON_CNTR_ZERO);

    //
    // Action Qualifier SubModule Registers
    //
    HWREGH(base1 + EPWM_O_AQCTLA) = 0 ;
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);

}

void DAB_HAL_setupPWMpins()
{

    GPIO_setDirectionMode(DAB_PRIM_LEG1_PWM_H_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_PRIM_LEG1_PWM_H_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_PRIM_LEG1_PWM_H_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_PRIM_LEG1_PWM_L_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_PRIM_LEG1_PWM_L_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_PRIM_LEG1_PWM_L_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_PRIM_LEG2_PWM_H_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_PRIM_LEG2_PWM_H_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_PRIM_LEG2_PWM_H_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_PRIM_LEG2_PWM_L_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_PRIM_LEG2_PWM_L_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_PRIM_LEG2_PWM_L_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_SEC_LEG1_PWM_H_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SEC_LEG1_PWM_H_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SEC_LEG1_PWM_H_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_SEC_LEG1_PWM_L_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SEC_LEG1_PWM_L_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SEC_LEG1_PWM_L_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_SEC_LEG2_PWM_L_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SEC_LEG2_PWM_L_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SEC_LEG2_PWM_L_GPIO_PIN_CONFIG );

    GPIO_setDirectionMode(DAB_SEC_LEG2_PWM_H_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SEC_LEG2_PWM_H_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SEC_LEG2_PWM_H_GPIO_PIN_CONFIG );

}


void DAB_setupCLA(void)
{

    //
    // setup CLA to register an interrupt
    //
#if CONTROL_RUNNING_ON == CLA_CORE

    memcpy((uint32_t *)&Cla1ProgRunStart, (uint32_t *)&Cla1ProgLoadStart,
           (uint32_t)&Cla1ProgLoadSize );

    //
    // first assign memory to CLA
    //
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS0, MEMCFG_LSRAMMASTER_CPU_CLA1);
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS1, MEMCFG_LSRAMMASTER_CPU_CLA1);
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS2, MEMCFG_LSRAMMASTER_CPU_CLA1);
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS3, MEMCFG_LSRAMMASTER_CPU_CLA1);
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS4, MEMCFG_LSRAMMASTER_CPU_CLA1);
    MemCfg_setLSRAMMasterSel(MEMCFG_SECT_LS5, MEMCFG_LSRAMMASTER_CPU_CLA1);

    MemCfg_setCLAMemType(MEMCFG_SECT_LS0, MEMCFG_CLA_MEM_DATA);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS1, MEMCFG_CLA_MEM_DATA);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS2, MEMCFG_CLA_MEM_PROGRAM);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS3, MEMCFG_CLA_MEM_PROGRAM);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS4, MEMCFG_CLA_MEM_PROGRAM);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS5, MEMCFG_CLA_MEM_PROGRAM);

    //
    // Suppressing #770-D conversion from pointer to smaller integer
    // The CLA address range is 16 bits so the addresses passed to the MVECT
    // registers will be in the lower 64KW address space. Turn the warning
    // back on after the MVECTs are assigned addresses
    //
#pragma diag_suppress = 770

    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_1, (uint16_t)&Cla1Task1);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_2, (uint16_t)&Cla1Task2);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_3, (uint16_t)&Cla1Task3);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_4, (uint16_t)&Cla1Task4);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_5, (uint16_t)&Cla1Task5);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_6, (uint16_t)&Cla1Task6);
    CLA_mapTaskVector(CLA1_BASE , CLA_MVECT_7, (uint16_t)&Cla1Task7);
    CLA_mapBackgroundTaskVector(CLA1_BASE, (uint16_t)&Cla1BackgroundTask);

#pragma diag_warning = 770

    CLA_enableIACK(CLA1_BASE);
    CLA_enableTasks(CLA1_BASE, CLA_TASKFLAG_ALL);

    CLA_enableHardwareTrigger(CLA1_BASE);
    CLA_setTriggerSource(CLA_TASK_8, CLA_INSTRUMENTATIONISR_TRIG);
    CLA_enableBackgroundTask(CLA1_BASE);

    CLA_setTriggerSource(CLA_TASK_1, CLA_CONTROLISR_TRIG);

    enablePWMInterruptGeneration(EPWM1_BASE);
    clearPWMInterruptFlag(C28x_CONTROLISR_INTERRUPT_TRIG_PWM_BASE);


#endif
}

//
// error - Halt debugger when error occurs
//
void error (void)
{
    ESTOP0;         // Stop here and handle error
}


void HRPWM_HAL_setupUpDownCountWithDeadBand(uint32_t base1,
                                            float32_t pwmFreq_Hz,
                                            float32_t pwmSysClkFreq_Hz,
                                            float32_t red_ns,
                                            float32_t fed_ns)
{
    uint32_t pwmPeriod_ticks;
    uint32_t dbFED_ticks, dbRED_ticks;

    pwmPeriod_ticks = (uint32_t)((pwmSysClkFreq_Hz *
            (float32_t)TWO_RAISED_TO_THE_POWER_SIXTEEN) /
            (float32_t)pwmFreq_Hz) >> 1;
    pwmPeriod_ticks = (pwmPeriod_ticks & 0xFFFFFF00);

    dbRED_ticks = ((uint32_t)(red_ns *
            (float32_t)TWO_RAISED_TO_THE_POWER_SIXTEEN *
            ((float32_t)ONE_NANO_SEC) * pwmSysClkFreq_Hz * 2.0f));
    dbRED_ticks = ( dbRED_ticks & 0xFFFFFE00);

    dbFED_ticks = ((uint32_t)(red_ns *
            (float32_t)TWO_RAISED_TO_THE_POWER_SIXTEEN *
            ((float32_t)ONE_NANO_SEC) * pwmSysClkFreq_Hz * 2.0f));
    dbFED_ticks = ( dbFED_ticks & 0xFFFFFE00);

    //
    // Time Base SubModule Registers
    //
    EPWM_setPeriodLoadMode(base1, EPWM_PERIOD_SHADOW_LOAD);
    HWREG(base1 + HRPWM_O_TBPRDHR) = pwmPeriod_ticks;

    EPWM_setTimeBaseCounter(base1, 0);
    EPWM_setPhaseShift(base1, 0);
    EPWM_setTimeBaseCounterMode(base1, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(base1, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    //
    // Counter Compare Submodule Registers
    // set duty 50% initially
    //
    HWREG(base1 + HRPWM_O_CMPA) = pwmPeriod_ticks >> 1;

    //
    // set as shadow mode
    //
    EPWM_setCounterCompareShadowLoadMode(base1, EPWM_COUNTER_COMPARE_A,
                                         EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);

    //
    // set as shadow mode
    //
    EPWM_setCounterCompareShadowLoadMode(base1, EPWM_COUNTER_COMPARE_B,
                                         EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);

    HWREG(base1 + HRPWM_O_CMPB) = pwmPeriod_ticks >> 1;

    EPWM_disableCounterCompareShadowLoadMode(base1, EPWM_COUNTER_COMPARE_C);

    EALLOW;
    //
    // Clear AQCTLA, B and Deadband settings
    //
    HWREGH(base1 + EPWM_O_AQCTLA) = 0x0000;
    HWREGH(base1 + EPWM_O_AQCTLB) = 0x0000;

    HWREGH(base1 + EPWM_O_DBCTL) = 0x0000;
    EDIS;

    //
    // Action Qualifier SubModule Registers
    // CTR = CMPA@UP , xA set to 1
    //
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A ,
                                  EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);

    //
    // CTR = CMPA@Down , xA set to 0
    //
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A ,
                                  EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);


    //
    // Active high complementary PWMs - Set up the deadband
    //

    EPWM_setRisingEdgeDelayCountShadowLoadMode(base1,
                                               EPWM_RED_LOAD_ON_CNTR_ZERO);
    EPWM_setFallingEdgeDelayCountShadowLoadMode(base1,
                                                EPWM_FED_LOAD_ON_CNTR_ZERO);
    EPWM_setDeadBandCounterClock(base1, EPWM_DB_COUNTER_CLOCK_HALF_CYCLE);

    EPWM_setDeadBandDelayMode(base1, EPWM_DB_RED, true);
    EPWM_setDeadBandDelayMode(base1, EPWM_DB_FED, true);
    EPWM_setRisingEdgeDeadBandDelayInput(base1, EPWM_DB_INPUT_EPWMA);
    EPWM_setFallingEdgeDeadBandDelayInput(base1, EPWM_DB_INPUT_EPWMA);
    EPWM_setDeadBandDelayPolarity(base1, EPWM_DB_FED,
                                  EPWM_DB_POLARITY_ACTIVE_LOW);
    EPWM_setDeadBandDelayPolarity(base1, EPWM_DB_RED,
                                  EPWM_DB_POLARITY_ACTIVE_HIGH);

    HWREG(base1 + HRPWM_O_DBFEDHR) = dbFED_ticks;
    HWREG(base1 + HRPWM_O_DBREDHR) = dbRED_ticks;

    //
    // Hi-res PWM
    // MEP control on both edges.
    //
    HRPWM_setMEPEdgeSelect(base1, HRPWM_CHANNEL_A,
                           HRPWM_MEP_CTRL_RISING_AND_FALLING_EDGE);
    HRPWM_setCounterCompareShadowLoadEvent(base1, HRPWM_CHANNEL_A,
                                           HRPWM_LOAD_ON_CNTR_ZERO_PERIOD);
    HRPWM_setMEPEdgeSelect(base1, HRPWM_CHANNEL_B,
                           HRPWM_MEP_CTRL_RISING_AND_FALLING_EDGE);
    HRPWM_setCounterCompareShadowLoadEvent(base1, HRPWM_CHANNEL_B,
                                           HRPWM_LOAD_ON_CNTR_ZERO_PERIOD);

    HRPWM_setMEPControlMode(base1, HRPWM_CHANNEL_A, HRPWM_MEP_PHASE_CTRL);
    HRPWM_setMEPControlMode(base1, HRPWM_CHANNEL_B, HRPWM_MEP_PHASE_CTRL);

    HRPWM_setDeadbandMEPEdgeSelect(base1, HRPWM_DB_MEP_CTRL_RED_FED);

    //
    // Enable autoconversion
    //
    HRPWM_enableAutoConversion(base1);

    //
    // Turn on high-resolution period control.
    //
    // HRPWM_enablePeriodControl(base1);


#if DAB_GLOBAL_LOAD_ENABLED == 1

    //
    //    One shot reload is a key mechanism for accurate update of the PWM
    //    First enable the registers that are connected to the global reload
    //    mechanism, for all other registers the default mechanism will be used.
    //    EPWM_enableGlobalLoadRegisters(base1, ( EPWM_GL_REGISTER_TBPRD_TBPRDHR |
    //                EPWM_GL_REGISTER_CMPA_CMPAHR | EPWM_GL_REGISTER_CMPB_CMPBHR |
    //                EPWM_GL_REGISTER_DBFED_DBFEDHR |
    //                EPWM_GL_REGISTER_DBRED_DBREDHR ) );
    //
    EPWM_enableGlobalLoadRegisters(base1, (EPWM_GL_REGISTER_CMPA_CMPAHR |
            EPWM_GL_REGISTER_CMPB_CMPBHR) );

    //
    //Set the PWM to reload the new values at a specified event
    //
    EPWM_setGlobalLoadTrigger(base1, EPWM_GL_LOAD_PULSE_CNTR_ZERO_PERIOD);
    EPWM_enableGlobalLoadOneShotMode(base1);

    //
    // Enable the mechanism
    //
    EPWM_enableGlobalLoad(base1);

    //
    // Issue a one time gloabl reload, note the reload will happen at the
    // trigger specified obove, this is not a force reload
    //
    EPWM_setGlobalLoadOneShotLatch(base1);

#endif

}

//
//DAB_PRIM_LEG1_PWM_BASE, DAB_PRIM_LEG2_PWM_BASE,
//DAB_SEC_LEG1_PWM_BASE, DAB_SEC_LEG2_PWM_BASE,
//DAB_NOMINAL_PWM_SWITCHING_FREQUENCY,
//PWMSYSCLOCK_FREQ,
//DAB_PRIM_PWM_DEADBAND_FED_NS,
//DAB_PRIM_PWM_DEADBAND_FED_NS
//
void DAB_HAL_setupPWM()
{

    uint16_t status;

    status = SFO_INCOMPLETE;

    //
    // Calling SFO() updates the HRMSTEP register with calibrated
    //MEP_ScaleFactor.HRMSTEP must be populated with a
    //scale factor value prior to enabling high resolution period control.
    //
    while(status == SFO_INCOMPLETE)
    {
        status = SFO();
        if(status == SFO_ERROR)
        {
            error();    // SFO function returns 2 if an error occurs & # of MEP
        }               // steps/coarse step exceeds maximum of 255.
    }


    HRPWM_HAL_setupUpDownCountWithDeadBand(DAB_PRIM_LEG1_PWM_BASE,
                                           DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ,
                                           DAB_PWMSYSCLOCK_FREQ_HZ,
                                           DAB_PRIM_PWM_DEADBAND_RED_NS,
                                           DAB_PRIM_PWM_DEADBAND_FED_NS);
    HRPWM_HAL_setupUpDownCountWithDeadBand(DAB_PRIM_LEG2_PWM_BASE,
                                           DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ,
                                           DAB_PWMSYSCLOCK_FREQ_HZ,
                                           DAB_PRIM_PWM_DEADBAND_RED_NS,
                                           DAB_PRIM_PWM_DEADBAND_FED_NS);

    HRPWM_HAL_setupUpDownCountWithDeadBand(DAB_SEC_LEG1_PWM_BASE,
                                           DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ,
                                           DAB_PWMSYSCLOCK_FREQ_HZ,
                                           DAB_SEC_PWM_DEADBAND_RED_NS,
                                           DAB_SEC_PWM_DEADBAND_FED_NS);
    HRPWM_HAL_setupUpDownCountWithDeadBand(DAB_SEC_LEG2_PWM_BASE,
                                           DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ,
                                           DAB_PWMSYSCLOCK_FREQ_HZ,
                                           DAB_SEC_PWM_DEADBAND_RED_NS,
                                           DAB_SEC_PWM_DEADBAND_FED_NS);


    uint32_t pwmPeriod_ticks;

    pwmPeriod_ticks = (uint32_t)((DAB_PWMSYSCLOCK_FREQ_HZ * (float32_t)65536) /
            (float32_t)DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ) >> 1;
    pwmPeriod_ticks = (pwmPeriod_ticks & 0xFFFFFF00);


    //
    // setup phase relation between prim and sec legs
    //

    //
    // PRIM LEG1 is the master
    //
    EPWM_disablePhaseShiftLoad(DAB_PRIM_LEG1_PWM_BASE);
    EPWM_disablePhaseShiftLoad(DAB_PRIM_LEG2_PWM_BASE);
    EPWM_enableSyncOutPulseSource(DAB_PRIM_LEG1_PWM_BASE,
                                  EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);

    //
    // PRIM LEG2 is the slave in sync with the master
    //
    EPWM_setPhaseShift(DAB_PRIM_LEG2_PWM_BASE,2);
    EPWM_enablePhaseShiftLoad(DAB_PRIM_LEG2_PWM_BASE);
    EPWM_setCountModeAfterSync(DAB_PRIM_LEG2_PWM_BASE,
                               EPWM_COUNT_MODE_UP_AFTER_SYNC);

    //
    // SEC LEG1 is the slave in sync with the master
    //where phase can be controlled
    //
    EPWM_enablePhaseShiftLoad(DAB_SEC_LEG1_PWM_BASE);
    EPWM_enableSyncOutPulseSource(DAB_SEC_LEG1_PWM_BASE,
                                  EPWM_SYNC_OUT_PULSE_ON_SOFTWARE);

    //
    // write a 2 to TBPHS to accommodate for prop delay of sync pulse
    //
    EPWM_setPhaseShift(DAB_SEC_LEG1_PWM_BASE, 2);
    EPWM_setCountModeAfterSync(DAB_SEC_LEG1_PWM_BASE,
                               EPWM_COUNT_MODE_DOWN_AFTER_SYNC);

    //
    // SEC LEG2 is the slave in sync with the master
    //where phase can be controlled
    //
    EPWM_setSyncInPulseSource(DAB_SEC_LEG2_PWM_BASE ,
                              EPWM_SYNC_IN_PULSE_SRC_SYNCOUT_EPWM1);

    EPWM_enablePhaseShiftLoad(DAB_SEC_LEG2_PWM_BASE);

    //
    // write a 2 to TBPHS to accommodate for prop delay of sync pulse
    //
    EPWM_setPhaseShift(DAB_SEC_LEG2_PWM_BASE, 2);
    EPWM_setCountModeAfterSync(DAB_SEC_LEG2_PWM_BASE,
                               EPWM_COUNT_MODE_DOWN_AFTER_SYNC);

    EPWM_setActionQualifierContSWForceShadowMode(
            DAB_PRIM_LEG1_PWM_BASE, EPWM_AQ_SW_SH_LOAD_ON_CNTR_ZERO);
    EPWM_setActionQualifierContSWForceShadowMode(
            DAB_PRIM_LEG2_PWM_BASE, EPWM_AQ_SW_SH_LOAD_ON_CNTR_ZERO);
    EPWM_setActionQualifierContSWForceShadowMode(
            DAB_SEC_LEG1_PWM_BASE, EPWM_AQ_SW_SH_LOAD_ON_CNTR_ZERO);
    EPWM_setActionQualifierContSWForceShadowMode(
            DAB_SEC_LEG2_PWM_BASE, EPWM_AQ_SW_SH_LOAD_ON_CNTR_ZERO);

    HWREGH(DAB_PRIM_LEG2_PWM_BASE + EPWM_O_DBCTL) =
            (HWREGH(DAB_PRIM_LEG2_PWM_BASE + EPWM_O_DBCTL) | 0x3000);

    HWREGH(DAB_SEC_LEG2_PWM_BASE + EPWM_O_DBCTL) =
            (HWREGH(DAB_SEC_LEG2_PWM_BASE + EPWM_O_DBCTL) | 0x3000);

    //
    // Link TBPRD for PRIM_LEG2, SEC_LEG1 and SEC_LEG2
    //
    EPWM_setupEPWMLinks(DAB_PRIM_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_1, EPWM_LINK_TBPRD);

    EPWM_setupEPWMLinks(DAB_SEC_LEG1_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_1, EPWM_LINK_TBPRD);

    EPWM_setupEPWMLinks(DAB_SEC_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_1, EPWM_LINK_TBPRD);

    //
    // Link CMPA for PRIM_LEG2 -> PRIM_LEG1, SEC_LEG1 and SEC_LEG2
    //

    EPWM_setupEPWMLinks(DAB_PRIM_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_1, EPWM_LINK_COMP_A);

    //
    // Link CMPA for SEC_LEG2 -> SEC_LEG1
    //
    EPWM_setupEPWMLinks(DAB_SEC_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_3, EPWM_LINK_COMP_A);

    //
    // Link CMPB for PRIM_LEG2 -> PRIM_LEG1, SEC_LEG1 and SEC_LEG2
    //

    EPWM_setupEPWMLinks(DAB_PRIM_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_1, EPWM_LINK_COMP_B);

    //
    // Link CMPB for SEC_LEG2 -> SEC_LEG1
    //
    EPWM_setupEPWMLinks(DAB_SEC_LEG2_PWM_BASE,
                        EPWM_LINK_WITH_EPWM_3, EPWM_LINK_COMP_B);


    EPWM_setGlobalLoadOneShotLatch(DAB_PRIM_LEG1_PWM_BASE);

}

void DAB_HAL_disablePWMClkCounting(void)
{
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
}

void DAB_HAL_enablePWMClkCounting(void)
{
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
}

void DAB_HAL_setupPWMinUpDownCountMode(uint32_t base1,
                                       float32_t pwmFreq_Hz,
                                       float32_t pwmSysClkFreq_Hz)
{

    uint32_t pwmPeriod_ticks;

    pwmPeriod_ticks = TICKS_IN_PWM_FREQUENCY(pwmFreq_Hz, pwmSysClkFreq_Hz);

    //
    // Time Base SubModule Registers
    //
    EPWM_setPeriodLoadMode(base1, EPWM_PERIOD_DIRECT_LOAD);
    EPWM_setTimeBasePeriod(base1, pwmPeriod_ticks >> 1);
    EPWM_setTimeBaseCounter(base1, 0);
    EPWM_setPhaseShift(base1, 0);
    EPWM_setTimeBaseCounterMode(base1, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(base1, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    //
    // configure PWM 1 as master and Phase 2 as slaves and
    // let it pass the sync in pulse from PWM1
    //
    EPWM_disablePhaseShiftLoad(base1);
    EPWM_enableSyncOutPulseSource(base1, EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);

    //
    // Counter Compare Submodule Registers
    // set duty 0% initially
    //
    EPWM_setCounterCompareValue(base1, EPWM_COUNTER_COMPARE_A, 0);
    EPWM_setCounterCompareShadowLoadMode(base1, EPWM_COUNTER_COMPARE_A,
                                         EPWM_COMP_LOAD_ON_CNTR_ZERO);

    //
    // Action Qualifier SubModule Registers
    //
    HWREGH(base1 + EPWM_O_AQCTLA) = 0 ;
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);

}
void DAB_HAL_setupSDFM(void)
{
    DAB_HAL_setupPWMforSDClk();

    DAB_HAL_setupSDFMReset();

    GPIO_setPadConfig(DAB_VSEC_SDFM_DATA_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_VSEC_SDFM_DATA_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_VSEC_SDFM_DATA_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_VSEC_SDFM_DATA_PIN_CONFIG);

    GPIO_setPadConfig(DAB_VSEC_SDFM_CLK_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_VSEC_SDFM_CLK_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_VSEC_SDFM_CLK_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_VSEC_SDFM_CLK_PIN_CONFIG);

    GPIO_setPadConfig(DAB_VBATT_SDFM_DATA_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_VBATT_SDFM_DATA_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_VBATT_SDFM_DATA_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_VBATT_SDFM_DATA_PIN_CONFIG);

    GPIO_setPadConfig(DAB_VBATT_SDFM_CLK_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_VBATT_SDFM_CLK_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_VBATT_SDFM_CLK_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_VBATT_SDFM_CLK_PIN_CONFIG);

    GPIO_setPadConfig(DAB_ISEC_SDFM_DATA_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_ISEC_SDFM_DATA_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_ISEC_SDFM_DATA_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_ISEC_SDFM_DATA_PIN_CONFIG);

    GPIO_setPadConfig(DAB_ISEC_SDFM_CLK_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(DAB_ISEC_SDFM_CLK_GPIO, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(DAB_ISEC_SDFM_CLK_GPIO, GPIO_DIR_MODE_IN);
    GPIO_setPinConfig(DAB_ISEC_SDFM_CLK_PIN_CONFIG);

    SDFM_setupModulatorClock(DAB_VSEC_SDFM_BASE, DAB_VSEC_SDFM_FILTER,
                             SDFM_MODULATOR_CLK_EQUAL_DATA_RATE);
    SDFM_setupModulatorClock(DAB_VBATT_SDFM_BASE, DAB_VBATT_SDFM_FILTER,
                             SDFM_MODULATOR_CLK_EQUAL_DATA_RATE);
    SDFM_setupModulatorClock(DAB_ISEC_SDFM_BASE, DAB_ISEC_SDFM_FILTER,
                             SDFM_MODULATOR_CLK_EQUAL_DATA_RATE);

    SDFM_enableFilter(DAB_VSEC_SDFM_BASE, DAB_VSEC_SDFM_FILTER);
    SDFM_enableFilter(DAB_VBATT_SDFM_BASE, DAB_VBATT_SDFM_FILTER);
    SDFM_enableFilter(DAB_ISEC_SDFM_BASE, DAB_ISEC_SDFM_FILTER);

    SDFM_setFilterType(DAB_VSEC_SDFM_BASE,
                       DAB_VSEC_SDFM_FILTER,
                       SDFM_FILTER_SINC_3);
    SDFM_setFilterType(DAB_VBATT_SDFM_BASE,
                       DAB_VBATT_SDFM_FILTER,
                       SDFM_FILTER_SINC_3);
    SDFM_setFilterType(DAB_ISEC_SDFM_BASE,
                       DAB_ISEC_SDFM_FILTER,
                       SDFM_FILTER_SINC_3);

    SDFM_setOutputDataFormat(DAB_VSEC_SDFM_BASE, DAB_VSEC_SDFM_FILTER,
                             SDFM_DATA_FORMAT_32_BIT);
    SDFM_setOutputDataFormat(DAB_VBATT_SDFM_BASE, DAB_VBATT_SDFM_FILTER,
                             SDFM_DATA_FORMAT_32_BIT);
    SDFM_setOutputDataFormat(DAB_ISEC_SDFM_BASE, DAB_ISEC_SDFM_FILTER,
                             SDFM_DATA_FORMAT_32_BIT);

    SDFM_setFilterOverSamplingRatio(DAB_VSEC_SDFM_BASE,
                                    DAB_VSEC_SDFM_FILTER, DAB_SDFM_OSR-1);
    SDFM_setFilterOverSamplingRatio(DAB_VBATT_SDFM_BASE,
                                    DAB_VBATT_SDFM_FILTER, DAB_SDFM_OSR-1);
    SDFM_setFilterOverSamplingRatio(DAB_ISEC_SDFM_BASE,
                                    DAB_ISEC_SDFM_FILTER, DAB_SDFM_OSR-1);

#if DAB_BOARD_PROTECTION_VSEC_OVERVOLTAGE == 1
    SDFM_setComparatorFilterType(DAB_VSEC_SDFM_BASE,
                                 DAB_VSEC_SDFM_FILTER,
                                 SDFM_FILTER_SINC_3);
    SDFM_setCompFilterOverSamplingRatio(DAB_VSEC_SDFM_BASE,
                                        DAB_VSEC_SDFM_FILTER,
                                        DAB_SDFM_CMPSS_OSR-1);
#endif
#if DAB_BOARD_PROTECTION_ISEC == 1
    SDFM_setComparatorFilterType(DAB_ISEC_SDFM_BASE,
                                 DAB_ISEC_SDFM_FILTER,
                                 SDFM_FILTER_SINC_3);
    SDFM_setCompFilterOverSamplingRatio(DAB_ISEC_SDFM_BASE,
                                        DAB_ISEC_SDFM_FILTER,
                                        DAB_SDFM_CMPSS_OSR-1);
#endif

    SDFM_enableExternalReset(DAB_VSEC_SDFM_BASE,DAB_VSEC_SDFM_FILTER);
    SDFM_enableExternalReset(DAB_VBATT_SDFM_BASE,DAB_VBATT_SDFM_FILTER);
    SDFM_enableExternalReset(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER);

    SDFM_enableMasterFilter(DAB_VSEC_SDFM_BASE);
    SDFM_enableMasterInterrupt(DAB_VSEC_SDFM_BASE);
    SDFM_enableMasterFilter(DAB_VBATT_SDFM_BASE);
    SDFM_enableMasterInterrupt(DAB_VBATT_SDFM_BASE);
    SDFM_enableMasterFilter(DAB_ISEC_SDFM_BASE);
    SDFM_enableMasterInterrupt(DAB_ISEC_SDFM_BASE);

}

void DAB_HAL_setupPWMforSDClk(void)
{
    GPIO_setDirectionMode(DAB_SDFM_CLK_OUT_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SDFM_CLK_OUT_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SDFM_CLK_PIN_CONFIG);

    GPIO_setDirectionMode(DAB_SDFM_CLK_DELAYED_GPIO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(DAB_SDFM_CLK_DELAYED_GPIO , GPIO_PIN_TYPE_STD);
    GPIO_setPinConfig(DAB_SDFM_CLK_DELAYED_PIN_CONFIG);

    EPWM_setClockPrescaler(DAB_SDFM_CLK_SRC_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    EPWM_setTimeBasePeriod(DAB_SDFM_CLK_SRC_BASE,DAB_SD_CLK_COUNT-1);
    EPWM_setTimeBaseCounter(DAB_SDFM_CLK_SRC_BASE, 0);
    EPWM_setTimeBaseCounterMode(DAB_SDFM_CLK_SRC_BASE,EPWM_COUNTER_MODE_UP);
    //50 % duty cycle for clock signal
    EPWM_setCounterCompareValue(DAB_SDFM_CLK_SRC_BASE,EPWM_COUNTER_COMPARE_A,(DAB_SD_CLK_COUNT/2) - DAB_SD_CLK_DELAY_COUNT);
    //50 % duty cycle signal delayed by one cycle do compensate prop delay on board
    EPWM_setCounterCompareValue(DAB_SDFM_CLK_SRC_BASE,EPWM_COUNTER_COMPARE_B,(DAB_SD_CLK_COUNT/2));

    EPWM_setActionQualifierAction(DAB_SDFM_CLK_SRC_BASE,
                                  EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(DAB_SDFM_CLK_SRC_BASE,
                                  EPWM_AQ_OUTPUT_A,
                                  EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);

    EPWM_setActionQualifierAction(DAB_SDFM_CLK_SRC_BASE,
                                  EPWM_AQ_OUTPUT_B,
                                  EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    EPWM_setActionQualifierAction(DAB_SDFM_CLK_SRC_BASE,
                                  EPWM_AQ_OUTPUT_B,
                                  EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
}
void DAB_HAL_setupSDFMReset(void){

    //Setup PWM in up mode synced with switching PWMs
    uint32_t pwmPeriod_ticks;
    uint32_t OSR_in_PWM_Ticks;

    pwmPeriod_ticks = (uint32_t)(DAB_PWMSYSCLOCK_FREQ_HZ /
            (float32_t)DAB_NOMINAL_PWM_SWITCHING_FREQUENCY_HZ);


    EPWM_setTimeBasePeriod(DAB_SDFM_SYNC_SRC_BASE, pwmPeriod_ticks);
    EPWM_setTimeBaseCounter(DAB_SDFM_SYNC_SRC_BASE, 0);
    EPWM_setPhaseShift(DAB_SDFM_SYNC_SRC_BASE, 0);
    EPWM_setTimeBaseCounterMode(DAB_SDFM_SYNC_SRC_BASE, EPWM_COUNTER_MODE_UP);
    EPWM_setClockPrescaler(DAB_SDFM_SYNC_SRC_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    EPWM_setPhaseShift(DAB_SDFM_SYNC_SRC_BASE,2);
    EPWM_enablePhaseShiftLoad(DAB_SDFM_SYNC_SRC_BASE);
    EPWM_setCountModeAfterSync(DAB_SDFM_SYNC_SRC_BASE,
                               EPWM_COUNT_MODE_UP_AFTER_SYNC);


    OSR_in_PWM_Ticks = DAB_PWMSYSCLOCK_FREQ_HZ/DAB_SDCLK_FREQ_HZ * DAB_SDFM_OSR;

    EPWM_setCounterCompareValue(DAB_SDFM_SYNC_SRC_BASE,
                                EPWM_COUNTER_COMPARE_D,
                                EPWM_getTimeBasePeriod(DAB_SDFM_SYNC_SRC_BASE)
                                - (DAB_SDFM_FILTER_TYPE * OSR_in_PWM_Ticks));

    EPWM_setADCTriggerSource(DAB_SDFM_SYNC_SRC_BASE, EPWM_SOC_B,
                             EPWM_SOC_TBCTR_U_CMPD);

    SDFM_setPWMSyncSource(DAB_VSEC_SDFM_BASE,DAB_VSEC_SDFM_FILTER, DAB_SDFM_SYNC_SRC);
    SDFM_setPWMSyncSource(DAB_VBATT_SDFM_BASE,DAB_VBATT_SDFM_FILTER, DAB_SDFM_SYNC_SRC);
    SDFM_setPWMSyncSource(DAB_ISEC_SDFM_BASE,DAB_ISEC_SDFM_FILTER, DAB_SDFM_SYNC_SRC);
}

uint16_t DAB_HAL_checkBoardID(void)
{
    uint16_t temp;

    ADC_forceSOC(DAB_BOARD_ID_ADC_MODULE,DAB_BOARD_ID_ADC_SOC_NO);

    SysCtl_delay(1000);
    ADC_clearInterruptStatus(DAB_BOARD_ID_ADC_MODULE, ADC_INT_NUMBER1);

    temp = DAB_BOARD_ID_ADCREAD;
    if(temp > 1000 && temp < 3000){
        return 1;
    }
    else if(temp > 3000){
        return 2;
    }
    else{
        return 0;
    }
}
