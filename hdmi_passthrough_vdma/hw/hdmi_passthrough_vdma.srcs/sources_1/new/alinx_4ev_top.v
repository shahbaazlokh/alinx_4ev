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

// ALINX 4EV HDMI passthrough VDMA top level.
// The 200 MHz board clock is converted to the 148.5 MHz video clock used by
// the block design's AXI4-Stream video output and video timing controller.
module alinx_4ev_top (
    input  wire        SYS_CLK_P,
    input  wire        SYS_CLK_N,
    inout  wire        EDID_SCL,
    inout  wire        EDID_SDA,
    input  wire        HDMI_IN_CLK,
    input  wire [23:0] HDMI_IN_DATA,
    input  wire        HDMI_IN_DE,
    input  wire        HDMI_IN_HS,
    inout  wire        HDMI_IN_I2C_SCL_IO,
    inout  wire        HDMI_IN_I2C_SDA_IO,
    input  wire        HDMI_IN_VS,
    output wire        HDMI_OUT_CLK,
    output wire [23:0] HDMI_OUT_DATA,
    output wire        HDMI_OUT_DE,
    output wire        HDMI_OUT_HS,
    inout  wire        HDMI_OUT_I2C_SCL_IO,
    inout  wire        HDMI_OUT_I2C_SDA_IO,
    output wire        HDMI_OUT_VS,
    output wire [0:0]  HDMI_RSTN_TRI_O,
    output wire [0:0]  HPD
);

wire sys_clk;
wire video_clk_mmcm;
wire video_clk;
wire clk_feedback;
wire mmcm_locked;

wire [15:0] mmcm_do_unused;
wire mmcm_drdy_unused;
wire mmcm_clkout0b_unused;
wire mmcm_clkout1b_unused;
wire mmcm_clkout2_unused;
wire mmcm_clkout2b_unused;
wire mmcm_clkout3_unused;
wire mmcm_clkout3b_unused;
wire mmcm_clkout4_unused;
wire mmcm_clkout5_unused;
wire mmcm_clkout6_unused;
wire mmcm_clkin_stopped_unused;
wire mmcm_clkfb_stopped_unused;
wire eeprom_clk;
wire eeprom_reset;

IBUFDS sys_clk_ibufds (
    .I  (SYS_CLK_P),
    .IB (SYS_CLK_N),
    .O  (sys_clk)
);

// 200 MHz * 6.5 / 8.75 = 148.57143 MHz.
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
    .CLKIN1_PERIOD(5.000)
) video_mmcm (
    .CLKFBOUT      (clk_feedback),
    .CLKFBOUTB     (),
    .CLKOUT0       (video_clk_mmcm),
    .CLKOUT0B      (mmcm_clkout0b_unused),
    .CLKOUT1       (),
    .CLKOUT1B      (mmcm_clkout1b_unused),
    .CLKOUT2       (mmcm_clkout2_unused),
    .CLKOUT2B      (mmcm_clkout2b_unused),
    .CLKOUT3       (mmcm_clkout3_unused),
    .CLKOUT3B      (mmcm_clkout3b_unused),
    .CLKOUT4       (mmcm_clkout4_unused),
    .CLKOUT5       (mmcm_clkout5_unused),
    .CLKOUT6       (mmcm_clkout6_unused),
    .CLKFBIN       (clk_feedback),
    .CLKIN1        (sys_clk),
    .CLKIN2        (1'b0),
    .CLKINSEL      (1'b1),
    .DADDR         (7'h00),
    .DCLK          (1'b0),
    .DEN           (1'b0),
    .DI            (16'h0000),
    .DO            (mmcm_do_unused),
    .DRDY          (mmcm_drdy_unused),
    .DWE           (1'b0),
    .PSCLK         (1'b0),
    .PSEN          (1'b0),
    .PSINCDEC      (1'b0),
    .PSDONE        (),
    .LOCKED        (mmcm_locked),
    .CLKINSTOPPED  (mmcm_clkin_stopped_unused),
    .CLKFBSTOPPED  (mmcm_clkfb_stopped_unused),
    .PWRDWN        (1'b0),
    .RST           (1'b0),
    .CDDCDONE      (),
    .CDDCREQ       (1'b0)
);

BUFG video_clk_buf (
    .I (video_clk_mmcm),
    .O (video_clk)
);

assign HDMI_OUT_CLK = video_clk;

// The EEPROM is outside the block design. Its clock and synchronized reset are
// supplied by the Zynq UltraScale+ PS FCLK0 domain (100 MHz).
design_1_wrapper design_1_wrapper_inst (
    .eeprom_clk         (eeprom_clk),
    .eeprom_reset       (eeprom_reset),
    .hdmi_in_clk        (HDMI_IN_CLK),
    .hdmi_in_data       (HDMI_IN_DATA),
    .hdmi_in_de         (HDMI_IN_DE),
    .hdmi_in_hs         (HDMI_IN_HS),
    .hdmi_in_i2c_scl_io (HDMI_IN_I2C_SCL_IO),
    .hdmi_in_i2c_sda_io (HDMI_IN_I2C_SDA_IO),
    .hdmi_in_vs         (HDMI_IN_VS),
    .hdmi_out_data      (HDMI_OUT_DATA),
    .hdmi_out_de        (HDMI_OUT_DE),
    .hdmi_out_hs        (HDMI_OUT_HS),
    .hdmi_out_i2c_scl_io(HDMI_OUT_I2C_SCL_IO),
    .hdmi_out_i2c_sda_io(HDMI_OUT_I2C_SDA_IO),
    .hdmi_out_vs        (HDMI_OUT_VS),
    .hdmi_rstn_tri_o    (HDMI_RSTN_TRI_O),
    .hpd                (HPD),
    .video_clk          (video_clk)
);

edid_eeprom edid_eeprom_inst (
    .SampleClk (eeprom_clk),
    .sRst      (eeprom_reset),
    .aSDA      (EDID_SDA),
    .aSCL      (EDID_SCL)
);

endmodule

`default_nettype wire
