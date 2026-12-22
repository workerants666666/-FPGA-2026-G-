/*
 * DMA_FFT.c - DMA S2MM + 20Ö¡ÀÛ¼ÓÆ½¾ù
 */

#include "DMA_FFT.h"

static XAxiDma  AxiDma;
static u32      buf0[FFT_FRAME_SAMPLES] __attribute__((aligned(64)));
static u32      buf1[FFT_FRAME_SAMPLES] __attribute__((aligned(64)));
static u64      accum[FFT_FRAME_SAMPLES];
static fft_bin_t avg_out[FFT_FRAME_SAMPLES];

static int  avg_done  = 0;
static int  frame_cnt = 0;
static int  cur_buf   = 0;
static int  started   = 0;

void DMA_FFT_Init(void)
{
    XAxiDma_Config *Config;
    int Status;

    Config = XAxiDma_LookupConfig(DMA_DEV_ID);
    if (!Config) return;

    Status = XAxiDma_CfgInitialize(&AxiDma, Config);
    if (Status != XST_SUCCESS) return;

    if (XAxiDma_HasSg(&AxiDma)) return;

    XAxiDma_Reset(&AxiDma);
    XAxiDma_IntrDisable(&AxiDma, XAXIDMA_IRQ_ALL_MASK, XAXIDMA_DEVICE_TO_DMA);
    XAxiDma_IntrEnable(&AxiDma, XAXIDMA_IRQ_ALL_MASK, XAXIDMA_DEVICE_TO_DMA);
    started = 0;
}

void DMA_FFT_Start(void)
{
    int Status;

    cur_buf = 0; avg_done = 0; frame_cnt = 0;
    memset(accum, 0, sizeof(accum));
    memset(avg_out, 0, sizeof(avg_out));
    memset(buf0, 0, FFT_FRAME_BYTES);
    memset(buf1, 0, FFT_FRAME_BYTES);
    Xil_DCacheFlushRange((UINTPTR)buf0, FFT_FRAME_BYTES);

    Status = XAxiDma_SimpleTransfer(&AxiDma, (UINTPTR)buf0,
                                     FFT_FRAME_BYTES, XAXIDMA_DEVICE_TO_DMA);
    started = (Status == XST_SUCCESS);
}

void DMA_FFT_Poll(void)
{
    u32 IrqStatus, *done_buf, *next_buf;
    int Status;

    if (!started || avg_done) return;

    IrqStatus = XAxiDma_IntrGetIrq(&AxiDma, XAXIDMA_DEVICE_TO_DMA);
    if (!(IrqStatus & XAXIDMA_IRQ_IOC_MASK)) return;

    XAxiDma_IntrAckIrq(&AxiDma, IrqStatus, XAXIDMA_DEVICE_TO_DMA);

    done_buf = (cur_buf == 0) ? buf0 : buf1;
    cur_buf  = !cur_buf;
    next_buf = (cur_buf == 0) ? buf0 : buf1;

    Xil_DCacheInvalidateRange((UINTPTR)done_buf, FFT_FRAME_BYTES);

    /* accumulate */
    for (int i = 0; i < FFT_FRAME_SAMPLES; i++)
        accum[i] += GET_RANGE(done_buf[i]);
    frame_cnt++;

    if (frame_cnt >= AVG_FRAMES) {
        for (int i = 0; i < FFT_FRAME_SAMPLES; i++) {
            avg_out[i].range  = (u32)(accum[i] / AVG_FRAMES);
            avg_out[i].sample = (u32)i;
        }
        avg_done = 1;
        return;
    }

    Xil_DCacheFlushRange((UINTPTR)next_buf, FFT_FRAME_BYTES);
    Status = XAxiDma_SimpleTransfer(&AxiDma, (UINTPTR)next_buf,
                                     FFT_FRAME_BYTES, XAXIDMA_DEVICE_TO_DMA);
    if (Status != XST_SUCCESS) started = 0;
}

int DMA_FFT_IsAvgDone(void) { return avg_done; }

int DMA_FFT_FindPeak(u32 *peak_range, u32 *peak_sample)
{
    u32 max_r = 0, max_s = 0;
    if (!avg_done) return -1;
    for (int i = 1; i < 4096; i++) {
        if (avg_out[i].range > max_r) {
            max_r = avg_out[i].range;
            max_s = avg_out[i].sample;
        }
    }
    *peak_range  = max_r;
    *peak_sample = max_s;
    return 0;
}

void DMA_FFT_GetAvgData(u32 *dst)
{
    if (avg_done) memcpy(dst, avg_out, FFT_FRAME_BYTES);
}
