/**
 *****************************************************************************
 * @File   : waveform_ui.h
 * @Brief  : Waveform display UI — grid, trace, parameter readout.
 *
 * Draws everything off-screen in the single framebuffer, then the caller
 * issues ONE LCD_Refresh().  No internal calls to LCD_Clear() or
 * LCD_Refresh() — the caller owns the refresh timing.
 *****************************************************************************
**/
#ifndef WAVEFORM_UI_H_
#define WAVEFORM_UI_H_

#include "waveform_demo.h"
#include <stdint.h>

/* ================================================================ *
 *  Colour palette  (RGB565)                                        *
 * ================================================================ */
/* Re-use existing LCD_xxx macros where possible.
 * New custom dark-theme colours defined here to avoid polluting lcd.h */
#define WUI_BG         0x0000U   /* black background            */
#define WUI_TITLE_BG   0x18E3U   /* dark blue title bar          */
#define WUI_GRID       0x39E7U   /* dark grey grid               */
#define WUI_ZERO_AXIS  0x8410U   /* medium-grey zero axis        */
#define WUI_FRAME      0xAD55U   /* light-grey frame border      */
#define WUI_WAVE       0x07E0U   /* green waveform               */
#define WUI_TEXT        0xFFFFU   /* white text                   */
#define WUI_PARAM_BG   0x0841U   /* very dark blue param panel   */

/* ================================================================ *
 *  Layout constants  (all in pixels, inclusive)                    *
 * ================================================================ */
#define WUI_TITLE_Y0     0
#define WUI_TITLE_Y1    39

#define WUI_PLOT_X0     40
#define WUI_PLOT_X1    619
#define WUI_PLOT_Y0     60
#define WUI_PLOT_Y1    430

#define WUI_PARAM_X0   640
#define WUI_PARAM_X1   795
#define WUI_PARAM_Y0    60
#define WUI_PARAM_Y1   430

#define WUI_HINT_Y0    440
#define WUI_HINT_Y1    479

/* Derived dimensions */
#define WUI_PLOT_W      ((WUI_PLOT_X1) - (WUI_PLOT_X0) + 1U)   /* 580 */
#define WUI_PLOT_H      ((WUI_PLOT_Y1) - (WUI_PLOT_Y0) + 1U)   /* 371 */

/* Grid subdivision: 10 cells horizontally, 10 vertically */
#define WUI_GRID_COLS   10U
#define WUI_GRID_ROWS   10U
#define WUI_X_STEP      (WUI_PLOT_W / WUI_GRID_COLS)            /* 58 */
#define WUI_Y_STEP      (WUI_PLOT_H / WUI_GRID_ROWS)            /* 37 */

#define WUI_ZERO_Y      ((WUI_PLOT_Y0) + (WUI_PLOT_H) / 2U)     /* 245 */

/* ================================================================ *
 *  Public API                                                     *
 * ================================================================ */
void WaveformUI_Init(void);
void WaveformUI_SetPeriods(uint8_t periods);
uint8_t WaveformUI_GetPeriods(void);

/* Full render — call after data or mode change.  Does NOT refresh. */
void WaveformUI_Render(const WaveformData *data);

/* Feed real ADC samples (future path).  periods 1 or 3. */
void WaveformUI_UpdateSamples(const int16_t *samples_mv,
                              uint32_t sample_count,
                              uint32_t sample_rate_hz,
                              uint32_t fundamental_hz);

/* Individual draw steps (exposed for testing). */
void WaveformUI_DrawBackground(void);
void WaveformUI_DrawTitle(uint8_t periods);
void WaveformUI_DrawGrid(void);
void WaveformUI_DrawTrace(const int16_t *samples,
                          uint32_t total_count,
                          uint32_t periods);
void WaveformUI_DrawParams(const WaveformData *data);
void WaveformUI_DrawHints(void);

/* ================================================================ *
 *  FFT Spectrum data (reserved for future use)                      *
 * ================================================================ */

/* Packed FFT data format: each 32-bit word = {mag[18:0], bin[12:0]} */
#define FFT_DATA_BIN_MASK     0x1FFFU     /* bits [12:0] — 8192 bins   */
#define FFT_DATA_MAG_SHIFT    13U
#define FFT_DATA_MAG_MASK     0x7FFFFU    /* bits [18:0] — max 524287  */
#define FFT_NUM_BINS          8192U

#define FFT_GET_BIN(w)        ((uint32_t)(w) & FFT_DATA_BIN_MASK)
#define FFT_GET_MAG(w)        (((uint32_t)(w) >> FFT_DATA_MAG_SHIFT) & FFT_DATA_MAG_MASK)
#define FFT_PACK(bin, mag)    ((uint32_t)(((uint32_t)(mag) & FFT_DATA_MAG_MASK) << FFT_DATA_MAG_SHIFT) \
                               | ((uint32_t)(bin) & FFT_DATA_BIN_MASK))

typedef struct {
    const uint32_t *packed;       /* pointer to packed FFT array       */
    uint32_t        num_bins;     /* number of FFT bins (max 8192)     */
    uint32_t        sample_rate_hz;/* original sample rate (Hz)        */
    uint32_t        fundamental_hz;/* measured fundamental frequency   */
    uint8_t         valid;        /* 1 when data is usable             */
} SpectrumData;

/* Feed packed FFT data.  Call after each FFT frame is ready.
 * Internally stores the pointer — caller must keep the buffer alive. */
void WaveformUI_UpdateSpectrum(const uint32_t *packed_fft,
                               uint32_t num_bins,
                               uint32_t sample_rate_hz,
                               uint32_t fundamental_hz);

#endif /* WAVEFORM_UI_H_ */
