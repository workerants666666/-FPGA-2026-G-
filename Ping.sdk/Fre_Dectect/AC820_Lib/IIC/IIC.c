/**
  *****************************************************************************
  * @文件    : IIC.c
  * @描述    : PS I2C 主机驱动实现（轮询模式）
  *            基于 XIicPs 驱动库，阻塞式收发。
  *            直接调用 XIicPs_MasterSendPolled / XIicPs_MasterRecvPolled，
  *            无需中断，无需 GIC，不需要状态回调。
  *
  * @作者    : admin
  * @日期    : 2026年7月15日
  *****************************************************************************
**/

#include "IIC.h"

/* ==================== 全局实例定义 ==================== */

XIicPs IIC0;
XIicPs IIC1;
/* ==================== 公开接口实现 ==================== */

void IIC_Init(XIicPs *IIC,u16 DeviceId, u32 SClkRate)
{
    int Status;
    XIicPs_Config *Config;

    Config = XIicPs_LookupConfig(DeviceId);
    if (NULL == Config) {
        return;
    }

    Status = XIicPs_CfgInitialize(IIC, Config, Config->BaseAddress);
    if (Status != XST_SUCCESS) {
        return;
    }

    Status = XIicPs_SelfTest(IIC);
    if (Status != XST_SUCCESS) {
        return;
    }

    XIicPs_SetSClk(IIC, SClkRate);
}

int IIC_MasterSend(XIicPs IIC,u8 *Buffer, s32 ByteCount, u16 SlaveAddr)
{
    return XIicPs_MasterSendPolled(&IIC, Buffer, ByteCount, SlaveAddr);
}

int IIC_MasterRecv(XIicPs IIC,u8 *Buffer, s32 ByteCount, u16 SlaveAddr)
{
    return XIicPs_MasterRecvPolled(&IIC, Buffer, ByteCount, SlaveAddr);
}

u32 IIC_IsBusBusy(XIicPs IIC)
{
    return (u32)XIicPs_BusIsBusy(&IIC);
}
