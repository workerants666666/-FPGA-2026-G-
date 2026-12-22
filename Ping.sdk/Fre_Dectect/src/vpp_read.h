#ifndef VPP_READ_H_
#define VPP_READ_H_

#include "COMMON.h"

/**
 * @brief  初始化 Vpp 检测中断.
 * @note   使能 PS GPIO EMIO[0] 下降沿中断,
 *         Vpp_Dectect 完成后 Vpp_intr 拉低触发,
 *         ISR 自动从 axi_gpio_0 读取 Vpp / V_HP.
 * @return XST_SUCCESS / XST_FAILURE
 */
int VppRead_Init(void);

/**
 * @brief  读取最新的 Vpp 和 V_HP.
 * @return 1 = 有新数据, 0 = 无新数据 (调用后清除标志)
 */
int VppRead_GetData(u32 *vpp, u32 *vhp);

#endif /* VPP_READ_H_ */
