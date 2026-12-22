/**
 * mess.c  --  FFT频谱LCD柱状图 + 基波/谐波识别
 *
 * 数据流:
 *   DMA_FFT_GetAvgData -> 原始频谱buf
 *   FFT_GetResult       -> 找基波/谐波, 生成干净频谱clean_buf
 *   DrawFFTSpectrum     -> 用clean_buf画柱状图(只显示基波+谐波)
 *
 * 干净频谱: 每个谐波峰动态向两边扩展, >噪声底限*3则累加 (绝对阈值)
 * 谐波识别: 用5个候选基波, 检查1x/2x/3x位置+-3 bin邻域是否有峰,
 *           匹配数最多的候选当选基波, 匹配峰为谐波H1/H2/H3
 * Urms:     Parseval定理, 全频段range平方和开根, 含DC
 * Vpp_td:   时域Vpp, 从AXI GPIO读取
 */
#include "mess.h"
#include "lcd.h"
#include "xil_io.h"
#include <math.h>

double g_cal_k = 0.40;       /* range->mV换算系数, EMIO2按键调节 */
int    g_filter_mode = 1;    /* 0=滤波模式(补偿), 1=直通(不补偿), 由 EMIO2 电平控制 */

/* 滤波模式频率相关增益: 直通模式返回 1.0, 滤波模式按频率补偿 */
static double filter_gain(double f_khz)
{
    if(g_filter_mode)return 1.0;     /* 直通模式 (EMIO2=1), 不补偿 */
    if(f_khz>=117  && f_khz<= 148) return 1.016;
    if(f_khz>=148  && f_khz<= 171) return 1.028;
    if(f_khz>=171  && f_khz<= 222) return 1.042;
    if(f_khz>=222  && f_khz<= 264) return 1.059;
    if(f_khz>=264  && f_khz<= 306) return 1.077;
    if(f_khz>=306  && f_khz<= 346) return 1.116;
    if(f_khz>=346  && f_khz<= 411) return 1.136;
    if(f_khz>=411  && f_khz<= 441) return 1.157;
    if(f_khz>=441  && f_khz<= 471) return 1.179;
    if(f_khz>=471  && f_khz<= 500) return 1.201;
    return 1.0;

}

#define NB           (FFT_FRAME_SAMPLES / 2)   /* 4096 bins */
#define BIN_HZ       (2000000.0 / (double)FFT_FRAME_SAMPLES)  /* CODEX CHANGE: Use exact FFT bin spacing. */
#define BIN_LO       33                        /* 8kHz起始bin, 跳过低频噪声 */
#define TH_RATIO     0.025                     /* CODEX CHANGE: Lower peak gate so small components are not missed. */
#define Y_MV         350.0                    /* Y轴满量程 350mV */
#define EXPAND_GAP   10                         /* CODEX CHANGE: Stop local energy integration before it eats other tones. */
#define PEAK_SEARCH_SPAN   4                   /* CODEX CHANGE: Search near the expected harmonic bin. */
#define ENERGY_MAX_RADIUS  32                  /* CODEX CHANGE: Bound leakage energy around each component. */
#define ENERGY_SIDE_RATIO  0.012               /* CODEX CHANGE: Relative floor for local leakage tails. */
#define ENERGY_BIN_LO      1                   /* CODEX CHANGE: Keep low-side leakage for tones near 8 kHz. */
#define Uplpad_Num 32
/* 绘图布局 */
#define ML 60
#define MR 30
#define MT 25
#define MB 55
#define X0 ML
#define Y0 MT
#define X1 (LCD_WIDTH  - MR)
#define Y1 (LCD_HEIGHT - MB)
#define PW (X1 - X0)
#define PH (Y1 - Y0)

/* 画垂直柱条, 超出顶部自动裁剪 */
static void vbar(int x, int y0, int h)
{
    int y1 = y0 - h;
    if (h <= 0 || x < X0 || x > X1) return;
    if (y1 < Y0) y1 = Y0;
    LCD_DrawLine(x, y0, x, y1, POINT_COLOR);
}

