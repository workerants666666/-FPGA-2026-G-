`timescale 1ns / 1ps
//
// axis_pack: BRAM????? + AXI-Stream???
//   CAPTURE: sample??2047->2047?????дBRAM(???=sample?±?)
//   SEND:    ???BRAM(???0->2047)?????DMA, ??????л?CAPTURE
//
// ??????: {4'b0, range[16:0], sample[10:0]}
//

module axis_pack (
    input         CLK_H,
    input         Reset,

    input  [18:0] range_in,
    input  [12:0] sample_in,
    input         data_valid_in,

    // AXI-Stream ??? -> DMA S2MM
    output [31:0] m_axis_tdata,
    output        m_axis_tvalid,
    output        m_axis_tlast,
    input         m_axis_tready
);

    //===============================================================
    // BRAM: 32bit x 4096, ?????
    //===============================================================
    wire [13:0] bram_addr;
    wire [31:0] data_in;
    wire [31:0] data_out;
    wire        ena;
    wire        wea;

    blk_mem_gen_1 FFT_data_ram (
        .addra (bram_addr),
        .clka  (CLK_H),
        .dina  (data_in),
        .douta (data_out),
        .ena   (ena),
        .wea   (wea)
    );

    //===============================================================
    // ????: CAPTURE(дBRAM) <-> SEND(??BRAM->DMA)
    //===============================================================
    localparam CAPTURE = 1'b0;
    localparam SEND    = 1'b1;

    reg         state;
    reg  [13:0] rd_addr;        // SEND??ζ????
    reg         rd_valid;       // BRAM?????1???valid

    // sample???1??, ??????????
    reg  [12:0] sample_d1;
    always @(posedge CLK_H) sample_d1 <= sample_in;

    // ?????????: sample??2047->2047, ?????????
    wire frame_end_pulse = (sample_d1 != 13'd8191) && (sample_in == 13'd8191);

    always @(posedge CLK_H or negedge Reset) begin
        if (!Reset) begin
            state    <= CAPTURE;
            rd_addr  <= 14'd0;
            rd_valid <= 1'b0;
        end
        else case (state)

            //---- ????: дBRAM, ???=sample ----//
            CAPTURE: begin
                rd_valid <= 1'b0;
                if (frame_end_pulse && data_valid_in) begin
                    state   <= SEND;
                    rd_addr <= 14'd0;
                end
            end

            //---- 发送: 读BRAM 0->2047, 逐拍输出到DMA ----//
            SEND: begin
                if (rd_addr == 14'd8191 && !rd_valid) begin
                    // 已发完最后一拍, 等sample落在2047(帧间隙)再切回捕获
                    if (sample_in == 13'd8191 && sample_d1 == 13'd8191) begin
                        state   <= CAPTURE;
                        rd_addr <= 14'd0;
                    end
                end
                else if (rd_valid && m_axis_tready) begin
                    if (rd_addr == 14'd8191) begin
                        rd_valid <= 1'b0;       // 最后一拍发出, 停valid
                    end
                    else begin
                        rd_addr  <= rd_addr + 1'd1;
                        rd_valid <= 1'b1;
                    end
                end
                else begin
                    rd_valid <= 1'b1;           // 首拍: 设BRAM地址, 下一拍数据有效
                end
            end
        endcase
    end

    //===============================================================
    // BRAM ???????
    //===============================================================
    assign ena      = 1'b1;
    assign wea      = (state == CAPTURE) && data_valid_in;
    assign bram_addr = (state == CAPTURE) ? {1'b0, sample_in} : rd_addr;
    assign data_in  = {range_in,sample_in};

    //===============================================================
    // AXI-Stream ??? (???BRAM?????1??, rd_valid?????????)
    //===============================================================
    assign m_axis_tdata  = data_out;
    assign m_axis_tvalid = (state == SEND) && rd_valid;
    assign m_axis_tlast  = (state == SEND) && rd_valid && (rd_addr == 14'd8191);

endmodule


