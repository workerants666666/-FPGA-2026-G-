/**
  *****************************************************************************
  * @文件    : IIC.h
  * @描述    : PS I2C 主机驱动模块（轮询模式）
  *            基于 XIicPs 驱动库封装，提供阻塞式 I2C 主机收发接口。
  *            使用 EMIO 时需在 PL 端例化 IOBUF 并连接外部上拉电阻。
  *
  * 使用流程：
  *   1. IIC_Init(设备ID, 时钟频率);
  *   2. IIC_MasterSend(数据, 长度, 从机地址);   // 阻塞，直到完成或出错
  *   3. IIC_MasterRecv(数据, 长度, 从机地址);
  *
  * @作者    : admin
  * @日期    : 2026年7月15日
  *****************************************************************************
**/

#ifndef AC820_LIB_IIC_IIC_H_
#define AC820_LIB_IIC_IIC_H_

#include "COMMON.h"
#include "xiicps.h"

#ifndef IIC_DEVICE_ID
#define IIC_DEVICE_ID           XPAR_XIICPS_0_DEVICE_ID
#endif

#ifndef IIC_SCLK_RATE
#define IIC_SCLK_RATE           100000
#endif

extern XIicPs IIC0;
extern XIicPs IIC1;
void IIC_Init(XIicPs *IIC,u16 DeviceId, u32 SClkRate);
int  IIC_MasterSend(XIicPs IIC,u8 *Buffer, s32 ByteCount, u16 SlaveAddr);
int  IIC_MasterRecv(XIicPs IIC,u8 *Buffer, s32 ByteCount, u16 SlaveAddr);
u32  IIC_IsBusBusy(XIicPs IIC);

#endif
