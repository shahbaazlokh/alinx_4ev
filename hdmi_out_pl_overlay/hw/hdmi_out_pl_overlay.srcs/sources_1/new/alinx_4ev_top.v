`timescale 1ns / 1ps
`default_nettype none
//////////////////////////////////////////////////////////////////////////////////
//                                                                              //
//                                                                              //
//  Author: meisq                                                               //
//          msq@qq.com                                                          //
//          ALINX(shanghai) Technology Co.,Ltd                                  //
//          heijin                                                              //
//     WEB: http://www.alinx.cn/                                                //
//     BBS: http://www.heijin.org/                                              //
//                                                                              //
//////////////////////////////////////////////////////////////////////////////////
//                                                                              //
// Copyright (c) 2017,ALINX(shanghai) Technology Co.,Ltd                        //
//                    All rights reserved                                       //
//                                                                              //
// This source file may be used and distributed without restriction provided    //
// that this copyright statement is not removed from the file and that any      //
// derivative work contains the original copyright notice and the associated    //
// disclaimer.                                                                  //
//                                                                              //
//////////////////////////////////////////////////////////////////////////////////
// ALINX 4EV HDMI transmitter top level.
// TX-only datapath: differential clock -> MMCM -> color bar -> overlay -> ADV7511.
module alinx_4ev_top #(
    // 1 selects the ROM/COE-backed OSD; 0 selects the lightweight PL overlay.
    parameter integer USE_ROM = 1
)(
    input  wire        SYS_CLK_P,
    input  wire        SYS_CLK_N,
    output wire        HDMI_CLK,
    output wire [23:0] HDMI_DATA,
    output wire        HDMI_DE,
    output wire        HDMI_HS,
    output wire        HDMI_VS,
    inout  wire        HDMI_SCL,
    inout  wire        HDMI_SDA
);

wire        video_clk;
wire        clk_100m;
wire        pll_locked;
wire        clk_sys_in;
wire        clk_fb;
wire        clk_148_5m_mmcm;
wire        clk_100m_mmcm;
wire        clk_fb_unused;
wire        clk_out0b_unused;
wire        clk_out1b_unused;
wire        clk_out2_unused;
wire        clk_out2b_unused;
wire        clk_out3_unused;
wire        clk_out3b_unused;
wire        clk_out4_unused;
wire        clk_out5_unused;
wire        clk_out6_unused;
wire        clk_in_stopped_unused;
wire        clk_fb_stopped_unused;
wire [15:0] dr_do_unused;
wire        dr_drdy_unused;
wire        ps_done_unused;
wire        video_hs;
wire        video_vs;
wire        video_de;
wire [7:0]  video_r;
wire [7:0]  video_g;
wire [7:0]  video_b;
wire        overlay_hs;
wire        overlay_vs;
wire        overlay_de;
wire [23:0] overlay_data;
wire [9:0]  lut_index;
wire [31:0] lut_data;

assign HDMI_CLK  = video_clk;
assign HDMI_DATA = overlay_data;
assign HDMI_DE   = overlay_de;
assign HDMI_HS   = overlay_hs;
assign HDMI_VS   = overlay_vs;

color_bar hdmi_color_bar(
    .clk   (video_clk),
    .rst   (~pll_locked),
    .hs    (video_hs),
    .vs    (video_vs),
    .de    (video_de),
    .rgb_r (video_r),
    .rgb_g (video_g),
    .rgb_b (video_b)
);

generate
    if (USE_ROM != 0) begin : gen_rom_overlay
        osd_display hdmi_overlay_rom(
            .rst_n   (pll_locked),
            .pclk    (video_clk),
            .i_hs    (video_hs),
            .i_vs    (video_vs),
            .i_de    (video_de),
            .i_data  ({video_r, video_g, video_b}),
            .o_hs    (overlay_hs),
            .o_vs    (overlay_vs),
            .o_de    (overlay_de),
            .o_data  (overlay_data)
        );
    end else begin : gen_pl_overlay
        pl_overlay hdmi_overlay_pl(
            .clk     (video_clk),
            .rst     (~pll_locked),
            .i_hs    (video_hs),
            .i_vs    (video_vs),
            .i_de    (video_de),
            .i_data  ({video_r, video_g, video_b}),
            .o_hs    (overlay_hs),
            .o_vs    (overlay_vs),
            .o_de    (overlay_de),
            .o_data  (overlay_data)
        );
    end