/* ================================================================ */

void DrawFFTSpectrum(void)
{
    static u32 buf[FFT_FRAME_SAMPLES];
    u32  max_r = 0U;
    int  i, x;

    /* 1. 取20帧平均FFT数据 */
    DMA_FFT_GetAvgData(buf);

    /* 2. Parseval累加(全频段, 含DC) */
    double ss = 0.0;
    for (i = 1; i < NB; i++) {
        u32 r = buf[2U*(u32)i];
        ss += (double)r * (double)r;
    }

    /* 3. 基波/谐波识别 + 生成干净频谱 */
    FFT_Result res;
    FFT_GetResult(buf, &res);
    u32 *clean = res.clean;

    /* 4. 在干净频谱上找最大range(用于柱条归一化) */
    for (i = BIN_LO; i < NB; i++) {
        u32 r = clean[2U*(u32)i];
        if (r > max_r) max_r = r;
    }

    /* 5. 清屏黑底, 无数据则返回 */
    LCD_Clear(LCD_BLACK);
    POINT_COLOR = LCD_WHITE; BACK_COLOR = LCD_BLACK;
    if (max_r == 0U) { LCD_Refresh(); return; }

    /* 6. 坐标框 + Y轴4等分刻度线 */
    LCD_DrawRectangle(X0, Y0, X1, Y1, LCD_WHITE);
    for (i = 0; i <= 4; i++)
        LCD_DrawLine(X0-5, Y1 - i*PH/4, X0, Y1 - i*PH/4, LCD_WHITE);

    /* 7. H1/H2/H3在频域实际位置画柱条 */
    int yr = (int)(Y_MV / g_cal_k);
    int bar_w = 6;                               /* 柱宽(像素) */
    POINT_COLOR = LCD_GREEN;
    for (i = 0; i < res.h_cnt && i < MAX_HARMONICS; i++) {
        int bin = (int)(res.h_freq[i] * 1000.0 / BIN_HZ + 0.5);
        int bx  = X0 + (int)((u64)(bin - BIN_LO) * (u64)PW / (u64)(NB - BIN_LO));
        int h   = (int)((u64)res.h_mv[i] * (u64)PH / (u64)yr);
        if (h > PH) h = PH;
        if (h > 0) {
            for (int dx = -bar_w/2; dx < bar_w/2; dx++)
                vbar(bx + dx, Y1, h);
        }
    }

    /* 8. X轴: H1/H2/H3频率标注 */
    POINT_COLOR = LCD_WHITE; BACK_COLOR = LCD_BLACK;
    for (i = 0; i < res.h_cnt && i < MAX_HARMONICS; i++) {
        char lb[16];
        int bin = (int)(res.h_freq[i] * 1000.0 / BIN_HZ + 0.5);
        int bx  = X0 + (int)((u64)(bin - BIN_LO) * (u64)PW / (u64)(NB - BIN_LO));
        snprintf(lb, sizeof(lb), "H%d", res.h_order[i]);
        LCD_ShowString(bx - 10, Y1 + 4, 24, 16, 12, 0, (u8*)lb);
    }

    /* 9. 谐波列表: H1/H2/H3 频率+幅值 */
    {
        int tx = X0, ty = Y1+18;
        POINT_COLOR = LCD_CYAN; BACK_COLOR = LCD_BLACK;
        for (i = 0; i < res.h_cnt; i++) {
            char s[32];
            snprintf(s, sizeof(s), "H%d %.1fk:%-4dmV", res.h_order[i], res.h_freq[i], res.h_mv[i]);
            int w = (int)strlen(s) * 6;
            if (tx + w > X1) { tx = X0; ty += 14; }
            LCD_ShowString(tx, ty, w, 16, 12, 0, (u8*)s);
            tx += w;
        }
    }

    /* 10. 顶部标题栏: 基频 / H1 / Vpeak / Vpp_fd / Vrms_fd / CAL_K */
    {
        char s[96];
        POINT_COLOR = LCD_YELLOW; BACK_COLOR = LCD_BLACK;
        snprintf(s, sizeof(s), "F=%.1fk H1=%d K=%.2f",
                 res.h_freq[0], res.h_mv[0], g_cal_k);
        LCD_ShowString(X0, 2, PW, 16, 12, 0, (u8*)s);
    }

    LCD_Refresh();
}

