`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// 模块: FFT
// 功能: ADC 采样 -> BRAM -> xFFT IP -> 频率峰值检测
//   1. 8192 点采样存入 BRAM (上电先清零避免未定义值)
//   2. 矩形窗: 数据直送 FFT
//   3. 接收 FFT 输出 {IM, RE}, 提取 sample 序号
//////////////////////////////////////////////////////////////////////////////////

module FFT(
    wave_in,
    CLK_H,
    Reset,
    fft_out,
    sample_cnt,
    fft_out_valid,
    fft_event_frame_started,
    fft_event_tlast_unexpected,
    fft_event_tlast_missing,
    fft_event_data_in_channel_halt
    );

    //=================== 端口 ===================//
    input  [11:0] wave_in;          // ADC 输入
    input         CLK_H;            // 系统时钟
    input         Reset;            // 复位

    output reg [63:0] fft_out;      // FFT 输出 {IM[31:0], RE[31:0]}
    output     [12:0] sample_cnt;   // 采样序号
    output            fft_out_valid;

    output fft_event_frame_started;
    output fft_event_tlast_unexpected;
    output fft_event_tlast_missing;
    output fft_event_data_in_channel_halt;


    //=================== 内部寄存器 ===================//
    reg  Sample_finish;
    reg  Sample_start;
    reg  fft_start_flag;
    reg  data_finish_flag;
    reg  config_sent;

    reg  [9:0]  s_cnt;             // 采样降频计数器
    reg  [13:0] addr;              // 采样写地址
    reg  [12:0] Reset_cnt;         // 复位等待计数
    reg  [13:0] count;             // FFT 发送读地址
    reg  [13:0] sample_wire;       // 延迟后的 sample 序号
    reg         config_valid;

    //=================== 采样 BRAM (blk_mem_gen_0) ===================//
    reg         bram_ena;
    reg         bram_wea;
    reg         bram_init_done;        // BRAM 初始化完成标志
    reg  [13:0] bram_init_addr;       // 初始化写地址

    wire [11:0] bram_dina;             // BRAM 写数据
    wire [11:0] bram_out;              // BRAM 读数据

    wire        fft_send_active;       // FFT 发送阶段有效
    wire        bram_wea_safe;         // 发送期间禁止写
    wire [13:0] bram_addr_safe;        // BRAM 地址 (采样/发送复用)


    //=================== FFT IP 接口 (xfft_0) ====================//
    wire              fft_s_config_tready;
    wire signed [31:0] fft_s_data_tdata;
    reg               fft_s_data_tvalid;
    wire              fft_s_data_tready;
    reg               fft_s_data_tlast;

    wire signed [63:0] fft_m_data_tdata;
    wire               fft_m_data_tvalid;
    reg                fft_m_data_tready;
    wire               fft_m_data_tlast;
    wire [23:0]        fft_m_data_tuser;

    wire fft_event_frame_started;
    wire fft_event_tlast_unexpected;
    wire fft_event_tlast_missing;
    wire fft_event_status_channel_halt;
    wire fft_event_data_in_channel_halt;
    wire fft_event_data_out_channel_halt;

    reg  fifo_rs;


    //=================== 数据通路连接 ===================//
    assign bram_dina = bram_init_done ? wave_in : 12'd0;
    assign fft_send_active = fft_start_flag && !data_finish_flag;
    assign bram_wea_safe = fft_send_active ? 1'b0 : bram_wea;  // 发送时禁止写

    assign bram_addr_safe = (!bram_init_done) ? bram_init_addr :  // 初始化
                            fft_send_active   ? count :           // FFT 发送
                            (bram_wea ? addr : count);            // 采样写

    // 矩形窗: 数据直送 FFT
    assign fft_s_data_tdata = {20'b0, bram_out};

    assign sample_cnt    = sample_wire;
    assign fft_out_valid = fft_m_data_tvalid;


    //=================== 采样 BRAM ===================//
    blk_mem_gen_0 sample(
        .addra (bram_addr_safe),
        .clka  (CLK_H),
        .dina  (bram_dina),
        .douta (bram_out),
        .ena   (bram_ena),
        .wea   (bram_wea_safe)
    );


    //=================== Xilinx FFT IP ===================//
    xfft_0 fft(
        .aclk                     (CLK_H),
        .aresetn                  (Reset),
        // config: 8'd1 = 正变换 FFT
        .s_axis_config_tdata      (8'd1),
        .s_axis_config_tvalid     (config_valid),
        .s_axis_config_tready     (fft_s_config_tready),
        // 数据: [31:16]=虚部, [15:0]=实部(已加窗)
        .s_axis_data_tdata        (fft_s_data_tdata),
        .s_axis_data_tvalid       (fft_s_data_tvalid),
        .s_axis_data_tready       (fft_s_data_tready),
        .s_axis_data_tlast        (fft_s_data_tlast),
        // 输出
        .m_axis_data_tdata        (fft_m_data_tdata),
        .m_axis_data_tuser        (fft_m_data_tuser),
        .m_axis_data_tvalid       (fft_m_data_tvalid),
        .m_axis_data_tlast        (fft_m_data_tlast),
        // 事件
        .event_frame_started      (fft_event_frame_started),
        .event_tlast_unexpected   (fft_event_tlast_unexpected),
        .event_tlast_missing      (fft_event_tlast_missing),
        .event_data_in_channel_halt (fft_event_data_in_channel_halt)
    );


    //=================== 阶段1: 采样 + BRAM 初始化 ===================//
    always @(posedge CLK_H or negedge Reset) begin
        if (!Reset) begin
            Reset_cnt      <= 13'd0;
            addr           <= 14'd0;
            Sample_finish  <= 1'd0;
            Sample_start   <= 1'd0;
            bram_ena       <= 1'b1;
            bram_wea       <= 1'b0;
            s_cnt          <= 10'b0;
            fft_start_flag <= 1'b0;
            bram_init_done <= 1'b0;
            bram_init_addr <= 14'd0;
        end
        //-- BRAM 初始化: 全写零, 防止未定义初始值 --//
        else if (!bram_init_done) begin
            Reset_cnt <= 13'd0;
            bram_ena  <= 1'b1;
            bram_wea  <= 1'b1;
            if (bram_init_addr >= 13'd8191) begin
                bram_init_done <= 1'b1;
                Sample_start <= 1'd1;
            end
            else begin
                bram_init_addr <= bram_init_addr + 1'd1;
            end
        end
        //-- 采样: 50 分频 = 2MHz 采样率, 写 8192 点 --//
        else if (s_cnt >= 10'd49) begin
            s_cnt <= 10'd0;
            if (Sample_start && !Sample_finish) begin
                if (addr >= 14'd8191) begin
                    bram_wea       <= 1'b0;
                    fft_start_flag <= 1'd1;     // 采样完毕, 启动 FFT
                    Sample_finish  <= 1'd1;
                    Sample_start   <= 1'd0;
                end
                else if (!Sample_finish) begin
                    bram_wea <= 1'b1;
                    addr     <= addr + 13'd1;
                end
            end
            //-- 等待复位后 500 周期再重新采样 --//
            else begin
                if (Reset_cnt >= 13'd500) begin
                    Sample_start   <= 1'd1;
                    Reset_cnt      <= 13'd0;
                    fft_start_flag <= 1'b0;
                    Sample_finish  <= 1'b0;
                    bram_wea       <= 1'b1;
                    addr           <= 13'd0;
                end
                else if (data_finish_flag) begin
                    Reset_cnt <= Reset_cnt + 1'd1;
                end
                else begin
                    Reset_cnt <= 13'd0;
                end
            end
        end
        else begin
            if (!data_finish_flag) Reset_cnt <= 13'd0;
            s_cnt <= s_cnt + 13'd1;
        end
    end


    //=================== 阶段2: FFT 数据发送 ===================//
    always @(posedge CLK_H or negedge Reset) begin
        if (!Reset) begin
            fft_s_data_tvalid <= 1'b0;
            fft_s_data_tlast  <= 1'b0;
            data_finish_flag  <= 1'b0;
            count             <= 13'd0;
        end
        else if (fft_start_flag && !data_finish_flag) begin
            if (!config_sent) begin
                fft_s_data_tvalid <= 1'b0;          // 等 config 先发
            end
            else if (fft_s_data_tready) begin
                if (count >= 14'd8191) begin
                    fft_s_data_tvalid <= 1'b1;
                    fft_s_data_tlast  <= 1'b1;
                    data_finish_flag  <= 1'b1;      // 末帧
                end
                else begin
                    fft_s_data_tvalid <= 1'b1;
                    count <= count + 1'b1;
                end
            end
        end
        else begin
            fft_s_data_tlast  <= 1'b0;
            fft_s_data_tvalid <= 1'b0;
            if (Sample_start) begin
                fft_s_data_tvalid <= 1'b0;
                data_finish_flag  <= 1'b0;
                count             <= 13'd0;
            end
        end
    end


    //=================== 阶段3: FFT config + 结果接收 ===================//
    always @(posedge CLK_H or negedge Reset) begin
        if (!Reset) begin
            config_valid       <= 0;
            fft_out            <= 0;
            config_sent        <= 0;
            fft_m_data_tready  <= 1'b1;
        end
        else begin
            if (Sample_start) begin
                config_sent  <= 0;
                config_valid <= 0;
            end
            // 发送 FFT config (正变换 FFT = 8'd1)
            if (fft_start_flag && !config_sent) begin
                config_valid <= 1;
            end
            if ((fft_s_config_tready == 1'b1) && (config_valid == 1)) begin
                config_valid <= 0;
                config_sent  <= 1;
            end
            // 接收 FFT 输出
            if (fft_m_data_tvalid == 1'b1) begin
                fft_out      <= fft_m_data_tdata;
                sample_wire  <= fft_m_data_tuser[12:0];  // tuser 低 13bit = sample 序号
            end
        end
    end

endmodule
