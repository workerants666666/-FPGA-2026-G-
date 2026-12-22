/*
 * GPIO.c - PS GPIO模块实现
 *
 * 创建时间: 2026年7月15日
 * 作者: admin
 */
#include "COMMON.h"

XGpioPs GPIO_PS;

/**
 * @brief  GPIO初始化
 * @note   调用此函数完成以下工作：
 *         初始化GPIO
 * @usage  GPIO_Init();
 */
void GPIO_Init(){
	XGpioPs_Config *Config_Ptr;

	Config_Ptr = XGpioPs_LookupConfig(XPAR_XGPIOPS_0_DEVICE_ID);

	XGpioPs_CfgInitialize(&GPIO_PS, Config_Ptr,
						Config_Ptr->BaseAddr);
}

/*
 * @brief  按键下降沿检测
 * @param  Pin: 要检测的MIO引脚号
 * @return 1=检测到下降沿(1→0), 0=未检测到
 * @note   内部使用静态变量记录上一次电平状态，
 *         通过比较前后状态判断下降沿，含20ms去抖
 */
u8 Check_Key(u32 Pin){
	static u8 Pre_state=1;
	static u8 New_state=1;
	Pre_state=New_state;
	New_state=XGpioPs_ReadPin(&GPIO_PS,Pin);
	if(Pre_state==1&&New_state==0){
		usleep(20000);  /* 20ms去抖延时 */
		return 1;
	}
	else return 0;
}

u8 Check_Key_2(u32 Pin){
	static u8 Pre_state=1;
	static u8 New_state=1;
	Pre_state=New_state;
	New_state=XGpioPs_ReadPin(&GPIO_PS,Pin);
	if(Pre_state==1&&New_state==0){
		usleep(20000);  /* 20ms去抖延时 */
		return 1;
	}
	else return 0;
}

/*
 * @brief  初始化EMIO0-3为输入模式
 * @note   EMIO0-3 映射到 PS GPIO pin 54-57
 *         配置为输入后，可通过 EMIO_Read() 读取外部电平
 * @usage  EMIO_Init();
 */
void EMIO_Init(){
	XGpioPs_SetDirectionPin(&GPIO_PS, 54, 0);  /* EMIO0 */
	XGpioPs_SetDirectionPin(&GPIO_PS, 55, 0);  /* EMIO1 */
	XGpioPs_SetDirectionPin(&GPIO_PS, 56, 0);  /* EMIO2 */
	XGpioPs_SetDirectionPin(&GPIO_PS, 57, 0);  /* EMIO3 */
	XGpioPs_SetDirectionPin(&GPIO_PS, 58, 0);  /* EMIO4 */
}

/*
 * @brief  读取EMIO0-3的电平值，组合为4-bit数据
 * @return 4-bit值: bit0=EMIO0, bit1=EMIO1, bit2=EMIO2, bit3=EMIO3
 * @note   调用前需先执行 EMIO_Init() 配置引脚方向
 * @usage  u8 val = EMIO_Read();
 */
u8 EMIO_Read(){
	u8 val = 0;
	val |= XGpioPs_ReadPin(&GPIO_PS, 54) ? (1 << 0) : 0;
	val |= XGpioPs_ReadPin(&GPIO_PS, 55) ? (1 << 1) : 0;
	val |= XGpioPs_ReadPin(&GPIO_PS, 56) ? (1 << 2) : 0;
	val |= XGpioPs_ReadPin(&GPIO_PS, 57) ? (1 << 3) : 0;
	return val;
}
