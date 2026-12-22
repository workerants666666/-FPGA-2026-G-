/**
 *****************************************************************************
 * @File   : waveform_ui.c
 * @Brief  : Complete UI renderer for the periodic-signal-analyser display.
 *
 * Drawing order (all off-screen, single refresh at end):
 *   1. Background fill
 *   2. Title bar
 *   3. Waveform frame + grid + zero-axis
 *   4. Parameter panel
 *   5. Waveform trace
 *   6. Bottom hints
 *
 * No LCD_Clear() inside — the caller issues LCD_Refresh() once.
 *****************************************************************************
**/
#include "waveform_ui.h"
#include "COMMON.h"
#include "lcd.h"

/* ================================================================ *
 *  Forward / helper                                                 *
 * ================================================================ */
static void draw_param_line(uint16_t x, uint16_t y,
                            const uint8_t *label,
                            uint32_t value,
                            const uint8_t *unit,
                            uint8_t size);
static void draw_freq_line(uint16_t x, uint16_t y,
                           uint32_t freq_hz,
                           uint8_t size);
static uint16_t map_sample_y(int16_t sample_mv,
                             int16_t max_abs_mv,
                             uint16_t zero_y,
                             uint16_t half_range);

/* ================================================================ *
 *  Module state                                                     *
 * ================================================================ */
static uint8_t  ui_periods    = 1U;           /* 1 or 3                */
static int      ui_initialised = 0;

/* ================================================================ *
 *  Init                                                            *
 * ================================================================ */
void WaveformUI_Init(void)
{
    ui_periods    = 1U;
    ui_initialised = 1;
}

void WaveformUI_SetPeriods(uint8_t periods)
{
    if (periods == 1U || periods == 3U) {
        ui_periods = periods;
    }
}

uint8_t WaveformUI_GetPeriods(void)
{
    return ui_periods;
}

/* ================================================================ *
 *  Full render entry point                                          *
 * ================================================================ */
void WaveformUI_Render(const WaveformData *data)
{
    uint32_t total_count;

    if (data == NULL || data->valid == 0U ||
        data->samples == NULL || data->sample_count == 0U) {
        return;
    }

    /* ---- 1. Background ---- */
    WaveformUI_DrawBackground();

    /* ---- 2. Title bar ---- */
    WaveformUI_DrawTitle(ui_periods);

    /* ---- 3. Grid & frame ---- */
    WaveformUI_DrawGrid();

    /* ---- 4. Parameter panel ---- */
    WaveformUI_DrawParams(data);

    /* ---- 5. Waveform trace ---- */
    total_count = data->sample_count * (uint32_t)ui_periods;
    WaveformUI_DrawTrace(data->samples, total_count, (uint32_t)ui_periods);

    /* ---- 6. Bottom hints ---- */
    WaveformUI_DrawHints();
}

/* ================================================================ *
 *  Update samples (future ADC path)                                  *
 * ================================================================ */
void WaveformUI_UpdateSamples(const int16_t *samples_mv,
                              uint32_t sample_count,
                              uint32_t sample_rate_hz,
                              uint32_t fundamental_hz)
{
    WaveformData adc_data;

    if (samples_mv == NULL || sample_count == 0U) {
        return;
    }

    adc_data.samples         = samples_mv;
    adc_data.sample_count    = sample_count;
    adc_data.sample_rate_hz  = sample_rate_hz;
    adc_data.fundamental_hz  = fundamental_hz;
    adc_data.upp_mv          = Waveform_CalculateUppMv(samples_mv, sample_count);
    adc_data.urms_mv         = Waveform_CalculateUrmsMv(samples_mv, sample_count);
    adc_data.periods_to_show = ui_periods;
    adc_data.valid           = 1U;

    WaveformUI_Render(&adc_data);
}

/* ================================================================ *
 *  1. Background fill (no LCD_Clear — no auto-refresh)              *
 * ================================================================ */
void WaveformUI_DrawBackground(void)
{
    LCD_Color_Fill(0, 0, (uint16_t)(LCD_WIDTH - 1U),
                   (uint16_t)(LCD_HEIGHT - 1U), WUI_BG);
}

/* ================================================================ *
 *  2. Title bar  (y = 0 .. 39)                                     *
 * ================================================================ */
