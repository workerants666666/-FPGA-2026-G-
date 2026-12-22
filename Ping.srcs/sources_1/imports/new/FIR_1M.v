`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 2026/07/30 15:26:43
// Design Name: 
// Module Name: FIR_1M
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


module FIR_1M(
    input [11:0]Orign_Data,
    input CLK_H,
    input Reset,
    output reg [11:0]FIR_Data
    );
    
    wire [28:0]Fir_Data_Med;
    wire Fir_tvalid;
    fir_compiler_0(
        .aclk(CLK_H),
        .s_axis_data_tdata(Orign_Data),
        .s_axis_data_tvalid(1'b1),
        .m_axis_data_tdata(Fir_Data_Med),
        .m_axis_data_tvalid(Fir_tvalid)
    );
    
    always@(posedge CLK_H or negedge Reset)begin
        if(!Reset)begin
            FIR_Data<=12'd0;
        end
        else begin
            if(Fir_tvalid) FIR_Data<=Fir_Data_Med[28:17];
        end
    end 
endmodule
