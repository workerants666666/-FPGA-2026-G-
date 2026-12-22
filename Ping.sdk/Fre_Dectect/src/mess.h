#ifndef MESS_H_
#define MESS_H_

#include "COMMON.h"

extern double g_cal_k;
extern int    g_filter_mode;   /* 0=婊ゆ尝妯″紡, 1=鐩撮��, EMIO2 鐢靛钩鐩磋 */

#define MAX_HARMONICS   3      /* 鏈�澶氭娴� 16 鏉¤皭娉� (鍚熀娉�), 瑕嗙洊 10 娆′互涓� */

typedef struct {
    double f_khz;
    double urms;               /* Parseval Urms (mV) */
    int    vpp_td;             /* 鏃跺煙Vpp (mV) */
    int    vpp_fd;             /* 棰戝煙Vpp = 2*Vpeak (mV) */
    int    vrms_fd;            /* 棰戝煙Vrms (mV) */
    int    vpeak;              /* 棰戝煙宄板�� (mV) */
    int    h_cnt;              /* 瀹為檯妫�娴嬪埌鐨勮皭娉㈡潯鏁� (鍚熀娉�) */
    double h_freq[MAX_HARMONICS];   /* 璋愭尝棰戠巼 (kHz), 鎸夐鐜囧崌搴� */
    int    h_mv[MAX_HARMONICS];     /* 璋愭尝骞呭�� (mV), 涓� h_freq[] 瀵瑰簲 */
    int    h_order[MAX_HARMONICS];  /* 璋愭尝闃舵 (鍩烘尝=1, H2=2, ...), 涓� h_freq[] 瀵瑰簲 */
    u32   *clean;
} FFT_Result;

void DrawFFTSpectrum(void);
void DrawRawSpectrum(void);
void FFT_GetResult(u32 *buf, FFT_Result *r);
void CalcVoltage(FFT_Result *r);

#endif
