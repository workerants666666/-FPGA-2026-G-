/**
 *****************************************************************************
 * @File   : waveform_demo.h
 * @Brief  : Test waveform generation using sine LUT (no libm dependency)
 *
 * Generates a composite test signal: fundamental + 3rd + 4th harmonic.
 * Provides integer-only Upp / Urms calculation.
 * Designed as a drop-in data source for WaveformUI; later replaced by ADC data.
 *****************************************************************************
**/
#ifndef WAVEFORM_DEMO_H_
#define WAVEFORM_DEMO_H_

#include <stdint.h>
#include <stddef.h>   /* NULL */

/* ------------------------------------------------------------ */
/*  WaveformData — unified descriptor for any signal source      */
/* ------------------------------------------------------------ */
typedef struct {
    const int16_t *samples;       /* pointer to sample array (mV) */
    uint32_t       sample_count;  /* total samples in the array   */
    uint32_t       sample_rate_hz;/* samples per second           */
    uint32_t       fundamental_hz;/* fundamental frequency (Hz)    */
    uint32_t       upp_mv;        /* peak-to-peak voltage (mV)    */
    uint32_t       urms_mv;       /* RMS voltage (mV)             */
    uint8_t        periods_to_show; /* 1 or 3                     */
    uint8_t        valid;         /* 1 when data is usable        */
} WaveformData;

/* ------------------------------------------------------------ */
/*  Public API                                                   */
/* ------------------------------------------------------------ */

/* Generate the demo composite waveform and store it internally.
 * Call once at startup.  Returns 0 on success, -1 on error. */
int  WaveformDemo_Generate(void);

/* Return a pointer to the (immutable) WaveformData descriptor. */
const WaveformData *WaveformDemo_GetData(void);

/* ------- per-field accessors (convenience) ------ */
const int16_t *WaveformDemo_GetSamples(void);
uint32_t       WaveformDemo_GetSampleCount(void);

/* ------- parameter calculation (usable from ADC path too) ------ */
uint32_t Waveform_CalculateUppMv(const int16_t *samples, uint32_t count);
uint32_t Waveform_CalculateUrmsMv(const int16_t *samples, uint32_t count);

/* Integer square root (floor).  Result <= 65535 for inputs <= 0xFFFFFFFE. */
uint32_t isqrt_u32(uint32_t x);
uint64_t isqrt_u64(uint64_t x);

#endif /* WAVEFORM_DEMO_H_ */
