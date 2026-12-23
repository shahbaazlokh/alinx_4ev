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

// ALINX 4EV HDMI passthrough top level.
// ADV7611 native video input is forwarded directly to the ADV7511 parallel
// input. The RX and TX devices retain separate I2C control buses.
module alinx_4ev_top(
    input  wire        SYS_CLK_P,
    input  wire        SYS_CLK_N,
    input  wire        VIN_CLK,
    input  wire        VIN_HS,
    input  wire        VIN_VS,
    input  wire        VIN_DE,
    input  wire [23:0] VIN_DATA,
    inout  wire        VIN_SCL,
    inout  wire        VIN_SDA,
    inout  wire        EDID_SCL,
    inout  wire        EDID_SDA,
    output wire        VIN_NRESET,
    output wire        HPD,
    output wire        HDMI_CLK,
    output wire [23:0] HDMI_DATA,
    output wire        HDMI_DE,
    output wire        HDMI_HS,
    output wire        HDMI_VS,
    inout  wire        HDMI_SCL,
    inout  wire        HDMI_SDA
);

wire        clk_sys_in;
wire        clk_fb;
wire        clk_100m;
wire        clk_100m_mmcm;
wire        clk_148_5m_mmcm;
wire        mmcm_locked;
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
wire [9:0]  adv7611_lut_index;
wire [31:0] adv7611_lut_data;
wire [9:0]  adv7511_lut_index;
wire [31:0] adv7511_lut_data;
wire        edid_scl_i;
wire        edid_scl_o;
wire        edid_scl_t;
wire        edid_sda_i;
wire        edid_sda_o;
wire        edid_sda_t;
reg         vin_hs_d0;
reg         vin_vs_d0;
reg         vin_de_d0;
reg [23:0]  vin_data_d0;
reg         vin_hs_d1;
reg         vin_vs_d1;
reg         vin_de_d1;
reg [23:0]  vin_data_d1;
reg         vin_hs_d2;
reg         vin_vs_d2;
reg         vin_de_d2;
reg [23:0]  vin_data_d2;

