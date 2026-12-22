/**
 *****************************************************************************
 * @File   : waveform_demo.c
 * @Brief  : Test waveform generation using a 256-point sine LUT.
 *
 * Signal:  u(t) = 80·sin(wt) + 25·sin(3wt) + 15·sin(4wt)   [mV]
 * f1 = 50 kHz,  256 samples per fundamental period.
 *
 * No floating-point or libm calls — all arithmetic is integer / fixed-point.
 *****************************************************************************
**/
#include "waveform_demo.h"
#include <stdint.h>

/* ================================================================ *
 *  256-point full sine lookup table                                *
 *  sin_lut_256[i] = round( sin( 2·PI · i / 256 ) × 32767 )        *
 *  Range: [-32767, 32767]    Storage: 512 bytes                    *
 * ================================================================ */
static const int16_t sin_lut_256[256] = {
         0,   804,  1607,  2410,  3211,  4011,  4807,  5601,
      6392,  7179,  7961,  8739,  9511, 10278, 11038, 11792,
     12539, 13278, 14009, 14732, 15446, 16150, 16845, 17530,
     18204, 18867, 19519, 20159, 20787, 21402, 22004, 22594,
     23169, 23731, 24278, 24811, 25329, 25831, 26318, 26789,
     27244, 27683, 28105, 28510, 28897, 29268, 29621, 29955,
     30272, 30571, 30851, 31113, 31356, 31580, 31785, 31970,
     32137, 32284, 32412, 32520, 32609, 32678, 32727, 32757,
     32767, 32757, 32727, 32678, 32609, 32520, 32412, 32284,
     32137, 31970, 31785, 31580, 31356, 31113, 30851, 30571,
     30272, 29955, 29621, 29268, 28897, 28510, 28105, 27683,
     27244, 26789, 26318, 25831, 25329, 24811, 24278, 23731,
     23169, 22594, 22004, 21402, 20787, 20159, 19519, 18867,
     18204, 17530, 16845, 16150, 15446, 14732, 14009, 13278,
     12539, 11792, 11038, 10278,  9511,  8739,  7961,  7179,
      6392,  5601,  4807,  4011,  3211,  2410,  1607,   804,
         0,  -804, -1607, -2410, -3211, -4011, -4807, -5601,
     -6392, -7179, -7961, -8739, -9511,-10278,-11038,-11792,
    -12539,-13278,-14009,-14732,-15446,-16150,-16845,-17530,
    -18204,-18867,-19519,-20159,-20787,-21402,-22004,-22594,
    -23169,-23731,-24278,-24811,-25329,-25831,-26318,-26789,
    -27244,-27683,-28105,-28510,-28897,-29268,-29621,-29955,
    -30272,-30571,-30851,-31113,-31356,-31580,-31785,-31970,
    -32137,-32284,-32412,-32520,-32609,-32678,-32727,-32757,
    -32767,-32757,-32727,-32678,-32609,-32520,-32412,-32284,
    -32137,-31970,-31785,-31580,-31356,-31113,-30851,-30571,
    -30272,-29955,-29621,-29268,-28897,-28510,-28105,-27683,
    -27244,-26789,-26318,-25831,-25329,-24811,-24278,-23731,
    -23169,-22594,-22004,-21402,-20787,-20159,-19519,-18867,
    -18204,-17530,-16845,-16150,-15446,-14732,-14009,-13278,
    -12539,-11792,-11038,-10278, -9511, -8739, -7961, -7179,
     -6392, -5601, -4807, -4011, -3211, -2410, -1607,  -804
};

/* ---- test signal parameters ---- */
#define DEMO_SAMPLES_PER_PERIOD   256U
#define DEMO_FUNDAMENTAL_HZ      50000U
#define DEMO_SAMPLE_RATE_HZ      (DEMO_SAMPLES_PER_PERIOD * DEMO_FUNDAMENTAL_HZ)
                                        /* 12.8 Msps, just for internal generation */

#define DEMO_U1_MV   80    /* fundamental peak   (mV) */
#define DEMO_U3_MV   25    /* 3rd harmonic peak  (mV) */
#define DEMO_U4_MV   15    /* 4th harmonic peak  (mV) */

/* ---- internal sample buffer: one fundamental period ---- */
static int16_t  demo_samples[DEMO_SAMPLES_PER_PERIOD];
static WaveformData demo_data;

/* ================================================================ *
 *  Integer square root  (floor)                                     *
 *  Uses the traditional bit-by-bit method — no multiplication       *
 *  overflow risk.  Works for 32-bit and 64-bit inputs.              *
 * ================================================================ */
