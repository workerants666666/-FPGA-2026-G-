/**
 *****************************************************************************
 * @File   : main.c
 * @Brief  : Periodic Signal Analyser 鈥� time-domain waveform display.
 *
 * Flow:
 *   1. LCD + VDMA init
 *   2. Generate demo composite waveform (fundamental + 3rd + 4th harmonic)
 *   3. Calculate Upp / Urms
 *   4. Full off-screen render, single LCD_Refresh()
 *   5. Main loop: non-blocking UART poll for '1' / '3' mode switching
 *      Re-render only when mode changes.
 *
 * Later: real ADC data feeds into WaveformUI_UpdateSamples().
 *****************************************************************************
**/
#include "COMMON.h"
#include "waveform_demo.h"
#include "waveform_ui.h"

/* short delay in main loop (ms) to avoid CPU spinning at full speed */
#define MAIN_LOOP_DELAY_MS  50U

int main(void)
{

	PS_UART_Init(&PS_UART0,XPAR_PS7_UART_0_DEVICE_ID,115200);
	while(1){
		PS_UART_Printf(&PS_UART0,"Test");
		usleep(300000);
	}

    return 0;
}
