`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 2026/07/30 04:59:17
// Design Name: 
// Module Name: Vpp_Dectect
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


module Vpp_Dectect(
    input CLK_H,
    input [11:0]Data,
    output reg [11:0]Vpp,
    output reg [11:0]V_HP,
    output Dectect_end,
    input Reset
    );
    
    reg [11:0]Vpp_Med;
    reg [11:0]V_HP_Med;
    reg [9:0]R_cnt;
    reg [15:0]S_cnt;
    reg [11:0]Max_V;
    reg [11:0]Min_V;
    
    assign  Dectect_end=(S_cnt<=16'd20000);
    
    always@(posedge CLK_H or negedge Reset)begin
        if(!Reset)begin
            Max_V<=12'd0;
            Min_V<=12'b1111_1111_1111;
            S_cnt<=16'd0;
            R_cnt<=10'd0;
            Vpp<=12'd0;
            V_HP<=12'd0;
        end
        else if (S_cnt<=16'd20000)begin
            if(Data>Max_V&&Data<=12'd2047) Max_V<=Data;
            else if (Data<Min_V&&Data>=12'd2048) Min_V<=Data;
            R_cnt<=10'd0;
            S_cnt<=S_cnt+1'd1;
        end
        else begin
            R_cnt<=R_cnt+1'd1;
            Vpp_Med<=Max_V-Min_V;
            V_HP_Med<=Max_V;
            if(R_cnt>=10'd50) begin 
                S_cnt<=16'd0;
                Max_V<=12'd0;
                Min_V<=12'b1111_1111_1111;
                Vpp<=Vpp_Med;
                V_HP<=V_HP_Med;
            end
        end
    end
endmodule
