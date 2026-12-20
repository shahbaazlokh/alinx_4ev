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

// ALINX 4EV HDMI receiver top level.
// Native ADV7611 video signals are marked for manual ILA connection.
module alinx_4ev_top(
    input wire SYS_CLK_P,
    input wire SYS_CLK_N,
    // ADV7611 native video input.
    input wire VIN_CLK,
    input wire VIN_HS,
    input wire VIN_VS,
    input wire VIN_DE,
    input wire [23:0] VIN_DATA,
    // ADV7611 configuration I2C bus.
    inout wire VIN_SCL,
    inout wire VIN_SDA,
    // HDMI DDC/EDID bus.
    inout wire EDID_SCL,
    inout wire EDID_SDA,
    // Receiver control signals.
    output wire VIN_NRESET,
    output wire HPD
);
wire [9:0] adv7611_lut_index;
wire [31:0] adv7611_lut_data;
wire edid_scl_i;
wire edid_scl_o;
wire edid_scl_t;
wire edid_sda_i;
wire edid_sda_o;
wire edid_sda_t;
wire clk_100m;
wire locked;
wire clk_100m_mmcm;
(* MARK_DEBUG = "true", KEEP = "true" *) wire clk_148_5m;
wire clk_148_5m_mmcm;
wire clk_sys_in;
wire clk_fb;
wire clk_fb_unused;
wire clk_out0b_unused;
wire clk_out1b_unused;
wire clk_out2_unused;
wire clk_out2b_unused;
wire clk_out3_unused;
wire clk_out3b_unused;
wire clk_out4_unused;
wire clk_out5_unused;
wire clk_out6_unused;
wire clk_in_stopped_unused;
wire clk_fb_stopped_unused;
wire [15:0] dr_do_unused;
wire dr_drdy_unused;
wire ps_done_unused;

// Legacy Clocking Wizard instance, replaced by the direct MMCM below.
// sys_pll sys_pll_i(
//     .clk_in1_p(SYS_CLK_P),
//     .clk_in1_n(SYS_CLK_N),
//     .clk_out1(),
//     .clk_out2(clk_100m),
//     .locked(locked)
// );
// CLKOUT0 is nominally 148.5 MHz; the legal MMCM setting is 148.57143 MHz.
// CLKOUT1 is 100 MHz.
// Formula: F_VCO = F_IN * CLKFBOUT_MULT_F / DIVCLK_DIVIDE.
//          F_CLKOUT0 = F_VCO / CLKOUT0_DIVIDE_F.
//          F_CLKOUT1 = F_VCO / CLKOUT1_DIVIDE.
// Values:  F_VCO = 200 * 6.5 / 1 = 1300 MHz.
//          F_CLKOUT0 = 1300 / 8.75 = 148.57143 MHz.
//          F_CLKOUT1 = 1300 / 13 = 100 MHz.
IBUFDS sys_clk_ibufds(
    .I(SYS_CLK_P),
    .IB(SYS_CLK_N),
    .O(clk_sys_in)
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
) mmcme4_adv_i(
    .CLKFBOUT(clk_fb),
    .CLKFBOUTB(clk_fb_unused),
    .CLKOUT0(clk_148_5m_mmcm),
    .CLKOUT0B(clk_out0b_unused),
    .CLKOUT1(clk_100m_mmcm),
    .CLKOUT1B(clk_out1b_unused),
    .CLKOUT2(clk_out2_unused),
    .CLKOUT2B(clk_out2b_unused),
    .CLKOUT3(clk_out3_unused),
    .CLKOUT3B(clk_out3b_unused),
    .CLKOUT4(clk_out4_unused),
    .CLKOUT5(clk_out5_unused),
    .CLKOUT6(clk_out6_unused),
    .CLKFBIN(clk_fb),
    .CLKIN1(clk_sys_in),
    .CLKIN2(1'b0),
    .CLKINSEL(1'b1),
    .DADDR(7'h00),
    .DCLK(1'b0),
    .DEN(1'b0),
    .DI(16'h0000),
    .DO(dr_do_unused),
    .DRDY(dr_drdy_unused),
    .DWE(1'b0),
    .CDDCDONE(),
    .CDDCREQ(1'b0),
    .PSCLK(1'b0),
    .PSEN(1'b0),
    .PSINCDEC(1'b0),
    .PSDONE(ps_done_unused),
    .LOCKED(locked),
    .CLKINSTOPPED(clk_in_stopped_unused),
    .CLKFBSTOPPED(clk_fb_stopped_unused),
    .PWRDWN(1'b0),
    .RST(1'b0)
);
BUFG clk_148_5m_buf(
    .I(clk_148_5m_mmcm),
    .O(clk_148_5m)
);
BUFG clk_100m_buf(
    .I(clk_100m_mmcm),
    .O(clk_100m)
);
assign VIN_NRESET = locked;

// Configure the ADV7611 through its I2C control interface.
i2c_config i2c_config_m0(
    .rst(~locked),
    .clk(clk_100m),
    .clk_div_cnt(16'd499),
    .i2c_addr_2byte(1'b0),
    .lut_index(adv7611_lut_index),
    .lut_dev_addr(adv7611_lut_data[31:24]),
    .lut_reg_addr(adv7611_lut_data[23:8]),
    .lut_reg_data(adv7611_lut_data[7:0]),
    .error(),
    .done(),
    .i2c_scl(VIN_SCL),
    .i2c_sda(VIN_SDA)
);
lut_adv7611 lut_adv7611_m0(
    .lut_index(adv7611_lut_index),
    .lut_data(adv7611_lut_data)
);

// Emulate the HDMI EDID EEPROM on the DDC bus.
EEPROM_8b #(
    .kSampleClkFreqInMHz(100),
    .kInitFileName("1080_edid.txt")
) EEPROM_8b_m0(
    .SampleClk(clk_100m),
    .sRst(1'b0),
    .aSDA_I(edid_sda_i),
    .aSDA_O(edid_sda_o),
    .aSDA_T(edid_sda_t),
    .aSCL_I(edid_scl_i),
    .aSCL_O(edid_scl_o),
    .aSCL_T(edid_scl_t)
);
IOBUF scl_iobuf(
    .I(edid_scl_o),
    .IO(EDID_SCL),
    .O(edid_scl_i),
    .T(edid_scl_t)
);
IOBUF sda_iobuf(
    .I(edid_sda_o),
    .IO(EDID_SDA),
    .O(edid_sda_i),
    .T(edid_sda_t)
);

// Assert hot-plug detect for the HDMI source.
assign HPD = 1'b1;

design_1_wrapper design_1_wrapper_inst();

native_vid_rx_ila native_vid_rx_ila_inst (
	.clk(VIN_CLK), // input wire clk
	.probe0(VIN_HS), // input wire [0:0]  probe0  
	.probe1(VIN_VS), // input wire [0:0]  probe1 
	.probe2(VIN_DE), // input wire [0:0]  probe2 
	.probe3(VIN_DATA) // input wire [23:0]  probe3
);
endmodule

`default_nettype wire