void WaveformUI_DrawTitle(uint8_t periods)
{
    /* solid title background */
    LCD_Color_Fill(0, (uint16_t)WUI_TITLE_Y0,
                   (uint16_t)(LCD_WIDTH - 1U),
                   (uint16_t)WUI_TITLE_Y1, WUI_TITLE_BG);

    POINT_COLOR = WUI_TEXT;
    BACK_COLOR  = WUI_TITLE_BG;

    /* left: project name */
    LCD_ShowString(5U, 4U, 200U, 34U, 16U, 1U,
                   (uint8_t *)"PERIODIC SIGNAL ANALYZER");

    /* centre: domain */
    LCD_ShowString(300U, 4U, 140U, 34U, 16U, 1U,
                   (uint8_t *)"TIME DOMAIN");

    /* right: period count */
    if (periods == 1U) {
        LCD_ShowString(620U, 4U, 170U, 34U, 16U, 1U,
                       (uint8_t *)"PERIODS: 1");
    } else {
        LCD_ShowString(620U, 4U, 170U, 34U, 16U, 1U,
                       (uint8_t *)"PERIODS: 3");
    }
}

/* ================================================================ *
 *  3. Grid, frame, zero axis                                        *
 * ================================================================ */
void WaveformUI_DrawGrid(void)
{
    uint16_t i, x, y;

    /* ---- outer frame ---- */
    LCD_DrawRectangle((uint16_t)WUI_PLOT_X0, (uint16_t)WUI_PLOT_Y0,
                      (uint16_t)WUI_PLOT_X1, (uint16_t)WUI_PLOT_Y1,
                      WUI_FRAME);

    /* ---- horizontal grid lines ---- */
    for (i = 0U; i <= WUI_GRID_ROWS; i++) {
        y = (uint16_t)(WUI_PLOT_Y0 + i * WUI_Y_STEP);
        if (y > (uint16_t)WUI_PLOT_Y1) {
            y = (uint16_t)WUI_PLOT_Y1;
        }
        LCD_DrawLine((uint16_t)WUI_PLOT_X0, y,
                     (uint16_t)WUI_PLOT_X1, y, WUI_GRID);
    }

    /* ---- vertical grid lines ---- */
    for (i = 0U; i <= WUI_GRID_COLS; i++) {
        x = (uint16_t)(WUI_PLOT_X0 + i * WUI_X_STEP);
        if (x > (uint16_t)WUI_PLOT_X1) {
            x = (uint16_t)WUI_PLOT_X1;
        }
        LCD_DrawLine(x, (uint16_t)WUI_PLOT_Y0,
                     x, (uint16_t)WUI_PLOT_Y1, WUI_GRID);
    }

    /* ---- zero-level axis (brighter) ---- */
    LCD_DrawLine((uint16_t)WUI_PLOT_X0, (uint16_t)WUI_ZERO_Y,
                 (uint16_t)WUI_PLOT_X1, (uint16_t)WUI_ZERO_Y,
                 WUI_ZERO_AXIS);
}

/* ================================================================ *
 *  4. Parameter panel  (right-hand side)                            *
 * ================================================================ */
void WaveformUI_DrawParams(const WaveformData *data)
{
    uint16_t x_label = 645U;
    uint16_t line_w  = 156U;

    if (data == NULL || data->valid == 0U) {
        return;
    }

    /* dark panel background */
    LCD_Color_Fill((uint16_t)WUI_PARAM_X0, (uint16_t)WUI_PARAM_Y0,
                   (uint16_t)WUI_PARAM_X1, (uint16_t)WUI_PARAM_Y1,
                   WUI_PARAM_BG);

    POINT_COLOR = WUI_TEXT;
    BACK_COLOR  = WUI_PARAM_BG;

    /* vertical separator line */
    LCD_DrawLine((uint16_t)WUI_PARAM_X0, (uint16_t)WUI_PARAM_Y0,
                 (uint16_t)WUI_PARAM_X0, (uint16_t)WUI_PARAM_Y1,
                 WUI_FRAME);

    /* ---- UPP ---- */
    draw_param_line(x_label, 80U,
                    (const uint8_t *)"UPP:", data->upp_mv,
                    (const uint8_t *)"mV", 16U);

    /* ---- URMS ---- */
    draw_param_line(x_label, 120U,
                    (const uint8_t *)"URMS:", data->urms_mv,
                    (const uint8_t *)"mV", 16U);

    /* ---- F1 ---- */
    draw_freq_line(x_label, 160U, data->fundamental_hz, 16U);

    /* ---- MODE ---- */
    LCD_ShowString(x_label, 200U, line_w, 18U, 16U, 1U,
                   (uint8_t *)"MODE: TIME");

    /* ---- PERIODS ---- */
    LCD_ShowString(x_label, 230U, line_w, 18U, 16U, 1U,
                   (uint8_t *)"PERIODS:");
    if (ui_periods == 1U) {
        LCD_ShowChar(x_label + 72U, 230U, '1', 16U, 1U);
    } else {
        LCD_ShowChar(x_label + 72U, 230U, '3', 16U, 1U);
    }
}