/* ================================================================
 * DrawRawSpectrum  --  测试用: 直接显示原始频谱柱状图
 *
 * 不做谐波识别, 不做干净频谱, 不做DC偏置, 所有 bin 原样画出.
 * 最大值归一化到满量程, 柱条颜色为绿色.
 * ================================================================ */
void DrawRawSpectrum(void)
{
    static u32 buf[FFT_FRAME_SAMPLES];
    int  i, x;

    /* 1. 取FFT平均数据 */
    DMA_FFT_GetAvgData(buf);

    /* 2. 全频段找最大值 (用于柱条归一化) */
    u32 max_r = 0U;
    int max_bin = BIN_LO;
    for (i = BIN_LO; i < NB; i++) {
        u32 r = buf[2U*(u32)i];
        if (r > max_r) { max_r = r; max_bin = i; }
    }

    /* 3. 清屏, 无数据则返回 */
    LCD_Clear(LCD_BLACK);
    POINT_COLOR = LCD_WHITE; BACK_COLOR = LCD_BLACK;
    if (max_r == 0U) { LCD_Refresh(); return; }

    /* 4. 坐标框 + Y轴4等分刻度 */
    LCD_DrawRectangle(X0, Y0, X1, Y1, LCD_WHITE);
    for (i = 0; i <= 4; i++)
        LCD_DrawLine(X0-5, Y1 - i*PH/4, X0, Y1 - i*PH/4, LCD_WHITE);

    /* 5. 原始柱条: 所有bin直接画出, 最大值归一化到满Y */
    for (x = 0; x < PW; x++) {
        int b0 = BIN_LO + (int)((u64)x     *(u64)(NB-BIN_LO)/(u64)PW);
        int b1 = BIN_LO + (int)((u64)(x+1) *(u64)(NB-BIN_LO)/(u64)PW);
        u32 m = 0U;
        for (int j = b0; j < b1 && j < NB; j++) {
            u32 r = buf[2U*(u32)j]; if (r > m) m = r;
        }
        /* 直接用 max_r 归一化到 PH, 不设阈值 */
        int h = (int)((u64)m * (u64)PH / (u64)max_r);
        if (h > PH) h = PH;
        if (h > 0) { POINT_COLOR = LCD_GREEN; vbar(X0+x, Y1, h); }
    }

    /* 6. X轴标注 */
    POINT_COLOR = LCD_WHITE; BACK_COLOR = LCD_BLACK;
    LCD_ShowString(X0,    Y1+4, 20, 16, 12, 0, (u8*)"8k");
    LCD_ShowString(X1-20, Y1+4, 20, 16, 12, 0, (u8*)"1M");

    /* 7. 标题: 峰值bin + 频率 + CAL_K */
    {
        char s[64];
        POINT_COLOR = LCD_YELLOW; BACK_COLOR = LCD_BLACK;
        snprintf(s, sizeof(s), "RAW  Bin=%d  %.1fkHz  max=%d  K=%.2f",
                 max_bin, (double)max_bin * BIN_HZ / 1000.0, max_r, g_cal_k);
        LCD_ShowString(X0, 2, PW, 16, 12, 0, (u8*)s);
    }

    LCD_Refresh();
}

