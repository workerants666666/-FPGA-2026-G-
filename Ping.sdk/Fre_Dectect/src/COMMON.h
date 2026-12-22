#ifndef AC820_LIB_COMMON_H_
#define AC820_LIB_COMMON_H_


/* Standard C headers */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
/* NOTE: <math.h> and <stdlib.h> removed to avoid accidental
 * libm / malloc dependencies.  All arithmetic is integer-only. */

/* Xilinx headers */
#include "xil_types.h"
#include "xil_cache.h"
#include "sleep.h"
#include "xparameters.h"
#include "xil_exception.h"
#include "xscugic.h"
#include "xscutimer.h"
#include "xuartps_hw.h"          /* XUartPs_IsReceiveData / XUartPs_RecvByte */
#include "xil_printf.h"
#include "sleep.h"
#include "xgpiops.h"
/* AC820 headers */
#include "ISR.h"
#include "SCU_GIC.h"
#include "SCU_TIMER.h"
#include "PS_UART.h"
#include "LCD.h"
#include "DMA_FFT.h"

/* User macros */
#define CPU_CLK_HZ   XPAR_PS7_CORTEXA9_0_CPU_CLK_FREQ_HZ
#define INPUT        1
#define OUTPUT       0
#define REG8         8
#define REG16        16

#endif /* AC820_LIB_COMMON_H_ */