/* ================================================================ *
 *  5. Waveform trace                                                *
 *  Draws the signal as connected line segments across the plot.     *
 *  Uses int64 for intermediate multiply to avoid 32-bit overflow.   *
 * ================================================================ */
void WaveformUI_DrawTrace(const int16_t *samples,
                          uint32_t total_count,
                          uint32_t periods)
{
    uint32_t i;
    int16_t  max_abs, max_val, min_val;
    uint16_t half_range;
    uint16_t prev_x, prev_y;
    uint16_t cur_x, cur_y;
    int      first_point;
    uint32_t base_count;
    uint16_t plot_w;

    if (samples == NULL || total_count < 2U || periods == 0U) {
        return;
    }

    /* ---- find amplitude for scaling ---- */
    max_val = samples[0];
    min_val = samples[0];
    base_count = total_count / periods;    /* samples per period */

    for (i = 1U; i < total_count; i++) {
        int16_t v;
        if (periods > 1U) {
            v = samples[i % base_count];
        } else {
            v = samples[i];
        }
        if (v > max_val) max_val = v;
        if (v < min_val) min_val = v;
    }

    /* max absolute */
    if (max_val < 0) max_val = (int16_t)(-(int32_t)max_val);
    if (min_val < 0) min_val = (int16_t)(-(int32_t)min_val);
    max_abs = (max_val > min_val) ? max_val : min_val;
    if (max_abs == 0) {
        max_abs = 1;   /* avoid divide-by-zero */
    }

    /* add ~12% headroom so waveform doesn't touch frame edges */
    max_abs = (int16_t)(((int32_t)max_abs * 9) / 8);

    half_range = (uint16_t)((WUI_PLOT_H - 1U) / 2U);   /* 185 */
    if (half_range > 5U) {
        half_range = (uint16_t)((uint32_t)half_range * 85U / 100U);  /* ~157 */
    }

    plot_w = (uint16_t)WUI_PLOT_W;

    /* ---- draw polyline ---- */
    first_point = 1;
    prev_x = (uint16_t)WUI_PLOT_X0;
    prev_y = (uint16_t)WUI_ZERO_Y;

    for (i = 0U; i < total_count; i++) {
        int16_t sample_mv;

        if (periods > 1U && total_count > base_count) {
            sample_mv = samples[i % base_count];
        } else {
            sample_mv = samples[i];
        }

        /* x position */
        cur_x = (uint16_t)WUI_PLOT_X0
                + (uint16_t)(((uint64_t)i * (uint64_t)plot_w) / (uint64_t)(total_count - 1U));

        if (cur_x > (uint16_t)WUI_PLOT_X1) {
            cur_x = (uint16_t)WUI_PLOT_X1;
        }

        /* y position */
        cur_y = map_sample_y(sample_mv, max_abs,
                             (uint16_t)WUI_ZERO_Y, half_range);

        /* draw segment */
        if (!first_point) {
            LCD_DrawLine(prev_x, prev_y, cur_x, cur_y, WUI_WAVE);
        }

        prev_x = cur_x;
        prev_y = cur_y;
        first_point = 0;
    }
}

/* ================================================================ *
 *  6. Bottom hints                                                  *
 * ================================================================ */
void WaveformUI_DrawHints(void)
{
    POINT_COLOR = WUI_GRID;
    BACK_COLOR  = WUI_BG;

    LCD_Color_Fill(0, (uint16_t)WUI_HINT_Y0,
                   (uint16_t)(LCD_WIDTH - 1U),
                   (uint16_t)WUI_HINT_Y1, WUI_BG);

    LCD_ShowString(5U, (uint16_t)(WUI_HINT_Y0 + 2U),
                   390U, 38U, 12U, 1U,
                   (uint8_t *)"UART KEY 1: ONE PERIOD");

    LCD_ShowString(410U, (uint16_t)(WUI_HINT_Y0 + 2U),
                   390U, 38U, 12U, 1U,
                   (uint8_t *)"UART KEY 3: THREE PERIODS");
}

/* ================================================================ *
 *  Helpers                                                          *
 * ================================================================ */

/*
 * Draw a single parameter line:  "LABEL:  VALUE UNIT"
 *   x, y   — top-left of the line
 *   label  — e.g. "UPP:"
 *   value  — numeric value
 *   unit   — unit string e.g. "mV"
 *   size   — font size (12/16/24/32)
 */