/* ================================================================
 * FFT_GetResult  --  从原始FFT buffer中识别基波/谐波, 生成干净频谱
 *
 * 步骤:
 *   1. 全频段遍历: Parseval累加 + 找max(跳过8kHz以下)
 *   2. 分组: 连续>5%*max的bin合并为一组, 每组取峰值
 *   3. 选top-10峰值按range降序
 *   4. 用top-5低频峰作为候选基波:
 *      每个候选检查1x/2x/3x频率 +-3 bin邻域是否有峰
 *      匹配数最多的候选当选基波, 匹配峰为谐波
 *   5. 噪声底限=bin1~BIN_LO均值*3, 谐波左右功率积分(sum buf^2),
 *      连续低于噪声>=EXPAND_GAP个bin才停止, sqrt(功率和)=等效幅值
 *   6. 电压值: h_mv = equiv * g_cal_k (等效幅值, 补偿scalloping损失)
 * ================================================================ */
/* CODEX CHANGE: Estimate one component from bounded local energy, not one bin. */
static u32 FFT_ComponentEnergy(u32 *buf, int n_bins, int expect_bin,
                               u32 noise_th, int guard_radius, int *peak_bin)
{
    int lo = expect_bin - PEAK_SEARCH_SPAN;
    int hi = expect_bin + PEAK_SEARCH_SPAN;
    if (lo < BIN_LO) lo = BIN_LO;
    if (hi >= n_bins) hi = n_bins - 1;

    u32 best_v = 0U;
    int best_b = expect_bin;
    for (int j = lo; j <= hi; j++) {
        u32 v = buf[2U*(u32)j];
        if (v > best_v) { best_v = v; best_b = j; }
    }
    if (peak_bin) *peak_bin = best_b;
    if (best_v == 0U) return 0U;

    int radius = guard_radius;
    if (radius > ENERGY_MAX_RADIUS) radius = ENERGY_MAX_RADIUS;
    if (radius < PEAK_SEARCH_SPAN) radius = PEAK_SEARCH_SPAN;

    u32 stop_th = noise_th;
    u32 rel_th = (u32)((double)best_v * ENERGY_SIDE_RATIO);
    if (rel_th > stop_th) stop_th = rel_th;

    int left_limit = best_b - radius;
    int right_limit = best_b + radius;
    if (left_limit < ENERGY_BIN_LO) left_limit = ENERGY_BIN_LO;
    if (right_limit >= n_bins) right_limit = n_bins - 1;

    int left_keep = best_b, right_keep = best_b;
    int below = 0;
    for (int j = best_b - 1; j >= left_limit; j--) {
        u32 v = buf[2U*(u32)j];
        if (v > stop_th) { left_keep = j; below = 0; }
        else if (++below >= EXPAND_GAP) break;
    }

    below = 0;
    for (int j = best_b + 1; j <= right_limit; j++) {
        u32 v = buf[2U*(u32)j];
        if (v > stop_th) { right_keep = j; below = 0; }
        else if (++below >= EXPAND_GAP) break;
    }

    u64 psum = 0U;
    for (int j = left_keep; j <= right_keep; j++) {
        u32 v = buf[2U*(u32)j];
        psum += (u64)v * (u64)v;
    }
    return (u32)(sqrt((double)psum) + 0.5);
}

