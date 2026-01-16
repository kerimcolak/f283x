//#############################################################################
//
// FILE:   dab_main.c
//
// TITLE: This is the main file for the solution, following is the
//         <solution>.c -> solution source file
//         <solution>.h -> solution header file
//         <solution>_settings.h -> powerSUITE generated settings
//         <solution>_hal.c -> board drivers source file
//         <solution>_hal.h -> board drivers header file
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

//
// the includes
//

#include "dab.h"

//
//---  State Machine Related ---
//
int16_t vTimer0[4];         // Virtual Timers slaved off CPU Timer 0 (A events)
int16_t vTimer1[4];         // Virtual Timers slaved off CPU Timer 1 (B events)
int16_t vTimer2[4];         // Virtual Timers slaved off CPU Timer 2 (C events)

//
// Variable declarations for state machine
//
void (*Alpha_State_Ptr)(void);  // Base States pointer
void (*A_Task_Ptr)(void);       // State pointer A branch
void (*B_Task_Ptr)(void);       // State pointer B branch
void (*C_Task_Ptr)(void);       // State pointer C branch

//
// State Machine function prototypes
//------------------------------------
// Alpha states
//
void A0(void);  //state A0
void B0(void);  //state B0

//
// A branch states
//
void A1(void);  //state A1

//
// B branch states
//
void B1(void);  //state B1
void B2(void);  //state B2
void B3(void);  //state B3

volatile int32_t isr1Ticker;
volatile int32_t isr2Ticker;
volatile int32_t isr3Ticker;

//
// Main function
//
void main(void)
{
    //
    // This routine sets up the basic device configuration such as
    // initializing PLL, copying code from FLASH to RAM,
    // this routine will also initialize the CPU timers that are used in
    // the background (1, 2 & 3) task for this system (CPU time)
    //
    DAB_HAL_setupDevice();

    //
    // Tasks State-machine init
    //
    Alpha_State_Ptr = &A0;
    A_Task_Ptr = &A1;
    B_Task_Ptr = &B1;

    //
    // Stop all PWM mode clock
    //
    DAB_HAL_disablePWMClkCounting();

    //
    //sets up the PWMs for the DAB prim and sec bridges
    //by default the PWMs are set as battery charging mode
    //
    DAB_HAL_setupPWM();

    //
    // power up ADC on the device
    //
    DAB_HAL_setupADC();


    //
    //Different Board revisions have slight differences in pinout for relays and modulators.
    //DAB_HAL_checkBoardID() checks if the define BOARD_REVISION is aligning with the Board ID.
    //Board ID is defined by resistors R15 and R28 connected an ADC. The released version is BOARD_REVISION 2
    //
    DAB_revisionNumber = DAB_HAL_checkBoardID();

    if(DAB_revisionNumber == BOARD_REVISION){
        DAB_revisionStatus.revisionStatus = revisionStatusOK;
    }
    else{
        DAB_revisionStatus.revisionStatus = revisionStatusFAIL;
    }

    //
    //Setup SDFM for secondary side voltage and current measurements
    //
    DAB_HAL_setupSDFM();

    //
    //Profiling GPIO
    //
    DAB_HAL_setupProfilingGPIO();
    //
    // Enable PWM GPIO
    //
    DAB_HAL_setupPWMEnableGPIO();

    //
    //Relay control GPIOs
    //
    DAB_HAL_setupRelayEnableGPIO();
    //
    // Fan control GPIOs
    //
    DAB_HAL_setupFanEnableGPIO();

    //
    //configure LED GPIO
    //
    DAB_HAL_setupLED1();

    //
    // clear any spurious flags
    // setup protection and trips for the board
    //
    DAB_HAL_setupBoardProtection();

    DAB_HAL_setupTrigForADC();

    DAB_HAL_setupPWMpins();

    DAB_initGlobalVariables();

#if DAB_SFRA_TYPE == DAB_SFRA_DISABLED
    //
    //
#else
    DAB_setupSFRA();
#endif

    //
    // ISR Mapping
    //
    isr1Ticker = 0;
    isr2Ticker = 0;

    DAB_HAL_setupInterrupt();

    //
    // Enable PWM Clocks
    //
    DAB_HAL_enablePWMClkCounting();

    //
    // IDLE loop. Just sit and loop forever,
    //periodically will branch into
    //A0-A3, B0-B3, C0-C3 tasks
    // Frequency of this branching is set in setupDevice routine:
    //
    for(;;)
    {
        //
        // State machine entry & exit point
        //
        (*Alpha_State_Ptr)();   // jump to an Alpha state (A0,B0,...)
    }
} //END MAIN CODE


