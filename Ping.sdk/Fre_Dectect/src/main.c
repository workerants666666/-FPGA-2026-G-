/**
 *****************************************************************************
 * @File   : main.c
 * @Brief  : FFT 频锟阶凤拷锟斤拷锟斤拷 -- MIO47 锟斤拷锟斤拷锟叫伙拷频锟斤拷图 / 时锟斤拷锟斤拷
 *
 * 锟斤拷锟斤拷: MIO47 锟铰斤拷锟截硷拷锟�, 20ms 锟斤拷锟斤拷, 锟斤拷锟铰猴拷锟叫伙拷锟斤拷示锟斤拷图.
 * 锟斤拷图: 0 = 频锟斤拷锟斤拷状图 (DrawFFTSpectrum)
 *       1 = 时锟斤拷锟斤拷图 (DrawWaveform, 3 锟斤拷锟斤拷锟斤拷)
 *****************************************************************************
**/
#include "COMMON.h"
#include "lcd.h"
#include "mess.h"
#include "vpp_read.h"
#include "waveform.h"
#include "GPIO.h"
#include "pic.h"

#define KEY_MIO         47
#define KEY_EMIO1       55          /* EMIO1: CAL_K (+0.01) */
#define KEY_EMIO2       56          /* EMIO2: filter mode (1=bypass, 0=filter) */

extern double g_cal_k;
extern int    g_filter_mode;       /* 1=bypass, 0=filter, set by EMIO2 level */

int main(void)
{
    u32 peak_range, peak_sample;
    int view = 0;                   /* 0=频锟斤拷, 1=锟斤拷锟斤拷 */

    /* ---- UART ---- */
    PS_UART_Init(&PS_UART0, XPAR_PS7_UART_0_DEVICE_ID, 115200);
    PS_UART_Printf(&PS_UART0, "FFT Spectrum Start\r\n");

    /* ---- 锟叫断匡拷锟斤拷锟斤拷 ---- */
    ScuGic_Init();

    /* ---- LCD ---- */
    if (LCD_Init() != XST_SUCCESS) {
        PS_UART_Printf(&PS_UART0, "LCD Init Failed\r\n");
    }

    /* ---- 锟斤拷锟斤拷 GPIO ---- */
    GPIO_Init();
    XGpioPs_SetDirectionPin(&GPIO_PS, KEY_MIO,   0x0);
    XGpioPs_SetDirectionPin(&GPIO_PS, KEY_EMIO1, 0x0);   /* CAL_K button */
    XGpioPs_SetDirectionPin(&GPIO_PS, KEY_EMIO2, 0x0);   /* filter mode switch */

    /* ---- DMA/FFT ---- */
    DMA_FFT_Init();
    DMA_FFT_Start();

    /* ---- Vpp 时锟斤拷锟斤拷 ---- */
    VppRead_Init();

    while (1) {

        while (!DMA_FFT_IsAvgDone())
            DMA_FFT_Poll();

        /* UART 锟斤拷锟斤拷锟街� */
        if (DMA_FFT_FindPeak(&peak_range, &peak_sample) == 0) {
            PS_UART_Printf(&PS_UART0, "peak: bin=%d range=%d\r\n",
                           peak_sample, peak_range);
        }


        if (Check_Key_2(KEY_EMIO1)) {
            g_cal_k += 0.01;
            if (g_cal_k > 0.55) g_cal_k = 0.40;
        }
        /* EMIO2 pin level: 1=bypass, 0=filter compensation */
        g_filter_mode = XGpioPs_ReadPin(&GPIO_PS, KEY_EMIO2);
        if (Check_Key(KEY_MIO)) {
            view = (view + 1) % 4;
        }

        /* 锟斤拷锟狡碉拷前锟斤拷图 */
        if (view == 0)
            DrawFFTSpectrum();
        else if (view == 1)
            DrawWaveform();
        else if (view == 2)
            DrawOnePeriod();
        else
            DrawRawSpectrum();
        /* 锟斤拷锟斤拷锟斤拷锟斤拷 FFT */
        DMA_FFT_Start();
    }

    return 0;
}