void FFT_GetResult(u32 *buf, FFT_Result *r)
{
    static u32 clean_buf[FFT_FRAME_SAMPLES];
    int i, n_bins = NB;

    memset(clean_buf, 0, sizeof(clean_buf));
    /* CODEX CHANGE: Always clear stale result fields before a new spectrum solve. */
    memset(r, 0, sizeof(*r));
    r->clean = clean_buf;

    u32 max_r = 0U;
    double ss = 0.0;

    /* 遍历全频段: Parseval累加 + 找max */
    for (i = 0; i < n_bins; i++) {
        u32 v = buf[2U*(u32)i];
        ss += (double)v * (double)v;
        if (i >= BIN_LO && v > max_r) max_r = v;
    }
    if (max_r == 0U) { return; }

    /* 分组: 相邻>threshold的bin合并, 每组取峰值 */
    int   pk_b[64], pk_n = 0; u32 pk_r[64];
    u32   th = (u32)((double)max_r * TH_RATIO);
    int   in = 0;  u32 bv = 0U;  int bb = 0;

    for (i = BIN_LO; i < n_bins && pk_n < 64; i++) {
        u32 v = buf[2U*(u32)i];
        if (v >= th) { if (!in) { in=1; bv=0U; } if (v>bv) { bv=v; bb=i; } }
        else if (in)  { in=0; pk_b[pk_n]=bb; pk_r[pk_n]=bv; pk_n++; }
    }
    if (in) { pk_b[pk_n]=bb; pk_r[pk_n]=bv; pk_n++; }
    if (pk_n == 0) { return; }

    /* 选top-32峰值(按range降序), 足够覆盖高次谐波 */
    int   tp_b[32], tp_n = 0; u32 tp_r[32];
    for (int k = 0; k < 32 && k < pk_n; k++) {
        int bi = -1, br = -1;
        for (i = 0; i < pk_n; i++) if ((int)pk_r[i] > br) { br = (int)pk_r[i]; bi = i; }
        if (bi >= 0) { tp_b[tp_n] = pk_b[bi]; tp_r[tp_n] = pk_r[bi]; pk_r[bi] = 0U; tp_n++; }
    }

    /* 谐波系列匹配: 尝试top-5低频峰作为候选基波 */
    /* CODEX CHANGE: Start empty so even a single H1 uses integrated energy. */
    int   best_fund             = tp_b[0];
    int   best_h[MAX_HARMONICS]       = {0};
    u32   best_hr[MAX_HARMONICS]      = {0};
    int   best_h_order[MAX_HARMONICS] = {0};
    /* 噪声底限: bin 1~BIN_LO-1 均值*3, 作为动态扩展的绝对门槛 */
    double noise_sum = 0.0;
    for (i = 1; i < BIN_LO; i++) noise_sum += (double)buf[2U*(u32)i];
    u32 noise_th = (u32)(noise_sum / (double)(BIN_LO - 1) * 3.0);

    int   best_cnt  = 0;
    int   n_cand = (tp_n < 5) ? tp_n : 5;

    for (int c = 0; c < n_cand; c++) {
        int fund_bin = tp_b[c];
        if (fund_bin < BIN_LO) continue;

        int   h_bin[MAX_HARMONICS]   = {0};
        u32   h_r[MAX_HARMONICS]     = {0};
        int   h_order[MAX_HARMONICS] = {0};
        int   h_n = 0;

        /* 基波功率积分 (阶次固定为 1) */
        {
            int w_lo = fund_bin - 30; if (w_lo < BIN_LO) w_lo = BIN_LO;
            int w_hi = fund_bin + 30; if (w_hi >= n_bins) w_hi = n_bins - 1;
            u64 psum = 0;
            for (int j = w_lo; j <= w_hi; j++) {
                u32 v = buf[2U*(u32)j];
                psum += (u64)v * (u64)v;
            }
            u32 equiv = (u32)(sqrt((double)psum) + 0.5);
            clean_buf[2U*(u32)fund_bin] = equiv;
            h_bin[0] = fund_bin; h_r[0] = equiv; h_order[0] = 1; h_n = 1;
        }

        /* 遍历峰找谐波: bin/F与最近整数差<0.15, bin在基波~1MHz内 */
        double max_khz = 1000.0;
        int    max_bin = (int)(max_khz * 1000.0 / BIN_HZ);
        for (int p = 0; p < tp_n && h_n < MAX_HARMONICS; p++) {
            int   peak_bin = tp_b[p];
            u32   peak_r   = tp_r[p];
            if (peak_bin <= fund_bin || peak_bin > max_bin) continue;

            double ratio = (double)peak_bin / (double)fund_bin;
            int    order = (int)(ratio + 0.5);
            if (order < 2) continue;
            if (fabs(ratio - (double)order) >= 0.15) continue;

            if (peak_r >= th) {
                int w_lo = peak_bin - 30; if (w_lo < BIN_LO) w_lo = BIN_LO;
                int w_hi = peak_bin + 30; if (w_hi >= n_bins) w_hi = n_bins - 1;
                u64 psum = 0;
                for (int j = w_lo; j <= w_hi; j++) {
                    u32 v = buf[2U*(u32)j];
                    psum += (u64)v * (u64)v;
                }
                u32 equiv = (u32)(sqrt((double)psum) + 0.5);
                clean_buf[2U*(u32)peak_bin] = equiv;

                int pos = h_n;
                for (int j = 0; j < h_n; j++) if (peak_bin < h_bin[j]) { pos = j; break; }
                for (int j = h_n; j > pos; j--) {
                    h_bin[j]   = h_bin[j-1];
                    h_r[j]     = h_r[j-1];
                    h_order[j] = h_order[j-1];
                }
                h_bin[pos]   = peak_bin;
                h_r[pos]     = equiv;
                h_order[pos] = order;   /* 记录实际的谐波阶次, 如 2,3,4... */
                h_n++;
            }
        }

        if (h_n > best_cnt) {
            best_cnt = h_n;  best_fund = fund_bin;
            for (int j = 0; j < h_n; j++) {
                best_h[j]       = h_bin[j];
                best_hr[j]      = h_r[j];
                best_h_order[j] = h_order[j];
            }
        }
    }

    /* DC偏置显示: bin 0 > th则在干净频谱保留直流柱 */
    {
        u32 dc_v = buf[0];
        if (dc_v >= th) clean_buf[0] = dc_v;
    }

    /* 输出结果 */
    double k  = g_cal_k;
    double kr = k / 2.828427;
    u32    raw = Xil_In32(0x41200000);

    r->f_khz  = (double)best_fund * BIN_HZ / 1000.0;
    double fg = filter_gain(r->f_khz);   /* 滤波补偿: 仅g_filter_mode!=0时生效 */
    r->urms   = kr * sqrt(ss) / Uplpad_Num * fg;
    r->vpp_td = (int)((float)(raw & 0xFFF) * g_cal_k * 5.7 / Uplpad_Num * fg);
    r->h_cnt  = best_cnt;
    r->clean  = clean_buf;
    for (i = 0; i < best_cnt && i < MAX_HARMONICS; i++) {
        r->h_freq[i]  = (double)best_h[i] * BIN_HZ / 1000.0;
        r->h_mv[i]    = (int)((double)best_hr[i] * k / Uplpad_Num * fg);
        r->h_order[i] = best_h_order[i];   /* 谐波阶次: 基波=1, 其他为实际倍数 */
    }

    CalcVoltage(r);
}

