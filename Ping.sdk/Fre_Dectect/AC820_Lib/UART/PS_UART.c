/**
  *****************************************************************************
  * @文件    : PS_UART.c
  * @描述    : PS端UART模块实现 —— 基于XUartPs驱动的完整串口收发封装
  *
  *  硬件资源：
  *    PS7_UART_0 (0xE0000000) — 默认STDOUT，通过USB-UART桥接
  *    PS7_UART_1 (0xE0001000) — 可选，需额外MIO/EMIO配置
  *
  *  功能特性：
  *    - 可配置波特率（默认115200, 8N1）
  *    - 单字节/多字节/字符串阻塞发送
  *    - 单字节阻塞/非阻塞接收
  *    - printf风格的格式化串口输出
  *
  *  与BSP的关系：
  *    本模块直接操作UART硬件寄存器。若与xil_printf同时使用，
  *    请确保PS_UART_Init在xil_printf首次调用之前执行。
  *
  * @作者    : admin
  * @日期    : 2026年7月11日
  *****************************************************************************
**/

#include "PS_UART.h"
#include <stdarg.h>
#include <stdio.h>

/* ==================== 全局实例定义 ==================== */

PS_UART_t PS_UART0;    /* PS端UART0全局实例 */

/* ==================== 内部宏定义 ==================== */

/* 初始化检查：未初始化时静默返回 */
#define PS_UART_CHECK_INIT(Uart)  \
    do { if ((Uart) == NULL || (Uart)->IsInit == 0U) { return; } } while(0)

/* PS_UART_Printf内部格式化缓冲区大小 */
#define PS_UART_PRINTF_BUF_SIZE   256U

/* ==================== 公共接口实现 ==================== */

/**
  * @brief  PS UART 初始化
  * @param  Uart     UART句柄指针
  * @param  DeviceId 设备ID
  * @param  BaudRate 目标波特率
  * @note   初始化流程：查表 → CfgInitialize → 设波特率
  *         CfgInitialize默认配置为 8N1 + FIFO使能
  */
void PS_UART_Init(PS_UART_t *Uart, uint16_t DeviceId, uint32_t BaudRate)
{
    XUartPs_Config *CfgPtr;
    s32             Status;

    /* ---- 入参校验 ---- */
    if (Uart == NULL) {
        return;
    }

    /* ---- 防重复初始化 ---- */
    if (Uart->IsInit == 1U) {
        return;
    }

    /* ---- 第1步：查找设备配置表 ---- */
    CfgPtr = XUartPs_LookupConfig(DeviceId);
    if (CfgPtr == NULL) {
        return;   /* 设备ID不存在 */
    }

    /* ---- 第2步：初始化驱动实例（默认 115200/8N1） ---- */
    Status = XUartPs_CfgInitialize(&Uart->Instance, CfgPtr, CfgPtr->BaseAddress);
    if (Status != XST_SUCCESS) {
        return;   /* 初始化失败 */
    }

    /* ---- 第3步：若用户波特率与默认值不同则重设 ---- */
    if (BaudRate != XUARTPS_DFT_BAUDRATE) {
        Status = XUartPs_SetBaudRate(&Uart->Instance, BaudRate);
        if (Status != XST_SUCCESS) {
            return;   /* 波特率设置失败 */
        }
    }

    /* ---- 第4步：记录参数，标记完成 ---- */
    Uart->DeviceId = DeviceId;
    Uart->BaudRate = BaudRate;
    Uart->IsInit   = 1U;
}

/**
  * @brief  阻塞发送单字节
  * @param  Uart  UART句柄指针
  * @param  Data  待发送的8位数据
  * @note   先等待TX FIFO有空位，写入后再等待移位寄存器发送完成
  */