uint32_t isqrt_u32(uint32_t x)
{
    uint32_t res = 0U;
    uint32_t bit = 1U << 30;        /* highest power-of-4 that fits in 32 bits */
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0U) {
        uint32_t tmp = res + bit;
        if (x >= tmp) {
            x -= tmp;
            res = (res >> 1U) + bit;
        } else {
            res >>= 1U;
        }
        bit >>= 2;
    }
    return res;
}

uint64_t isqrt_u64(uint64_t x)
{
    uint64_t res = 0ULL;
    uint64_t bit = 1ULL << 62;       /* highest power-of-4 in 64 bits */
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0ULL) {
        uint64_t tmp = res + bit;
        if (x >= tmp) {
            x -= tmp;
            res = (res >> 1U) | bit;
        } else {
            res >>= 1U;
        }
        bit >>= 2;
    }
    return res;
}

/* ================================================================ *
 *  Upp  = max(samples) - min(samples)   [mV]                       *
 * ================================================================ */
uint32_t Waveform_CalculateUppMv(const int16_t *samples, uint32_t count)
{
    int16_t min_val, max_val;
    uint32_t i;

    if (samples == NULL || count == 0U) {
        return 0U;
    }

    min_val = samples[0];
    max_val = samples[0];

    for (i = 1U; i < count; i++) {
        int16_t v = samples[i];
        if (v > max_val) max_val = v;
        if (v < min_val) min_val = v;
    }

    return (uint32_t)((int32_t)max_val - (int32_t)min_val);
}

/* ================================================================ *
 *  Urms = sqrt( mean( sample² ) )   [mV]                           *
 *  Uses uint64 accumulator to avoid overflow with up to 1024       *
 *  samples of ±32767.                                               *
 * ================================================================ */
uint32_t Waveform_CalculateUrmsMv(const int16_t *samples, uint32_t count)
{
    uint64_t sum_sq;
    uint32_t i;

    if (samples == NULL || count == 0U) {
        return 0U;
    }

    sum_sq = 0ULL;
    for (i = 0U; i < count; i++) {
        int32_t v = (int32_t)samples[i];
        sum_sq += (uint64_t)((int64_t)v * (int64_t)v);
    }

    /* mean of squares */
    sum_sq /= (uint64_t)count;

    return (uint32_t)isqrt_u64(sum_sq);
}

/* ================================================================ *
 *  Generate one period of the composite test signal                 *
 *  sample[i] = U1·sin(2π·i/N) + U3·sin(3·2π·i/N) + U4·sin(4·2π·i/N) *
 *  All arithmetic in int32 to avoid overflow.                       *
 * ================================================================ */
int WaveformDemo_Generate(void)
{
    uint32_t i;

    for (i = 0U; i < DEMO_SAMPLES_PER_PERIOD; i++) {
        int32_t acc;

        /* fundamental: 80 * sin_lut[i] / 32767 */
        acc  = (int32_t)DEMO_U1_MV * (int32_t)sin_lut_256[i];

        /* 3rd harmonic: 25 * sin_lut[(3*i) % 256] / 32767 */
        acc += (int32_t)DEMO_U3_MV * (int32_t)sin_lut_256[(3U * i) & 0xFFU];

        /* 4th harmonic: 15 * sin_lut[(4*i) % 256] / 32767 */
        acc += (int32_t)DEMO_U4_MV * (int32_t)sin_lut_256[(4U * i) & 0xFFU];

        /* scale down from ×32767 fixed-point back to mV */
        demo_samples[i] = (int16_t)(acc / 32767L);
    }

    /* fill the descriptor */
    demo_data.samples        = demo_samples;
    demo_data.sample_count   = DEMO_SAMPLES_PER_PERIOD;
    demo_data.sample_rate_hz = DEMO_SAMPLE_RATE_HZ;
    demo_data.fundamental_hz = DEMO_FUNDAMENTAL_HZ;
    demo_data.upp_mv         = Waveform_CalculateUppMv(demo_samples,
                                                       DEMO_SAMPLES_PER_PERIOD);
    demo_data.urms_mv        = Waveform_CalculateUrmsMv(demo_samples,
                                                       DEMO_SAMPLES_PER_PERIOD);
    demo_data.periods_to_show = 1U;
    demo_data.valid           = 1U;

    return 0;
}

/* ---- accessors ---- */
const WaveformData *WaveformDemo_GetData(void)
{
    return &demo_data;
}

const int16_t *WaveformDemo_GetSamples(void)
{
    return demo_samples;
}

uint32_t WaveformDemo_GetSampleCount(void)
{
    return DEMO_SAMPLES_PER_PERIOD;
}