/* ================================================================
 * CalcVoltage  --  由基波+谐波幅值计算频域 Vpp / Vrms / Vpeak
 *
 * 假设: 基波和谐波同相 (sin), 峰值处各分量叠加:
 *   Vpeak = H1 + H2 + H3      (mV, 各谐波幅值之和)
 *   Vpp   = 2 * Vpeak         (mV, 峰峰值)
 *   Vrms  = sqrt(Σ Hn²) / √2  (mV, 有效值)
 * ================================================================ */
void CalcVoltage(FFT_Result *r)
{
    double sum_sq = 0.0;
    int    sum_amp = 0;
    int    i;

    for (i = 0; i < r->h_cnt && i < MAX_HARMONICS; i++) {
        int mv = r->h_mv[i];
        sum_amp += mv;
        sum_sq  += (double)mv * (double)mv;
    }

    /* 各谐波同相叠加时, 合成波形峰值 = 各谐波幅值之和 */
    r->vpeak   = sum_amp/2;
    /* 峰峰值 = 2 × 峰值 */
    r->vpp_fd  = sum_amp;
    /* 有效值: sqrt( Σ(An²) / 2 ), An 为各谐波峰值幅值 */
    r->vrms_fd = (int)(sqrt(sum_sq / 2.0) + 0.5);
}
