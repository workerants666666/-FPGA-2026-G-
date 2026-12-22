`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 2026/07/29 14:20:52
// Design Name: 
// Module Name: main
// Project Name: 
// Target Devices: 
// Tool Versions: 
// Description: 
// 
// Dependencies: 
// 
// Revision:
// Revision 0.01 - File Created
// Additional Comments:
// 
//////////////////////////////////////////////////////////////////////////////////


module main(
    input [11:0]ADC_Data,
    output ADC_CLK,
    input Reset,
    output UART_TX,
    input UART_RX,
    input PL_Key,
    output lcd_0_bl,
    output [15:0]lcd_0_data,
    output lcd_0_de,
    output lcd_0_hs,
    output lcd_0_pclk,
    output lcd_0_vs,
    input State
    );
    
    wire System_CLK;
    wire [18:0]Range;
    wire [12:0]Sample;
    wire FFT_valid;
    wire [31:0]FFT_tdata;
    wire FFT_tlast;
    wire FFT_tready;
    wire FFT_tvalid;
    wire CLK_50M;
    wire CLK_50M_Delay;
    wire [11:0]Input_Data;
    wire [11:0]Fir_Data;
    wire [11:0]Vpp_value;
    wire [11:0]V_HP_value;
    wire [2:0]EMIO;
    wire Vpp_intr;
    wire [11:0]Dectect_Data;
    
    assign EMIO[0]=Vpp_intr;
    assign EMIO[1]=PL_Key;
    assign EMIO[2]=State;
    assign ADC_CLK=CLK_50M;
    
    System_wrapper ZYNQ(
        .System_CLK(System_CLK),
        .S_AXIS_S2MM_0_tdata(FFT_tdata),
        .S_AXIS_S2MM_0_tkeep(4'b1111),
        .S_AXIS_S2MM_0_tlast(FFT_tlast),
        .S_AXIS_S2MM_0_tready(FFT_tready),
        .S_AXIS_S2MM_0_tvalid(FFT_tvalid),
        .UART_0_0_rxd(UART_RX),
        .UART_0_0_txd(UART_TX),
        
        .lcd_0_bl(lcd_0_bl),
        .lcd_0_data(lcd_0_data),
        .lcd_0_de(lcd_0_de),
        .lcd_0_hs(lcd_0_hs),
        .lcd_0_pclk(lcd_0_pclk),
        .lcd_0_vs(lcd_0_vs),
        
        .gpio_rtl_0_tri_i({4'd0,V_HP_value,4'd0,Vpp_value}),
        .EMIO(EMIO)
    );
    
    clk_wiz_0 Global_CLK(
        .clk_in1(System_CLK),
        .clk_out1(CLK_50M_Delay),
        .clk_out2(CLK_50M)
    );
    
     AD9226 ADC(
	   .Clk_Read(CLK_50M_Delay),				//系统时钟
				//超出范围
	   .Adc_In(ADC_Data),		//输入数据
	   .adc_out(Input_Data)
    );
   
    wire ADC_Full;
    wire [11:0]FIFO_Data;
    wire ADC_Empty;
    fifo_generator_0 ADC_fifo(
        .full(ADC_Full),
        .din(Input_Data),
        .wr_en(!ADC_Full),
        
        .empty(ADC_Empty),
        .dout(FIFO_Data),
        .rd_en(!ADC_Empty),
        
        .wr_clk(CLK_50M),
        .rd_clk(System_CLK)
    );
    assign Dectect_Data=FIFO_Data ;
    FIR_1M FIR(
        .Orign_Data(FIFO_Data),
        .CLK_H(System_CLK),
        .Reset(Reset),
        .FIR_Data(Fir_Data)
    );
    
    Vpp_Dectect(
        .CLK_H(System_CLK),
        .Data(Dectect_Data),
        .Vpp(Vpp_value),
        .V_HP(V_HP_value),
        .Dectect_end(Vpp_intr),
        .Reset(Reset)
    );
    
    
    
    Fre_Dectect FFT(
        .wave(Dectect_Data),
        .CLK_H(System_CLK),
        .Reset(Reset),
        .range(Range),
        .sample(Sample),
        .data_valid(FFT_valid)
    );
    
    
    axis_pack Pack(
        .CLK_H(System_CLK),
        .Reset(Reset),
        .range_in(Range),
        .sample_in(Sample),        
        .data_valid_in(1'b1),    
        .m_axis_tdata(FFT_tdata),
        .m_axis_tvalid(FFT_tvalid),
        .m_axis_tlast(FFT_tlast),
        .m_axis_tready(FFT_tready)
    );
    
    ila_0 ila(
        .clk(System_CLK),
        .probe0(Input_Data),
        .probe1(Fir_Data),
        .probe2(Range),
        .probe3(Sample)
    );
    
    
endmodule
