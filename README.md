# FPGA-2026-G 频谱分析与波形检测系统

2026 年全国大学生电子设计竞赛（电赛）G 题的 FPGA 实现方式（**滤波功能由外围电路实现**）。

基于 **Xilinx Zynq-7020** (`xc7z020clg484-2`) 的实时频谱分析与时域波形检测工程，使用 **Vivado 2018.3** 与 **Xilinx SDK** 开发。系统通过 PL 端完成高速 ADC 采集、FFT 频谱计算与峰峰值检测，并通过 AXI DMA 将频谱数据传输至 PS 端，在 RGB LCD 屏幕上实现频谱图与时域波形的实时显示。

## 主要功能

- **高速数据采集**：通过 `AD9226` 模块实现 12-bit、50 MHz 时钟驱动的模拟信号采集，经异步 FIFO 跨时钟域送入系统时钟域。
- **数字滤波**：PL 端集成 `FIR_1M` 滤波模块（基于 FIR Compiler IP）。
- **频谱分析 (FFT)**：`Fre_Dectect` 模块调用 Xilinx FFT IP (`xfft_0`) 与窗函数 ROM (`blk_mem_gen_hann` / `win_bram`) 完成实时频谱计算，经 `axis_pack` 打包为 AXI-Stream 通过 AXI DMA (S2MM) 送入 PS 端内存。
- **幅值与峰峰值检测**：`Vpp_Dectect` 模块实时计算信号峰峰值 (`Vpp`) 与高通/相关幅值 (`V_HP`)，通过 AXI GPIO 供 PS 读取，并产生中断信号 (`EMIO[0]`)。
- **LCD 多视图显示与按键交互**：
  - `MIO47`：切换 4 种显示视图 —— 频谱柱状图 (`DrawFFTSpectrum`)、时域波形 (`DrawWaveform`)、单周期波形 (`DrawOnePeriod`)、原始频谱 (`DrawRawSpectrum`)。
  - `EMIO1 (PL_Key)`：调整幅值校准系数 `g_cal_k`。
  - `EMIO2 (State)`：切换滤波补偿/直通模式 (`g_filter_mode`)。
- **串口调试**：PS 端通过 UART0 (`115200 bps`) 输出峰值频点及幅值信息。

## 工程目录结构

```text
.
├── Ping.xpr                     # Vivado 2018.3 工程文件
├── DDS_tb_behav.wcfg            # 仿真波形配置文件
├── ip_repo/                     # 自定义/第三方 AXI IP 核仓库
│   ├── axi_dynclk_v1_0/         # 动态时钟 IP
│   ├── rgb2lcd/                 # RGB 转 LCD 接口 IP
│   └── rgb565to888/             # 色彩格式转换 IP
├── Ping.srcs/
│   ├── constrs_1/new/
│   │   └── System.xdc           # 引脚与时序约束文件
│   └── sources_1/
│       ├── bd/System/           # Zynq Block Design 及 wrapper
│       ├── imports/new/         # PL 端 Verilog 源码
│       │   ├── main.v           # 顶层模块
│       │   ├── AD9226.v         # ADC 采集驱动
│       │   ├── FIR_1M.v         # FIR 滤波封装
│       │   ├── Fre_Dectect.v    # FFT 频率/频谱检测
│       │   ├── FFT.v            # FFT 处理模块
│       │   ├── axis_pack.v      # AXI-Stream 打包模块
│       │   └── DDS_50M.v        # DDS 信号发生模块
│       ├── new/
│       │   └── Vpp_Dectect.v    # 峰峰值检测模块
│       └── ip/                  # Vivado IP 核配置 (.xci / .mif)
└── Ping.sdk/                    # Xilinx SDK 软件工程
    ├── Fre_Dectect/             # 主应用程序源码 (C)
    │   ├── src/                 # main.c, waveform*.c, vpp_read.c, mess.c 等
    │   └── AC820_Lib/           # LCD, DMA, GPIO, IIC, UART, SCU 驱动库
    ├── Fre_Dectect_bsp/         # 板级支持包
    ├── FSBL/                    # First Stage Boot Loader
    └── *_hw_platform_*/         # 硬件平台描述文件
```

## 硬件与开发环境

- **目标器件**：Xilinx Zynq-7000 `xc7z020clg484-2`
- **EDA 工具**：Vivado 2018.3 / Xilinx SDK 2018.3
- **主要外设**：
  - AD9226 12-bit 高速 ADC 模块
  - RGB565 LCD 显示屏
  - UART 串口（115200 8N1）
  - 按键与状态拨码开关（`MIO47`、`PL_Key`、`State`）

## 使用说明

1. 使用 **Vivado 2018.3** 打开根目录下的 `Ping.xpr`。
2. 确认 IP Repository 路径已正确指向工程内的 `ip_repo/`。
3. 如需重新生成硬件工程，执行 **Generate Bitstream**，并通过 `File -> Export -> Export Hardware`（勾选 *Include bitstream*）导出到 `Ping.sdk/`。
4. 点击 `File -> Launch SDK`，打开 `Ping.sdk/` 工作空间。
5. 编译 `Fre_Dectect` 工程，连接开发板后下载 bitstream 并运行/调试 `Fre_Dectect.elf`。

## 说明

- 仓库通过 `.gitignore` 排除了 Vivado 缓存/综合/实现目录（`Ping.cache/`、`Ping.runs/`、`Ping.sim/`、`Ping.ip_user_files/` 等）、日志及 SDK 编译中间产物，克隆后在 Vivado 中打开 `Ping.xpr` 即可重新生成。
