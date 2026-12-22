`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 2026/07/29 09:08:11
// Design Name: 
// Module Name: Fre_Dectect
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


module Fre_Dectect(
    wave,
    CLK_H,
    Reset,
    range,
    sample,
    data_valid,
    fft_event_frame_started,
    fft_event_tlast_unexpected,
    fft_event_tlast_missing,
    fft_event_data_in_channel_halt

);

    parameter width=16-1;

    input [11:0]wave;
    input CLK_H;
    input Reset;

    output reg [18:0]range;
    output     data_valid;
    output reg [12:0]sample;

    output fft_event_frame_started;
    output fft_event_tlast_unexpected;
    output fft_event_tlast_missing;
    output fft_event_data_in_channel_halt;

    wire fft_out_valid;
    wire [12:0]Sample_CNT;
    wire [63:0]fre_med;

    FFT fft_task(
        .CLK_H(CLK_H),
        .Reset(Reset),
        .wave_in(wave),
        .fft_out(fre_med),
        .sample_cnt(Sample_CNT),
        .fft_out_valid(fft_out_valid),
        .fft_event_frame_started(fft_event_frame_started),
        .fft_event_tlast_unexpected(fft_event_tlast_unexpected),
        .fft_event_tlast_missing(fft_event_tlast_missing),
        .fft_event_data_in_channel_halt(fft_event_data_in_channel_halt)
    );

    wire [51:0]med_I;
    wire [51:0]med_Q;
    
    mult_gen_0 mod_I(
        .CLK(CLK_H),
        .A(fre_med[25:0]),
        .B(fre_med[25:0]),
        .P(med_I)
    );
    
     mult_gen_0 mod_Q(
        .CLK(CLK_H),
        .A(fre_med[57:32]),
        .B(fre_med[57:32]),
        .P(med_Q)
    );
    
    reg sqrt_in_valid;
    
    wire [10:0]fifo_count;
    
    wire full_flag;
    wire empty_flag;
    
    reg wr_en;
    
    wire [15:0]fre_cnt_med;
    wire fre_cnt_valid;
    
    
    wire [19:0]modulus;
    wire sqrt_out_valid;
    wire [12:0]sample_out;
    wire [53:0]Sum;
    assign Sum={med_I[51],med_I[51],med_I}+{med_Q[51],med_Q[51],med_Q};
    cordic_0 cordic_sqrt_0(
        .aclk(CLK_H),
        .s_axis_cartesian_tdata(Sum[53:6]),
        .s_axis_cartesian_tvalid(sqrt_in_valid),
        .s_axis_cartesian_tuser(Sample_CNT),
        
        .m_axis_dout_tdata(modulus),
        .m_axis_dout_tvalid(sqrt_out_valid),
        .m_axis_dout_tuser(sample_out)
    );
    

    
  
    
    reg [12:0]cnt;
    reg [12:0]sample_delay_1;
    reg [12:0]sample_delay_2;
    reg [12:0]sample_delay_3;
    reg [12:0]sample_delay_4;
    reg [12:0]sample_delay_5;
    reg [12:0]sample_delay_6;
    reg [12:0]sample_delay_7;
    assign data_valid = sqrt_out_valid;
    reg [16:0]Max_range;
    reg [12:0]Max_sample;
    
    always@(posedge CLK_H or negedge Reset)begin
        if(!Reset)begin
            range<=0;
            wr_en<=0;
            sqrt_in_valid<=0;
            cnt<=0;
            sample_delay_1<=0;
            sample<=0;
            sample_delay_1<=0;
            sample_delay_2<=0;
            sample_delay_3<=0;
            sample_delay_4<=0;
            sample_delay_5<=0;
            sample_delay_6<=0;
            sample_delay_7<=0;
        end
        
        else begin
        
            sqrt_in_valid<=1'b1;
            
            if(sqrt_out_valid)begin
                sample_delay_1<=sample_out;
                sample_delay_2<=sample_delay_1;
                sample_delay_3<=sample_delay_2;
                sample_delay_4<=sample_delay_3;
                sample_delay_5<=sample_delay_4;
                sample_delay_6<=sample_delay_5;
                sample_delay_7<=sample_delay_6;
                sample<=sample_delay_7;
                range<=modulus;
            end
            
            if(sample<=12'd4095)begin
                if(sample==12'd0)begin 
                    Max_range<=17'd0;
                    Max_sample<=10'd0;
                end
                else begin
                    if(range>=Max_range)begin
                        Max_range<=range;
                        Max_sample<=sample;
                    end
                end
            end
        end
    end
    
endmodule