endgenerate

// Convert the 200 MHz board clock to the two clocks used by the TX path.
IBUFDS sys_clk_ibufds(
    .I  (SYS_CLK_P),
    .IB (SYS_CLK_N),
    .O  (clk_sys_in)
);

// MMCM clock calculation:
//   F_VCO     = F_IN * CLKFBOUT_MULT_F / DIVCLK_DIVIDE
//             = 200 MHz * 6.5 / 1 = 1300 MHz
//   F_VIDEO   = F_VCO / CLKOUT0_DIVIDE_F
//             = 1300 MHz / 8.75 = 148.57143 MHz
//   F_I2C     = F_VCO / CLKOUT1_DIVIDE
//             = 1300 MHz / 13 = 100 MHz
//
// The 148.57143 MHz clock is the legal MMCM result closest to the
// 148.5 MHz pixel clock required for 1920x1080 video timing.
MMCME4_ADV #(
    .BANDWIDTH("OPTIMIZED"),
    .COMPENSATION("AUTO"),
    .STARTUP_WAIT("FALSE"),
    .DIVCLK_DIVIDE(1),
    .CLKFBOUT_MULT_F(6.500),
    .CLKFBOUT_PHASE(0.000),
    .CLKOUT0_DIVIDE_F(8.750),
    .CLKOUT0_PHASE(0.000),
    .CLKOUT0_DUTY_CYCLE(0.500),
    .CLKOUT1_DIVIDE(13),
    .CLKOUT1_PHASE(0.000),
    .CLKOUT1_DUTY_CYCLE(0.500),
    .CLKIN1_PERIOD(5.000)
) mmcm_adc(
    .CLKFBOUT      (clk_fb),
    .CLKFBOUTB     (clk_fb_unused),
    .CLKOUT0       (clk_148_5m_mmcm),
    .CLKOUT0B      (clk_out0b_unused),
    .CLKOUT1       (clk_100m_mmcm),
    .CLKOUT1B      (clk_out1b_unused),
    .CLKOUT2       (clk_out2_unused),
    .CLKOUT2B      (clk_out2b_unused),
    .CLKOUT3       (clk_out3_unused),
    .CLKOUT3B      (clk_out3b_unused),
    .CLKOUT4       (clk_out4_unused),
    .CLKOUT5       (clk_out5_unused),
    .CLKOUT6       (clk_out6_unused),
    .CLKFBIN       (clk_fb),
    .CLKIN1        (clk_sys_in),
    .CLKIN2        (1'b0),
    .CLKINSEL      (1'b1),
    .DADDR         (7'h00),
    .DCLK          (1'b0),
    .DEN           (1'b0),
    .DI            (16'h0000),
    .DO            (dr_do_unused),
    .DRDY          (dr_drdy_unused),
    .DWE           (1'b0),
    .CDDCDONE      (),
    .CDDCREQ       (1'b0),
    .PSCLK         (1'b0),
    .PSEN          (1'b0),
    .PSINCDEC      (1'b0),
    .PSDONE        (ps_done_unused),
    .LOCKED        (pll_locked),
    .CLKINSTOPPED  (clk_in_stopped_unused),
    .CLKFBSTOPPED  (clk_fb_stopped_unused),
    .PWRDWN        (1'b0),
    .RST           (1'b0)
);

BUFG video_clk_buf(
    .I (clk_148_5m_mmcm),
    .O (video_clk)
);

BUFG clk_100m_buf(
    .I (clk_100m_mmcm),
    .O (clk_100m)
);

// Configure the ADV7511 transmitter through its I2C control interface.
i2c_config i2c_config_m0(
    .rst            (~pll_locked),
    .clk            (clk_100m),
    .clk_div_cnt    (16'd499),
    .i2c_addr_2byte (1'b0),
    .lut_index      (lut_index),
    .lut_dev_addr   (lut_data[31:24]),
    .lut_reg_addr   (lut_data[23:8]),
    .lut_reg_data   (lut_data[7:0]),
    .error          (),
    .done           (),
    .i2c_scl        (HDMI_SCL),
    .i2c_sda        (HDMI_SDA)
);

lut_adv7511 lut_adv7511_m0(
    .lut_index (lut_index),
    .lut_data  (lut_data)
);

design_1_wrapper design_1_wrapper_inst();

endmodule

`default_nettype wire
