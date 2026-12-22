/*
 * GPIO.h - PS GPIO模块头文件
 *
 * 创建时间: 2026年7月15日
 * 作者: admin
 */

#ifndef AC820_LIB_PS_GPIO_GPIO_H_
#define AC820_LIB_PS_GPIO_GPIO_H_

extern XGpioPs GPIO_PS;

void GPIO_Init();
u8 Check_Key(u32 Pin);   /* 按键下降沿检测，1=检测到下降沿，0=未检测到 */
u8 Check_Key_2(u32 Pin);
void EMIO_Init(void);    /* 初始化EMIO0-3为输入 (PS GPIO pin 54-57) */
u8 EMIO_Read(void);      /* 读取EMIO0-3的4-bit值 (bit0=EMIO0, bit3=EMIO3) */

#endif /* AC820_LIB_PS_GPIO_GPIO_H_ */
