//Copyright 1986-2018 Xilinx, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2018.3 (win64) Build 2405991 Thu Dec  6 23:38:27 MST 2018
//Date        : Fri Jul 31 22:31:21 2026
//Host        : LAPTOP-JO00M47A running 64-bit major release  (build 9200)
//Command     : generate_target System_wrapper.bd
//Design      : System_wrapper
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module System_wrapper
   (DDR_addr,
    DDR_ba,
    DDR_cas_n,
    DDR_ck_n,
    DDR_ck_p,
    DDR_cke,
    DDR_cs_n,
    DDR_dm,
    DDR_dq,
    DDR_dqs_n,
    DDR_dqs_p,
    DDR_odt,
    DDR_ras_n,
    DDR_reset_n,
    DDR_we_n,
    EMIO,
    FCLK_CLK1_0,
    FIXED_IO_ddr_vrn,
    FIXED_IO_ddr_vrp,
    FIXED_IO_mio,
    FIXED_IO_ps_clk,
    FIXED_IO_ps_porb,
    FIXED_IO_ps_srstb,
    S_AXIS_S2MM_0_tdata,
    S_AXIS_S2MM_0_tkeep,
    S_AXIS_S2MM_0_tlast,
    S_AXIS_S2MM_0_tready,
    S_AXIS_S2MM_0_tvalid,
    S_AXI_HP0_FIFO_CTRL_0_racount,
    S_AXI_HP0_FIFO_CTRL_0_rcount,
    S_AXI_HP0_FIFO_CTRL_0_rdissuecapen,
    S_AXI_HP0_FIFO_CTRL_0_wacount,
    S_AXI_HP0_FIFO_CTRL_0_wcount,
    S_AXI_HP0_FIFO_CTRL_0_wrissuecapen,
    System_CLK,
    UART_0_0_rxd,
    UART_0_0_txd,
    gpio_rtl_0_tri_i,
    lcd_0_bl,
    lcd_0_data,
    lcd_0_de,
    lcd_0_hs,
    lcd_0_pclk,
    lcd_0_vs,
    s2mm_introut_0,
    s2mm_prmry_reset_out_n_0);
  inout [14:0]DDR_addr;
  inout [2:0]DDR_ba;
  inout DDR_cas_n;
  inout DDR_ck_n;
  inout DDR_ck_p;
  inout DDR_cke;
  inout DDR_cs_n;
  inout [3:0]DDR_dm;
  inout [31:0]DDR_dq;
  inout [3:0]DDR_dqs_n;
  inout [3:0]DDR_dqs_p;
  inout DDR_odt;
  inout DDR_ras_n;
  inout DDR_reset_n;
  inout DDR_we_n;
  input [2:0]EMIO;
  output FCLK_CLK1_0;
  inout FIXED_IO_ddr_vrn;
  inout FIXED_IO_ddr_vrp;
  inout [53:0]FIXED_IO_mio;
  inout FIXED_IO_ps_clk;
  inout FIXED_IO_ps_porb;
  inout FIXED_IO_ps_srstb;
  input [31:0]S_AXIS_S2MM_0_tdata;
  input [3:0]S_AXIS_S2MM_0_tkeep;
  input S_AXIS_S2MM_0_tlast;
  output S_AXIS_S2MM_0_tready;
  input S_AXIS_S2MM_0_tvalid;
  output [2:0]S_AXI_HP0_FIFO_CTRL_0_racount;
  output [7:0]S_AXI_HP0_FIFO_CTRL_0_rcount;
  input S_AXI_HP0_FIFO_CTRL_0_rdissuecapen;
  output [5:0]S_AXI_HP0_FIFO_CTRL_0_wacount;
  output [7:0]S_AXI_HP0_FIFO_CTRL_0_wcount;
  input S_AXI_HP0_FIFO_CTRL_0_wrissuecapen;
  output System_CLK;
  input UART_0_0_rxd;
  output UART_0_0_txd;
  input [31:0]gpio_rtl_0_tri_i;
  output lcd_0_bl;
  output [15:0]lcd_0_data;
  output lcd_0_de;
  output lcd_0_hs;
  output lcd_0_pclk;
  output lcd_0_vs;
  output s2mm_introut_0;
  output s2mm_prmry_reset_out_n_0;

  wire [14:0]DDR_addr;
  wire [2:0]DDR_ba;
  wire DDR_cas_n;
  wire DDR_ck_n;
  wire DDR_ck_p;
  wire DDR_cke;
  wire DDR_cs_n;
  wire [3:0]DDR_dm;
  wire [31:0]DDR_dq;
  wire [3:0]DDR_dqs_n;
  wire [3:0]DDR_dqs_p;
  wire DDR_odt;
  wire DDR_ras_n;
  wire DDR_reset_n;
  wire DDR_we_n;
  wire [2:0]EMIO;
  wire FCLK_CLK1_0;
  wire FIXED_IO_ddr_vrn;
  wire FIXED_IO_ddr_vrp;
  wire [53:0]FIXED_IO_mio;
  wire FIXED_IO_ps_clk;
  wire FIXED_IO_ps_porb;
  wire FIXED_IO_ps_srstb;
  wire [31:0]S_AXIS_S2MM_0_tdata;
  wire [3:0]S_AXIS_S2MM_0_tkeep;
  wire S_AXIS_S2MM_0_tlast;
  wire S_AXIS_S2MM_0_tready;
  wire S_AXIS_S2MM_0_tvalid;
  wire [2:0]S_AXI_HP0_FIFO_CTRL_0_racount;
  wire [7:0]S_AXI_HP0_FIFO_CTRL_0_rcount;
  wire S_AXI_HP0_FIFO_CTRL_0_rdissuecapen;
  wire [5:0]S_AXI_HP0_FIFO_CTRL_0_wacount;
  wire [7:0]S_AXI_HP0_FIFO_CTRL_0_wcount;
  wire S_AXI_HP0_FIFO_CTRL_0_wrissuecapen;
  wire System_CLK;
  wire UART_0_0_rxd;
  wire UART_0_0_txd;
  wire [31:0]gpio_rtl_0_tri_i;
  wire lcd_0_bl;
  wire [15:0]lcd_0_data;
  wire lcd_0_de;
  wire lcd_0_hs;
  wire lcd_0_pclk;
  wire lcd_0_vs;
  wire s2mm_introut_0;
  wire s2mm_prmry_reset_out_n_0;

  System System_i
       (.DDR_addr(DDR_addr),
        .DDR_ba(DDR_ba),
        .DDR_cas_n(DDR_cas_n),
        .DDR_ck_n(DDR_ck_n),
        .DDR_ck_p(DDR_ck_p),
        .DDR_cke(DDR_cke),
        .DDR_cs_n(DDR_cs_n),
        .DDR_dm(DDR_dm),
        .DDR_dq(DDR_dq),
        .DDR_dqs_n(DDR_dqs_n),
        .DDR_dqs_p(DDR_dqs_p),
        .DDR_odt(DDR_odt),
        .DDR_ras_n(DDR_ras_n),
        .DDR_reset_n(DDR_reset_n),
        .DDR_we_n(DDR_we_n),
        .EMIO(EMIO),
        .FCLK_CLK1_0(FCLK_CLK1_0),
        .FIXED_IO_ddr_vrn(FIXED_IO_ddr_vrn),
        .FIXED_IO_ddr_vrp(FIXED_IO_ddr_vrp),
        .FIXED_IO_mio(FIXED_IO_mio),
        .FIXED_IO_ps_clk(FIXED_IO_ps_clk),
        .FIXED_IO_ps_porb(FIXED_IO_ps_porb),
        .FIXED_IO_ps_srstb(FIXED_IO_ps_srstb),
        .S_AXIS_S2MM_0_tdata(S_AXIS_S2MM_0_tdata),
        .S_AXIS_S2MM_0_tkeep(S_AXIS_S2MM_0_tkeep),
        .S_AXIS_S2MM_0_tlast(S_AXIS_S2MM_0_tlast),
        .S_AXIS_S2MM_0_tready(S_AXIS_S2MM_0_tready),
        .S_AXIS_S2MM_0_tvalid(S_AXIS_S2MM_0_tvalid),
        .S_AXI_HP0_FIFO_CTRL_0_racount(S_AXI_HP0_FIFO_CTRL_0_racount),
        .S_AXI_HP0_FIFO_CTRL_0_rcount(S_AXI_HP0_FIFO_CTRL_0_rcount),
        .S_AXI_HP0_FIFO_CTRL_0_rdissuecapen(S_AXI_HP0_FIFO_CTRL_0_rdissuecapen),
        .S_AXI_HP0_FIFO_CTRL_0_wacount(S_AXI_HP0_FIFO_CTRL_0_wacount),
        .S_AXI_HP0_FIFO_CTRL_0_wcount(S_AXI_HP0_FIFO_CTRL_0_wcount),
        .S_AXI_HP0_FIFO_CTRL_0_wrissuecapen(S_AXI_HP0_FIFO_CTRL_0_wrissuecapen),
        .System_CLK(System_CLK),
        .UART_0_0_rxd(UART_0_0_rxd),
        .UART_0_0_txd(UART_0_0_txd),
        .gpio_rtl_0_tri_i(gpio_rtl_0_tri_i),
        .lcd_0_bl(lcd_0_bl),
        .lcd_0_data(lcd_0_data),
        .lcd_0_de(lcd_0_de),
        .lcd_0_hs(lcd_0_hs),
        .lcd_0_pclk(lcd_0_pclk),
        .lcd_0_vs(lcd_0_vs),
        .s2mm_introut_0(s2mm_introut_0),
        .s2mm_prmry_reset_out_n_0(s2mm_prmry_reset_out_n_0));
endmodule
