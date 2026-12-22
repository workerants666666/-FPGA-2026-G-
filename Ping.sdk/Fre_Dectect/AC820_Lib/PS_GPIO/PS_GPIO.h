/**
  *****************************************************************************
  * @file    : PS_GPIO.h
  * @brief   : PS 端 GPIO（EMIO）驱动，封装 XGpioPs，用于 PL 信号进入 PS 中断
  * @author  : admin
  * @date    : 2026/07/19
  *****************************************************************************
**/

#ifndef AC820_LIB_PS_GPIO_H_
#define AC820_LIB_PS_GPIO_H_

#include "COMMON.h"


/* ==================== GPIO 触发类型（XGpioPs 专用） ==================== */
#define GPIO_TRIG_LEVEL_LOW     0x00   // 低电平
#define GPIO_TRIG_LEVEL_HIGH    0x01   // 高电平
#define GPIO_TRIG_EDGE_FALLING  0x02   // 下降沿
#define GPIO_TRIG_EDGE_RISING   0x03   // 上升沿
#define GPIO_TRIG_EDGE_BOTH     0x04   // 双边沿

/* ==================== 全局实例声明 ==================== */
extern XGpioPs PS_GPIO;   // PS GPIO 实例（EMIO 用）

/* ==================== API ==================== */

/**
  * @brief  PS GPIO 初始化（仅初始化硬件，不配中断）
  * @note   必须先调用，后续所有操作的前置条件
  * @usage  PS_GPIO_Init();
  */
void PS_GPIO_Init(void);

/**
  * @brief  读 EMIO 引脚电平
  * @param  Pin  引脚号（EMIO[0] = 54, EMIO[1] = 55, ...）
  * @return 0 = 低, 1 = 高
  * @usage  val = PS_GPIO_ReadPin(54);
  */
u32 PS_GPIO_ReadPin(u8 Pin);

/**
  * @brief  EMIO 引脚中断初始化（完整流程：设方向 → 配触发 → 开中断 → 挂 GIC）
  * @param  Pin       引脚号（EMIO[0] = 54）
  * @param  Priority  中断优先级（0~31，越小越高）
  * @param  Trigger   GPIO 触发方式：GPIO_TRIG_EDGE_RISING 等
  * @param  Handler   中断服务函数
  * @note   内部自动把 GPIO 触发映射为正确的 GIC 触发类型
  * @usage  PS_GPIO_EMIO_Intr_Init(54, 16, GPIO_TRIG_EDGE_RISING, EMIO0_IRQ_Handler);
  */
void PS_GPIO_EMIO_Intr_Init(u8 Pin, u8 Priority, u8 Trigger,
                             Xil_InterruptHandler Handler);

#endif /* AC820_LIB_PS_GPIO_H_ */
