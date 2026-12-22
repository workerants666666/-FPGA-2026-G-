#ifndef WAVEFORM_H_
#define WAVEFORM_H_

#include "COMMON.h"
#include "mess.h"

/**
 * @brief  ���� FFT �����ؽ�ʱ����, �� LCD ����ʾ 3 ������.
 * @note   �������������г����λ��ͬ (ȫ����).
 *         �� DMA_FFT_GetAvgData ȡ range ����,
 *         ȡ peak �������� bin (>2% max) �ؽ�, ���ټ�����.
 */
void DrawWaveform(void);
void DrawOnePeriod(void);

#endif
