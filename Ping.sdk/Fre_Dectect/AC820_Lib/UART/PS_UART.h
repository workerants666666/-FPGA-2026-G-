/**
  *****************************************************************************
  * @文件    : PS_UART.h
  * @描述    : PS端UART模块 —— 封装XUartPs驱动，提供简单易用的串口收发接口
  *            支持波特率配置、单字节/多字节/字符串收发、格式化打印
  * @作者    : admin
  * @日期    : 2026年7月11日
  *****************************************************************************
**/

#ifndef AC820_LIB_UART_PS_UART_H_
#define AC820_LIB_UART_PS_UART_H_

#include "COMMON.h"
#include "xuartps.h"

/* ==================== 数据结构 ==================== */

/**
  * @brief PS UART 句柄结构体
  */
typedef struct {
    XUartPs   Instance;      /* XUartPs 驱动实例       */
    uint16_t  DeviceId;      /* 设备ID                 */
    uint32_t  BaudRate;      /* 当前波特率             */
    uint8_t   IsInit;        /* 初始化标志：1=已完成   */
} PS_UART_t;

/* ==================== 全局实例声明 ==================== */

extern PS_UART_t PS_UART0;   /* PS端UART0实例（对应开发板USB串口） */

/* ==================== 公共接口 ==================== */

/**
  * @brief  PS UART 初始化
  * @param  Uart     UART句柄指针
  * @param  DeviceId 设备ID：
  *                      XPAR_PS7_UART_0_DEVICE_ID  (UART0, USB串口)
  *                      XPAR_PS7_UART_1_DEVICE_ID  (UART1, 需硬件引出)
  * @param  BaudRate 波特率（如 115200, 9600, 921600 等）
  * @note   调用后UART即可收发，重复调用会被自动忽略
  * @usage  PS_UART_Init(&PS_UART0, XPAR_PS7_UART_0_DEVICE_ID, 115200);
  */
void PS_UART_Init(PS_UART_t *Uart, uint16_t DeviceId, uint32_t BaudRate);

/**
  * @brief  阻塞发送单字节
  * @param  Uart  UART句柄指针
  * @param  Data  待发送的8位数据
  * @usage  PS_UART_SendByte(&PS_UART0, 0x55);
  */
void PS_UART_SendByte(PS_UART_t *Uart, uint8_t Data);

/**
  * @brief  阻塞发送多字节缓冲区
  * @param  Uart  UART句柄指针
  * @param  Buf   数据缓冲区指针
  * @param  Len   发送字节数
  * @usage  PS_UART_SendBuffer(&PS_UART0, tx_buf, 8);
  */
void PS_UART_SendBuffer(PS_UART_t *Uart, uint8_t *Buf, uint32_t Len);

/**
  * @brief  阻塞发送字符串（以'\\0'结尾）
  * @param  Uart  UART句柄指针
  * @param  Str  字符串指针
  * @usage  PS_UART_SendString(&PS_UART0, "Hello\r\n");
  */
void PS_UART_SendString(PS_UART_t *Uart, const char *Str);

/**
  * @brief  非阻塞接收单字节
  * @param  Uart    UART句柄指针
  * @param  Data    接收数据存放指针
  * @return 1 = 收到数据，0 = 无数据
  * @usage  if (PS_UART_RecvByte(&PS_UART0, &ch)) { ... }
  */
uint8_t PS_UART_RecvByte(PS_UART_t *Uart, uint8_t *Data);

/**
  * @brief  阻塞接收单字节（一直等待直到有数据）
  * @param  Uart  UART句柄指针
  * @return 接收到的8位数据
  * @usage  ch = PS_UART_RecvByteBlocking(&PS_UART0);
  */
uint8_t PS_UART_RecvByteBlocking(PS_UART_t *Uart);

/**
  * @brief  格式化打印（printf风格）
  * @param  Uart   UART句柄指针
  * @param  Format 格式化字符串
  * @param  ...    可变参数列表
  * @note   内部通过vsnprintf格式化到缓冲区后再调用SendString发送，
  *         支持完整printf格式（%d, %x, %s, %f 等）
  * @usage  PS_UART_Printf(&PS_UART0, "Value: 0x%02X\r\n", data);
  */
void PS_UART_Printf(PS_UART_t *Uart, const char *Format, ...);

#endif /* AC820_LIB_UART_PS_UART_H_ */
