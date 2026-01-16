let $solution = {
    kit                  : {name: "TIDA_010054", type: "dab", device: "F28003x"},
    cpuSysClock          : 120,
    PWMSysClkFreq		 : 120,
    eCAPSysClkFreq		 : 120,
	adcMaxRange			 : 3.3,
    ISR2_Freq            : 100000,
    ISR3_Freq            : 10000,

     /* No GUI configs, init here? */
    ACFreq               : 60.0,
};

exports = {
    $solution: $solution,
};