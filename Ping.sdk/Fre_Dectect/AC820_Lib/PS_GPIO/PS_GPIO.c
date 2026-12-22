/**
  *****************************************************************************
  * @file    : PS_GPIO.c
  * @brief   : PS 端 GPIO（EMIO）驱动实现
  * @author  : admin
  * @date    : 2026/07/19
  *****************************************************************************
**/

#include "PS_GPIO.h"

/* ==================== 全局实例 ==================== */
XGpioPs PS_GPIO;

/* ==================== PS GPIO 初始化 ==================== */

void PS_GPIO_Init(void)
{
    XGpioPs_Config *ConfigPtr;

    // 1. 查找配置
    ConfigPtr = XGpioPs_LookupConfig(XPAR_XGPIOPS_0_DEVICE_ID);

    // 2. 初始化硬件
    XGpioPs_CfgInitialize(&PS_GPIO, ConfigPtr, ConfigPtr->BaseAddr);
}

/* ==================== 读引脚 ==================== */

u32 PS_GPIO_ReadPin(u8 Pin)
{
    return XGpioPs_ReadPin(&PS_GPIO, Pin);
}

/* ==================== GPIO 触发 → GIC 触发 映射 ==================== */
static u8 GPIO_Trigger_to_GIC(u8 Trigger)
{
    // GIC ICFGR: 0x00=电平, 0x01=边沿
    // GPIO: 0x00/0x01=电平, 0x02/0x03/0x04=边沿
    if(Trigger == GPIO_TRIG_EDGE_FALLING ||
       Trigger == GPIO_TRIG_EDGE_RISING  ||
       Trigger == GPIO_TRIG_EDGE_BOTH)
        return Rising_Edge_Sensitive;      // GIC 边沿 = 0x01
    else
        return HIGH_Level_Sensitive;       // GIC 电平 = 0x00
}

/* ==================== EMIO 中断初始化 ==================== */

void PS_GPIO_EMIO_Intr_Init(u8 Pin, u8 Priority, u8 Trigger,
                             Xil_InterruptHandler Handler)
{
    // 1. 引脚设为输入
    XGpioPs_SetDirectionPin(&PS_GPIO, Pin, 1);       // 1 = 输入
    XGpioPs_SetOutputEnablePin(&PS_GPIO, Pin, 0);    // 关输出

    // 2. 配置 GPIO 中断触发类型
    XGpioPs_SetIntrTypePin(&PS_GPIO, Pin, Trigger);

    // 3. 使能引脚中断
    XGpioPs_IntrEnablePin(&PS_GPIO, Pin);

    // 4. 挂到 GIC（GPIO 触发 → GIC 触发 映射）
    u8 gic_trigger = GPIO_Trigger_to_GIC(Trigger);
    Set_ScuGic_Link(XPAR_XGPIOPS_0_INTR, Priority, gic_trigger,
                    Handler, (void *)&PS_GPIO);
}
