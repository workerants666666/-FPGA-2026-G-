#include "waveform.h"
#include "lcd.h"
#include "xil_io.h"
#include <math.h>

extern double g_cal_k;

#define M_L  60
#define M_R  30
#define M_T  25
#define M_B  40
#define X0   M_L
#define Y0   M_T
#define X1   (LCD_WIDTH  - M_R)
#define Y1   (LCD_HEIGHT - M_B)
#define PW   (X1 - X0)
#define PH   ((Y1 - Y0)/2.5)
#define MAX_SIG_BINS   64

/* 用修正后的谐波幅值重建波形 (同相叠加) */
static void draw_wave(int n_periods)
{
    static u32  buf[FFT_FRAME_SAMPLES];
    int         i, x;

    DMA_FFT_GetAvgData(buf);

    FFT_Result res;
    FFT_GetResult(buf, &res);
    if (res.h_cnt == 0) return;

    LCD_Clear(LCD_BLACK);
    POINT_COLOR = LCD_WHITE;
    LCD_DrawRectangle(X0, Y0, X1, Y1, POINT_COLOR);

    /* Y轴量程: vpeak 已是合成波形峰值 (mV), Y轴标注 ±vpeak */
    double v_range = (double)(res.vpeak > 0 ? res.vpeak : 1);
    double y_mid   = (Y0 + Y1) / 2.0;
    double y_scl   = (double)PH / (2*v_range);
    int    prev_y  = -1;

    /* 时域波形统计: 从重建数据计算 Vpeak / Vpp / Vrms */
    double v_max  = -1e9;
    double v_min  =  1e9;
    double sum_sq = 0.0;

    for (x = 0; x < PW; x++) {
        double phase = (double)(2 * n_periods) * M_PI * (double)x / (double)PW;
        double v = 0.0;
        for (i = 0; i < res.h_cnt; i++)
            /* 使用 FFT 检测到的实际谐波阶次 (h_order[i]), 不再硬编码 1,2,3 */
            v += (double)res.h_mv[i] * sin(phase * (double)res.h_order[i]);

        /* 时域统计 */
        if (v > v_max) v_max = v;
        if (v < v_min) v_min = v;
        sum_sq += v * v;

        int y_px = (int)(y_mid - v * y_scl);
        if (y_px < Y0) y_px = Y0;
        if (y_px > Y1) y_px = Y1;

        if (prev_y >= 0) {
            POINT_COLOR = LCD_CYAN;
            LCD_DrawLine(X0 + x - 1, prev_y, X0 + x, y_px, POINT_COLOR);
        }
        prev_y = y_px;
    }

    /* 由时域重建数据计算电压值 (mV) */
    int vpp_td   = (int)(v_max - v_min + 0.5);                  /* 峰峰值 */
    int vpeak_td = (int)((fabs(v_max) > fabs(v_min) ? fabs(v_max) : fabs(v_min)) + 0.5); /* 峰值 */
    int vrms_td  = (int)(sqrt(sum_sq / (double)PW) + 0.5);      /* 有效值 */

    /* 零线 */
    POINT_COLOR = LCD_GRAY;
    LCD_DrawLine(X0, (int)y_mid, X1, (int)y_mid, POINT_COLOR);

    /* Y轴标注 */
    {
        char yl[16];
        POINT_COLOR = LCD_WHITE; BACK_COLOR = LCD_BLACK;
        snprintf(yl, sizeof(yl), "+%dmV", (int)v_range);
        LCD_ShowString(X0 - 48, Y0,      48, 16, 12, 0, (u8*)yl);
        snprintf(yl, sizeof(yl), "-%dmV", (int)v_range);
        LCD_ShowString(X0 - 48, Y1 - 12, 48, 16, 12, 0, (u8*)yl);
    }

    if (n_periods == 3) {
        POINT_COLOR = LCD_WHITE;
        LCD_ShowString(X0,          Y1+4, 30, 16, 12, 0, (u8*)"0");
        LCD_ShowString(X0 + PW/3,   Y1+4, 30, 16, 12, 0, (u8*)"T");
        LCD_ShowString(X0 + 2*PW/3, Y1+4, 30, 16, 12, 0, (u8*)"2T");
        LCD_ShowString(X1 - 30,     Y1+4, 30, 16, 12, 0, (u8*)"3T");
    } else {
        POINT_COLOR = LCD_WHITE;
        LCD_ShowString(X0,      Y1+4, 30, 16, 12, 0, (u8*)"0");
        LCD_ShowString(X1 - 30, Y1+4, 30, 16, 12, 0, (u8*)"T");
    }

    {
        char s[64];
        POINT_COLOR = LCD_YELLOW;
        /* 电压值由时域重建波形数据计算 (谐波幅值分量来自频域) */
        snprintf(s, sizeof(s), "Vpp=%d Vrms=%d",
                 vpp_td, vrms_td);
        LCD_ShowString(X0, 2, PW, 16, 12, 0, (u8*)s);
    }
    {
        int tx = X0, ty = Y1+16;
        POINT_COLOR = LCD_CYAN; BACK_COLOR = LCD_BLACK;
        for (i = 0; i < res.h_cnt; i++) {
            char lb[32];
            int f_khz_d1 = (int)(res.h_freq[i] * 10.0 + 0.5);
            snprintf(lb, sizeof(lb), "H%d %d.%dk:%-4dmV",
                     res.h_order[i], f_khz_d1/10, f_khz_d1%10, res.h_mv[i]);
            int w = (int)strlen(lb) * 6;
            if (tx + w > X1) { tx = X0; ty += 14; }
            LCD_ShowString(tx, ty, w, 16, 12, 0, (u8*)lb);
            tx += w;
        }
    }

    LCD_Refresh();
}

void DrawWaveform(void)  { draw_wave(3); }
void DrawOnePeriod(void) { draw_wave(1); }