void PS_UART_SendByte(PS_UART_t *Uart, uint8_t Data)
{
    uint32_t BaseAddr;

    PS_UART_CHECK_INIT(Uart);

    BaseAddr = Uart->Instance.Config.BaseAddress;

    /* 等待TX FIFO有空位（非满） */
    while (XUartPs_IsTransmitFull(BaseAddr) == TRUE) {
        /* 自旋等待 */
    }

    /* 写入TX FIFO */
    XUartPs_SendByte(BaseAddr, Data);

    /* 等待字节从移位寄存器发出（TX FIFO空 + 发送器空闲） */
    while (XUartPs_IsTransmitEmpty(&Uart->Instance) == FALSE) {
        /* 自旋等待 */
    }
}

/**
  * @brief  阻塞发送多字节缓冲区
  * @param  Uart  UART句柄指针
  * @param  Buf   数据缓冲区指针
  * @param  Len   发送字节数
  * @note   底层使用XUartPs_Send轮询发送
  */
void PS_UART_SendBuffer(PS_UART_t *Uart, uint8_t *Buf, uint32_t Len)
{
    PS_UART_CHECK_INIT(Uart);

    if ((Buf == NULL) || (Len == 0U)) {
        return;
    }

    /* 轮询模式发送整个缓冲区 */
    (void)XUartPs_Send(&Uart->Instance, Buf, Len);
}

/**
  * @brief  阻塞发送字符串
  * @param  Uart  UART句柄指针
  * @param  Str  以'\\0'结尾的字符串
  * @note   逐字节发送，遇'\\0'停止
  */
void PS_UART_SendString(PS_UART_t *Uart, const char *Str)
{
    PS_UART_CHECK_INIT(Uart);

    if (Str == NULL) {
        return;
    }

    while (*Str != '\0') {
        PS_UART_SendByte(Uart, (uint8_t)(*Str));
        Str++;
    }
}

/**
  * @brief  非阻塞接收单字节
  * @param  Uart  UART句柄指针
  * @param  Data  存放接收字节的指针
  * @return 1 = 收到数据, 0 = RX FIFO为空
  */
uint8_t PS_UART_RecvByte(PS_UART_t *Uart, uint8_t *Data)
{
    PS_UART_CHECK_INIT(Uart);

    if (Data == NULL) {
        return 0U;
    }

    /* 检查RX FIFO是否有数据 */
    if (XUartPs_IsReceiveData(Uart->Instance.Config.BaseAddress)) {
        *Data = XUartPs_RecvByte(Uart->Instance.Config.BaseAddress);
        return 1U;
    }

    return 0U;
}

/**
  * @brief  阻塞接收单字节（等待直到有数据）
  * @param  Uart  UART句柄指针
  * @return 接收到的8位数据
  */
uint8_t PS_UART_RecvByteBlocking(PS_UART_t *Uart)
{
    PS_UART_CHECK_INIT(Uart);

    /* 自旋等待RX FIFO非空 */
    while (XUartPs_IsReceiveData(Uart->Instance.Config.BaseAddress) == FALSE) {
        /* 自旋等待 */
    }

    return XUartPs_RecvByte(Uart->Instance.Config.BaseAddress);
}

/**
  * @brief  格式化打印（printf风格，支持完整格式）
  * @param  Uart   UART句柄指针
  * @param  Format 格式化字符串
  * @param  ...    可变参数列表
  * @note   先通过vsnprintf格式化到栈缓冲区，再调用SendString发送。
  *         缓冲区大小 = PS_UART_PRINTF_BUF_SIZE (256字节)，
  *         超长内容会被截断但不会溢出。
  */
void PS_UART_Printf(PS_UART_t *Uart, const char *Format, ...)
{
    char    Buf[PS_UART_PRINTF_BUF_SIZE];
    va_list Args;

    PS_UART_CHECK_INIT(Uart);

    if (Format == NULL) {
        return;
    }

    /* 格式化到缓冲区 */
    va_start(Args, Format);
    (void)vsnprintf(Buf, sizeof(Buf), Format, Args);
    va_end(Args);

    /* 保证缓冲区以'\\0'结尾 */
    Buf[sizeof(Buf) - 1U] = '\0';

    /* 通过UART发送 */
    PS_UART_SendString(Uart, Buf);
}