#if DAB_ISR1_RUNNING_ON == C28X_CORE
interrupt void ISR1(void)
{
    isr1Ticker++;
    DAB_HAL_setProfilingGPIO1();
    DAB_runISR1();
    DAB_HAL_clearISR1InterruputFlag();
    DAB_HAL_resetProfilingGPIO1();
}
#endif

interrupt void ISR2(void)
{
    isr2Ticker++;

    DAB_HAL_setProfilingGPIO2();

    if(DAB_enableRelay == 1)
    {
        DAB_HAL_setRelayNEnableGPIO();
        DAB_HAL_setRelayPEnableGPIO();
    }
    else
    {
        DAB_HAL_resetRelayNEnableGPIO();
        DAB_HAL_resetRelayPEnableGPIO();
    }
    if(DAB_enableFan == 1)
    {
        DAB_HAL_setFanEnableGPIO();
    }
    else
    {
        DAB_HAL_resetFanEnableGPIO();
    }

    EMAVG_run(&DAB_iSecSensedAvg_pu, DAB_iSecSensed_pu);
    EMAVG_run(&DAB_iPrimSensedAvg_pu, DAB_iPrimSensed_pu);
    EMAVG_run(&DAB_iPrimTankSensedAvg_pu, DAB_iPrimTankSensed_pu);
    EMAVG_run(&DAB_iSecTankSensedAvg_pu, DAB_iSecTankSensed_pu);


    DAB_vPrimSensed_Volts = DAB_vPrimSensed_pu * DAB_VPRIM_MAX_SENSE;
    DAB_iPrimSensed_Amps = DAB_iPrimSensed_pu * DAB_IPRIM_MAX_SENSE;
    DAB_iPrimTankSensed_Amps = DAB_iPrimTankSensed_pu *
            DAB_IPRIM_TANK_MAX_SENSE;
    DAB_iSecTankSensed_Amps = DAB_iSecTankSensed_pu *
            DAB_ISEC_TANK_MAX_SENSE;
    DAB_iEfuseSensed_Amps = DAB_iEfuseSensed_pu * DAB_I_EFUSE_MAX_SENSE;

    DAB_iSecSensed_Amps = DAB_iSecSensed_pu * DAB_ISEC_MAX_SENSE;
    DAB_vSecSensed_Volts = DAB_vSecSensed_pu * DAB_VSEC_MAX_SENSE;
    if(DAB_enableRelay == 1)
    {
        DAB_vBatSensed_Volts = DAB_vBatSensed_pu * DAB_VBAT_MAX_SENSE_1;
    }
    else
    {
        DAB_vBatSensed_Volts = DAB_vBatSensed_pu * DAB_VBAT_MAX_SENSE;
    }


#if DAB_POWER_FLOW == DAB_POWER_FLOW_PRIM_SEC
    //
    // Slew rate function for primary to secondary power flow
    //
#if DAB_CONTROL_MODE == DAB_VOLTAGE_MODE
    //
    // Slew rate for voltage command
    //
    DAB_vSecRef_pu = DAB_vSecRef_Volts / DAB_VSEC_OPTIMAL_RANGE;

    //
    // Slew in positive direction
    //
    if((DAB_vSecRef_pu - DAB_vSecRefSlewed_pu) >
    (2.0f * DAB_VOLTS_PER_SECOND_SLEW / DAB_VSEC_OPTIMAL_RANGE) *
    (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_vSecRefSlewed_pu = DAB_vSecRefSlewed_pu +
                ((DAB_VOLTS_PER_SECOND_SLEW / DAB_VSEC_OPTIMAL_RANGE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // Slew in negative direction
    //
    else if((DAB_vSecRef_pu - DAB_vSecRefSlewed_pu) <
            -(2.0f * DAB_VOLTS_PER_SECOND_SLEW / DAB_VSEC_OPTIMAL_RANGE) *
            (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_vSecRefSlewed_pu = DAB_vSecRefSlewed_pu -
                ((DAB_VOLTS_PER_SECOND_SLEW / DAB_VSEC_OPTIMAL_RANGE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // No slew
    //
    else
    {
        DAB_vSecRefSlewed_pu = DAB_vSecRef_pu;
    }
#else
    //
    // Slew rate for current command
    //
    DAB_iSecRef_pu = DAB_iSecRef_Amps / DAB_ISEC_MAX_SENSE;

    //
    // Slew in positive direction
    //
    if((DAB_iSecRef_pu - DAB_iSecRefSlewed_pu) >
    (2.0f * DAB_AMPS_PER_SECOND_SLEW / DAB_ISEC_MAX_SENSE) *
    (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_iSecRefSlewed_pu = DAB_iSecRefSlewed_pu +
                ((DAB_AMPS_PER_SECOND_SLEW / DAB_ISEC_MAX_SENSE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // Slew in negative direction
    //
    else if((DAB_iSecRef_pu - DAB_iSecRefSlewed_pu) <
            -(2.0f * DAB_AMPS_PER_SECOND_SLEW / DAB_ISEC_MAX_SENSE) *
            (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_iSecRefSlewed_pu = DAB_iSecRefSlewed_pu -
                ((DAB_AMPS_PER_SECOND_SLEW / DAB_ISEC_MAX_SENSE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // No slew
    //
    else
    {
        DAB_iSecRefSlewed_pu = DAB_iSecRef_pu;
    }
#endif
#else
    //
    // Slew rate function for secondary to primary power flow
    //
#if DAB_CONTROL_MODE == DAB_VOLTAGE_MODE
    //
    // Slew rate for voltage command
    //
    DAB_vPrimRef_pu = DAB_vPrimRef_Volts / DAB_VPRIM_OPTIMAL_RANGE;

    //
    // Slew in positive direction
    //
    if((DAB_vPrimRef_pu - DAB_vPrimRefSlewed_pu) >
    (2.0f * DAB_VOLTS_PER_SECOND_SLEW / DAB_VPRIM_OPTIMAL_RANGE) *
    (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_vPrimRefSlewed_pu = DAB_vPrimRefSlewed_pu +
                ((DAB_VOLTS_PER_SECOND_SLEW / DAB_VPRIM_OPTIMAL_RANGE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // Slew in negative direction
    //
    else if((DAB_vPrimRef_pu - DAB_vPrimRefSlewed_pu) <
            -(2.0f * DAB_VOLTS_PER_SECOND_SLEW / DAB_VPRIM_OPTIMAL_RANGE) *
            (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_vPrimRefSlewed_pu = DAB_vPrimRefSlewed_pu -
                ((DAB_VOLTS_PER_SECOND_SLEW / DAB_VPRIM_OPTIMAL_RANGE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // No slew
    //
    else
    {
        DAB_vPrimRefSlewed_pu = DAB_vPrimRef_pu;
    }
#else
    //
    // Slew rate for current command
    //
    DAB_iPrimRef_pu = DAB_iPrimRef_Amps / DAB_IPRIM_MAX_SENSE;

    //
    // Slew in positive direction
    //
    if((DAB_iPrimRef_pu - DAB_iPrimRefSlewed_pu) >
    (2.0f * DAB_AMPS_PER_SECOND_SLEW / DAB_IPRIM_MAX_SENSE) *
    (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_iPrimRefSlewed_pu = DAB_iPrimRefSlewed_pu +
                ((DAB_AMPS_PER_SECOND_SLEW / DAB_IPRIM_MAX_SENSE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // Slew in negative direction
    //
    else if((DAB_iPrimRef_pu - DAB_iPrimRefSlewed_pu) <
            -(2.0f * DAB_AMPS_PER_SECOND_SLEW / DAB_IPRIM_MAX_SENSE) *
            (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ))
    {
        DAB_iPrimRefSlewed_pu = DAB_iPrimRefSlewed_pu -
                ((DAB_AMPS_PER_SECOND_SLEW / DAB_IPRIM_MAX_SENSE) *
                        (1.0f / (float32_t)DAB_ISR2_FREQUENCY_HZ));
    }
    //
    // No slew
    //
    else
    {
        DAB_iPrimRefSlewed_pu = DAB_iPrimRef_pu;
    }
#endif
#endif




    DAB_HAL_resetProfilingGPIO2();
}

//
//  STATE-MACHINE SEQUENCING AND SYNCRONIZATION FOR SLOW BACKGROUND TASKS
//

//
//--------------------------------- FRAME WORK --------------------------------
//
void A0(void)
{

    //
    // loop rate synchronizer for A-tasks
    //
    if(DAB_GET_TASKA_TIMER_OVERFLOW_STATUS == 1)
    {
        DAB_CLEAR_TASKA_TIMER_OVERFLOW_FLAG;    // clear flag

        //
        //-----------------------------------------------------------
        //
        (*A_Task_Ptr)();        // jump to an A Task (A1,A2,A3,...)

        //
        //-----------------------------------------------------------
        //

        vTimer0[0]++;           // virtual timer 0, instance 0 (spare)
    }
    Alpha_State_Ptr = &B0;      // Comment out to allow only A tasks
}

void B0(void)
{

    //
    // loop rate synchronizer for B-tasks
    //
    if(DAB_GET_TASKB_TIMER_OVERFLOW_STATUS  == 1)
    {
        DAB_CLEAR_TASKB_TIMER_OVERFLOW_FLAG;                // clear flag

        //
        //-----------------------------------------------------------
        //
        (*B_Task_Ptr)();        // jump to a B Task (B1,B2,B3,...)

        //
        //-----------------------------------------------------------
        //
        vTimer1[0]++;           // virtual timer 1, instance 0 (spare)
    }

    Alpha_State_Ptr = &A0;      // Allow C state tasks
}

//
//  A - TASKS (executed in every 1 msec)
//
void A1(void)
{
#if DAB_SFRA_TYPE != SFRA_DISABLED
    DAB_runSFRABackGroundTasks();
    SFRA_GUI_runSerialHostComms(&sfra1);
#endif
    //
    //the next time CpuTimer0 'counter' reaches Period value go to A2
    //
    A_Task_Ptr = &A1;

}

//
//  B - TASKS (executed in every 5 msec)
//

//
//USER
//
void B1(void)
{

    DAB_updateBoardStatus();

    //
    // set's a global variable that indicates which build level is running
    // This variable can be viewed in the expressions view.
    // Changes to this variable through the expressions view has no effect
    //
    DAB_setBuildLevelIndicatorVariable();

    //
    //the next time CpuTimer1 'counter' reaches Period value go to B2
    //
    B_Task_Ptr = &B2;

}


void B2(void) //  SPARE
{

    //
    //the next time CpuTimer1 'counter' reaches Period value go to B3
    //
    B_Task_Ptr = &B3;

}

void B3(void) //  SPARE
{
    DAB_HAL_toggleLED1();

    //
    //the next time CpuTimer1 'counter' reaches Period value go to B1
    //
    B_Task_Ptr = &B1;

}

