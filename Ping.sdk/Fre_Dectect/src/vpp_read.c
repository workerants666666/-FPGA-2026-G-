/**
 *****************************************************************************
 * @File   : vpp_read.c
 * @Brief  : PS GPIO EMIO 中断读取 AXI GPIO (Vpp / V_HP)
 * @HW     :
 *   Vpp_Dectect 完成 → Dectect_end(Vpp_intr) 拉低
 *   → PS GPIO EMIO[0] 下降沿中断
 *   → ISR 读 axi_gpio_0 @ 0x41200000
 *   数据格式: {4'd0, V_HP[11:0], 4'd0, Vpp[11:0]}
 *****************************************************************************
**/
#include "vpp_read.h"
#include "xgpiops.h"
#include "xil_io.h"

/* ========== 硬件地址 ========== */
#define AXI_GPIO_BASE      0x41200000
#define PS_GPIO_DEV_ID     XPAR_XGPIOPS_0_DEVICE_ID
#define PS_GPIO_INTR_ID    XPAR_XGPIOPS_0_INTR
#define EMIO_PIN           54          /* EMIO[0], 接 Vpp_intr */

/* ========== 内部状态 ========== */
static XGpioPs    g_GpioPs;
static volatile u32 g_vpp, g_vhp, g_flag;

/* ========== 中断处理 ========== */
static void VppIntrHandler(void *ref)
{
    u32 raw;

    /* 读 AXI GPIO 数据寄存器 (通道 1) */
    raw   = Xil_In32(AXI_GPIO_BASE);
    g_vpp = raw & 0xFFF;
    g_vhp = (raw >> 16) & 0xFFF;
    g_flag = 1U;

    /* 清除 PS GPIO 中断 */
    XGpioPs_IntrClearPin((XGpioPs *)ref, EMIO_PIN);
    (void)Xil_In32(AXI_GPIO_BASE);      /* dummy read 确保清除 */
}

/* ================================================================ */

int VppRead_Init(void)
{
    XGpioPs_Config *cfg;
    int             st;

    /* 1. 初始化 PS GPIO */
    cfg = XGpioPs_LookupConfig(PS_GPIO_DEV_ID);
    if (cfg == NULL) return XST_FAILURE;

    st = XGpioPs_CfgInitialize(&g_GpioPs, cfg, cfg->BaseAddr);
    if (st != XST_SUCCESS) return XST_FAILURE;

    /* 2. EMIO[0] 输入 + 下降沿中断 */
    XGpioPs_SetDirectionPin(&g_GpioPs, EMIO_PIN, 0x0);
    XGpioPs_SetIntrTypePin(&g_GpioPs, EMIO_PIN, XGPIOPS_IRQ_TYPE_EDGE_FALLING);

    /* 3. 注册到 GIC (全局 ScuGic 已由 ScuGic_Init 初始化) */
    Set_ScuGic_Link(PS_GPIO_INTR_ID, 0xA0, Rising_Edge_Sensitive,
                    (Xil_InterruptHandler)VppIntrHandler, &g_GpioPs);

    /* 4. 使能中断 */
    XGpioPs_IntrEnablePin(&g_GpioPs, EMIO_PIN);

    g_flag = 0U;
    return XST_SUCCESS;
}

int VppRead_GetData(u32 *vpp, u32 *vhp)
{
    if (g_flag == 0U) return 0;
    *vpp   = g_vpp;
    *vhp   = g_vhp;
    g_flag = 0U;
    return 1;
}