static void draw_param_line(uint16_t x, uint16_t y,
                            const uint8_t *label,
                            uint32_t value,
                            const uint8_t *unit,
                            uint8_t size)
{
    uint16_t char_w;
    uint16_t x_val;

    char_w = (uint16_t)(size / 2U);             /* char width for this font */
    (void)char_w;                                /* used implicitly below   */

    /* label string */
    LCD_ShowString(x, y, 100U, (uint16_t)size, size, 1U, (uint8_t *)label);

    /* value digits (max 6 digits for mV, max range 200 mV peak => 400 Upp) */
    x_val = x + 50U;
    LCD_ShowNum(x_val, y, value, 5U, size);

    /* unit */
    LCD_ShowString((uint16_t)(x_val + (uint16_t)(5U * size / 2U)), y,
                   60U, (uint16_t)size, size, 1U, (uint8_t *)unit);
}

/*
 * Draw frequency line: "F1:  XX.X kHz"
 * Handles one decimal place using only integer arithmetic.
 */
static void draw_freq_line(uint16_t x, uint16_t y,
                           uint32_t freq_hz,
                           uint8_t size)
{
    uint32_t khz_int;      /* integer kHz part        */
    uint32_t khz_frac;     /* one decimal digit (0-9) */

    khz_int  = freq_hz / 1000U;
    khz_frac = (freq_hz % 1000U) / 100U;

    LCD_ShowString(x, y, 50U, (uint16_t)size, size, 1U, (uint8_t *)"F1:");

    /* integer part */
    LCD_ShowNum((uint16_t)(x + 30U), y, khz_int, 2U, size);

    /* decimal point */
    LCD_ShowChar((uint16_t)(x + 30U + 2U * (uint16_t)(size / 2U)), y,
                 '.', size, 1U);

    /* fractional digit */
    LCD_ShowNum((uint16_t)(x + 30U + 3U * (uint16_t)(size / 2U)), y,
                khz_frac, 1U, size);

    /* unit */
    LCD_ShowString((uint16_t)(x + 30U + 4U * (uint16_t)(size / 2U)), y,
                   90U, (uint16_t)size, size, 1U, (uint8_t *)"kHz");
}

/*
 * Map a sample value (mV) to screen Y.
 *   sample_mv  — signed mV
 *   max_abs_mv — positive amplitude ceiling
 *   zero_y     — screen Y of the zero-volt axis
 *   half_range — pixels from zero to max deflection (up or down)
 *
 * Positive → upward (smaller Y), negative → downward (larger Y).
 * Clamped to [WUI_PLOT_Y0, WUI_PLOT_Y1].
 */
static uint16_t map_sample_y(int16_t sample_mv,
                             int16_t max_abs_mv,
                             uint16_t zero_y,
                             uint16_t half_range)
{
    int32_t offset;
    int32_t result;

    if (max_abs_mv <= 0) {
        max_abs_mv = 1;
    }

    /* offset in pixels from zero: positive mv → negative pixel offset (up) */
    offset = ((int32_t)sample_mv * (int32_t)half_range) / (int32_t)max_abs_mv;

    result = (int32_t)zero_y - offset;

    /* hard-clamp */
    if (result < (int32_t)WUI_PLOT_Y0) {
        result = (int32_t)WUI_PLOT_Y0;
    }
    if (result > (int32_t)WUI_PLOT_Y1) {
        result = (int32_t)WUI_PLOT_Y1;
    }

    return (uint16_t)result;
}

/* ================================================================ *
 *  7. FFT Spectrum stub (reserved for future use)                   *
 * ================================================================ */

/* Internal unpacked magnitude buffer — 8192 × uint32_t (32 KiB).
 * Placed in .bss, so no flash cost. */
static uint32_t  fft_mag_buf[FFT_NUM_BINS];
static SpectrumData fft_spectrum;

void WaveformUI_UpdateSpectrum(const uint32_t *packed_fft,
                               uint32_t num_bins,
                               uint32_t sample_rate_hz,
                               uint32_t fundamental_hz)
{
    uint32_t i;

    if (packed_fft == NULL || num_bins == 0U || num_bins > FFT_NUM_BINS) {
        return;
    }

    /* Unpack: extract magnitude from each 32-bit word */
    for (i = 0U; i < num_bins; i++) {
        fft_mag_buf[i] = FFT_GET_MAG(packed_fft[i]);
    }

    fft_spectrum.packed          = packed_fft;
    fft_spectrum.num_bins        = num_bins;
    fft_spectrum.sample_rate_hz  = sample_rate_hz;
    fft_spectrum.fundamental_hz  = fundamental_hz;
    fft_spectrum.valid           = 1U;

    /*
     * TODO: call spectrum rendering here when implemented, e.g.:
     *   WaveformUI_DrawSpectrum(&fft_spectrum, fft_mag_buf);
     *   LCD_Refresh();
     */
    (void)fft_mag_buf;    /* suppress unused warning until spectrum draw exists */
    (void)fft_spectrum;
}