// MMCM clock calculation for the 200 MHz board oscillator:
//   F_VCO   = F_IN * CLKFBOUT_MULT_F / DIVCLK_DIVIDE
//           = 200 * 6.5 / 1 = 1300 MHz
//   F_VIDEO = F_VCO / CLKOUT0_DIVIDE_F
//           = 1300 / 8.75 = 148.57143 MHz
//   F_I2C   = F_VCO / CLKOUT1_DIVIDE
//           = 1300 / 13 = 100 MHz
IBUFDS sys_clk_ibufds(
    .I  (SYS_CLK_P),
    .IB (SYS_CLK_N),
    .O  (clk_sys_in)
);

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
    .LOCKED        (mmcm_locked),
    .CLKINSTOPPED  (clk_in_stopped_unused),
    .CLKFBSTOPPED  (clk_fb_stopped_unused),
    .PWRDWN        (1'b0),
    .RST           (1'b0)
);

BUFG clk_100m_buf(
    .I (clk_100m_mmcm),
    .O (clk_100m)
);

assign VIN_NRESET = mmcm_locked;
assign HPD        = 1'b1;

// ADV7611 configuration.
i2c_config adv7611_i2c_config(
    .rst            (~mmcm_locked),
    .clk            (clk_100m),
    .clk_div_cnt    (16'd499),
    .i2c_addr_2byte (1'b0),
    .lut_index      (adv7611_lut_index),
    .lut_dev_addr   (adv7611_lut_data[31:24]),
    .lut_reg_addr   (adv7611_lut_data[23:8]),
    .lut_reg_data   (adv7611_lut_data[7:0]),
    .error          (),
    .done           (),
    .i2c_scl        (VIN_SCL),
    .i2c_sda        (VIN_SDA)
);

lut_adv7611 adv7611_lut(
    .lut_index (adv7611_lut_index),
    .lut_data  (adv7611_lut_data)
);

// ADV7511 configuration.
i2c_config adv7511_i2c_config(
    .rst            (~mmcm_locked),
    .clk            (clk_100m),
    .clk_div_cnt    (16'd499),
    .i2c_addr_2byte (1'b0),
    .lut_index      (adv7511_lut_index),
    .lut_dev_addr   (adv7511_lut_data[31:24]),
    .lut_reg_addr   (adv7511_lut_data[23:8]),
    .lut_reg_data   (adv7511_lut_data[7:0]),
    .error          (),
    .done           (),
    .i2c_scl        (HDMI_SCL),
    .i2c_sda        (HDMI_SDA)
);

lut_adv7511 adv7511_lut(
    .lut_index (adv7511_lut_index),
    .lut_data  (adv7511_lut_data)
);

// Native source-synchronous passthrough from ADV7611 to ADV7511.
// The video bus is delayed by three VIN_CLK cycles so that all video
// components remain aligned. HDMI_CLK remains the original source clock.
assign HDMI_CLK  = VIN_CLK;
assign HDMI_DATA = vin_data_d2;
assign HDMI_DE   = vin_de_d2;
assign HDMI_HS   = vin_hs_d2;
assign HDMI_VS   = vin_vs_d2;

// HDMI DDC/EDID EEPROM presented to the upstream source.
EEPROM_8b #(
    .kSampleClkFreqInMHz(100),
    .kInitFileName("1080_edid.txt")
) edid_eeprom(
    .SampleClk (clk_100m),
    // The EDID model is clocked by the stable 100 MHz system clock. Keep it
    // out of the video/MMCM reset path, as in the working RX reference.
    .sRst      (1'b0),
    .aSDA_I    (edid_sda_i),
    .aSDA_O    (edid_sda_o),
    .aSDA_T    (edid_sda_t),
    .aSCL_I    (edid_scl_i),
    .aSCL_O    (edid_scl_o),
    .aSCL_T    (edid_scl_t)
);

IOBUF edid_scl_iobuf(
    .I  (edid_scl_o),
    .IO (EDID_SCL),
    .O  (edid_scl_i),
    .T  (edid_scl_t)
);

IOBUF edid_sda_iobuf(
    .I  (edid_sda_o),
    .IO (EDID_SDA),
    .O  (edid_sda_i),
    .T  (edid_sda_t)
);

native_vid_ila native_vid_ila_inst (
	.clk(VIN_CLK), // input wire clk
	.probe0(vin_hs_d2), // input wire [0:0]  probe0  
	.probe1(vin_vs_d2), // input wire [0:0]  probe1 
	.probe2(vin_de_d2), // input wire [0:0]  probe2 
	.probe3(vin_data_d2) // input wire [23:0]  probe3
);

// Capture the source-synchronous RX bus before forwarding it to the TX bus.
// Resetting on MMCM lock prevents unknown/stale values during startup.
always @(posedge VIN_CLK or negedge mmcm_locked)
begin
    if (!mmcm_locked) begin
        vin_hs_d0   <= 1'b0;
        vin_vs_d0   <= 1'b0;
        vin_de_d0   <= 1'b0;
        vin_data_d0 <= 24'h0;
        vin_hs_d1   <= 1'b0;
        vin_vs_d1   <= 1'b0;
        vin_de_d1   <= 1'b0;
        vin_data_d1 <= 24'h0;
        vin_hs_d2   <= 1'b0;
        vin_vs_d2   <= 1'b0;
        vin_de_d2   <= 1'b0;
        vin_data_d2 <= 24'h0;
    end else begin
        vin_hs_d0   <= VIN_HS;
        vin_vs_d0   <= VIN_VS;
        vin_de_d0   <= VIN_DE;
        vin_data_d0 <= VIN_DATA;
        vin_hs_d1   <= vin_hs_d0;
        vin_vs_d1   <= vin_vs_d0;
        vin_de_d1   <= vin_de_d0;
        vin_data_d1 <= vin_data_d0;
        vin_hs_d2   <= vin_hs_d1;
        vin_vs_d2   <= vin_vs_d1;
        vin_de_d2   <= vin_de_d1;
        vin_data_d2 <= vin_data_d1;
    end
end

endmodule

`default_nettype wire
