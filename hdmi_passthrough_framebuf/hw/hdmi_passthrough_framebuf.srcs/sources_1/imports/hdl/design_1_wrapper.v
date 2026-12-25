//Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
//Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2025.1 (lin64) Build 6140274 Wed May 21 22:58:25 MDT 2025
//Date        : Fri Dec 25 21:17:20 2026
//Host        : shahbaaz-MS-7C35 running 64-bit Ubuntu 22.04.5 LTS
//Command     : generate_target design_1_wrapper.bd
//Design      : design_1_wrapper
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module design_1_wrapper
   (eeprom_clk,
    eeprom_reset,
    hdmi_in_clk,
    hdmi_in_data,
    hdmi_in_de,
    hdmi_in_hs,
    hdmi_in_i2c_scl_io,
    hdmi_in_i2c_sda_io,
    hdmi_in_vs,
    hdmi_out_data,
    hdmi_out_de,
    hdmi_out_hs,
    hdmi_out_i2c_scl_io,
    hdmi_out_i2c_sda_io,
    hdmi_out_vs,
    hdmi_rstn_tri_o,
    hpd,
    video_clk);
  output eeprom_clk;
  output [0:0]eeprom_reset;
  input hdmi_in_clk;
  input [23:0]hdmi_in_data;
  input hdmi_in_de;
  input hdmi_in_hs;
  inout hdmi_in_i2c_scl_io;
  inout hdmi_in_i2c_sda_io;
  input hdmi_in_vs;
  output [23:0]hdmi_out_data;
  output hdmi_out_de;
  output hdmi_out_hs;
  inout hdmi_out_i2c_scl_io;
  inout hdmi_out_i2c_sda_io;
  output hdmi_out_vs;
  output [0:0]hdmi_rstn_tri_o;
  output [0:0]hpd;
  input video_clk;

  wire eeprom_clk;
  wire [0:0]eeprom_reset;
  wire hdmi_in_clk;
  wire [23:0]hdmi_in_data;
  wire hdmi_in_de;
  wire hdmi_in_hs;
  wire hdmi_in_i2c_scl_i;
  wire hdmi_in_i2c_scl_io;
  wire hdmi_in_i2c_scl_o;
  wire hdmi_in_i2c_scl_t;
  wire hdmi_in_i2c_sda_i;
  wire hdmi_in_i2c_sda_io;
  wire hdmi_in_i2c_sda_o;
  wire hdmi_in_i2c_sda_t;
  wire hdmi_in_vs;
  wire [23:0]hdmi_out_data;
  wire hdmi_out_de;
  wire hdmi_out_hs;
  wire hdmi_out_i2c_scl_i;
  wire hdmi_out_i2c_scl_io;
  wire hdmi_out_i2c_scl_o;
  wire hdmi_out_i2c_scl_t;
  wire hdmi_out_i2c_sda_i;
  wire hdmi_out_i2c_sda_io;
  wire hdmi_out_i2c_sda_o;
  wire hdmi_out_i2c_sda_t;
  wire hdmi_out_vs;
  wire [0:0]hdmi_rstn_tri_o;
  wire [0:0]hpd;
  wire video_clk;

  design_1 design_1_i
       (.eeprom_clk(eeprom_clk),
        .eeprom_reset(eeprom_reset),
        .hdmi_in_clk(hdmi_in_clk),
        .hdmi_in_data(hdmi_in_data),
        .hdmi_in_de(hdmi_in_de),
        .hdmi_in_hs(hdmi_in_hs),
        .hdmi_in_i2c_scl_i(hdmi_in_i2c_scl_i),
        .hdmi_in_i2c_scl_o(hdmi_in_i2c_scl_o),
        .hdmi_in_i2c_scl_t(hdmi_in_i2c_scl_t),
        .hdmi_in_i2c_sda_i(hdmi_in_i2c_sda_i),
        .hdmi_in_i2c_sda_o(hdmi_in_i2c_sda_o),
        .hdmi_in_i2c_sda_t(hdmi_in_i2c_sda_t),
        .hdmi_in_vs(hdmi_in_vs),
        .hdmi_out_data(hdmi_out_data),
        .hdmi_out_de(hdmi_out_de),
        .hdmi_out_hs(hdmi_out_hs),
        .hdmi_out_i2c_scl_i(hdmi_out_i2c_scl_i),
        .hdmi_out_i2c_scl_o(hdmi_out_i2c_scl_o),
        .hdmi_out_i2c_scl_t(hdmi_out_i2c_scl_t),
        .hdmi_out_i2c_sda_i(hdmi_out_i2c_sda_i),
        .hdmi_out_i2c_sda_o(hdmi_out_i2c_sda_o),
        .hdmi_out_i2c_sda_t(hdmi_out_i2c_sda_t),
        .hdmi_out_vs(hdmi_out_vs),
        .hdmi_rstn_tri_o(hdmi_rstn_tri_o),
        .hpd(hpd),
        .video_clk(video_clk));
  IOBUF hdmi_in_i2c_scl_iobuf
       (.I(hdmi_in_i2c_scl_o),
        .IO(hdmi_in_i2c_scl_io),
        .O(hdmi_in_i2c_scl_i),
        .T(hdmi_in_i2c_scl_t));
  IOBUF hdmi_in_i2c_sda_iobuf
       (.I(hdmi_in_i2c_sda_o),
        .IO(hdmi_in_i2c_sda_io),
        .O(hdmi_in_i2c_sda_i),
        .T(hdmi_in_i2c_sda_t));
  IOBUF hdmi_out_i2c_scl_iobuf
       (.I(hdmi_out_i2c_scl_o),
        .IO(hdmi_out_i2c_scl_io),
        .O(hdmi_out_i2c_scl_i),
        .T(hdmi_out_i2c_scl_t));
  IOBUF hdmi_out_i2c_sda_iobuf
       (.I(hdmi_out_i2c_sda_o),
        .IO(hdmi_out_i2c_sda_io),
        .O(hdmi_out_i2c_sda_i),
        .T(hdmi_out_i2c_sda_t));
endmodule
