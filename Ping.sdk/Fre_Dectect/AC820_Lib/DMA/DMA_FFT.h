#ifndef DMA_FFT_H_
#define DMA_FFT_H_

#include "COMMON.h"
#include "xaxidma.h"

#define FFT_FRAME_SAMPLES  8192
#define FFT_FRAME_BYTES    (FFT_FRAME_SAMPLES * 4)
#define DMA_DEV_ID         XPAR_AXI_DMA_0_DEVICE_ID
#define AVG_FRAMES         20

#define GET_SAMPLE(w)  ((w) & 0x3FFF)
#define GET_RANGE(w)   (((w) >> 13) & 0x7FFFF)

typedef struct {
    u32 range;
    u32 sample;
} fft_bin_t;

void DMA_FFT_Init(void);
void DMA_FFT_Start(void);
void DMA_FFT_Poll(void);

int  DMA_FFT_IsAvgDone(void);
int  DMA_FFT_FindPeak(u32 *peak_range, u32 *peak_sample);
void DMA_FFT_GetAvgData(u32 *dst);
const fft_bin_t* DMA_FFT_GetAvgArray(u32 *count);

#endif
