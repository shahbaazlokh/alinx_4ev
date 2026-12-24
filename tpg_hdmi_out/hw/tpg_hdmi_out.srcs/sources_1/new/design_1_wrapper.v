//Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
//Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2025.1 (lin64) Build 6140274 Wed May 21 22:58:25 MDT 2025
//Date        : Wed Dec 23 21:21:13 2026
//Host        : shahbaaz-MS-7C35 running 64-bit Ubuntu 22.04.5 LTS
//Command     : generate_target design_1_wrapper.bd
//Design      : design_1_wrapper
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module design_1_wrapper
   (HDMI_VIDEO_active_video,
    HDMI_VIDEO_data,
    HDMI_VIDEO_field,
    HDMI_VIDEO_hblank,
    HDMI_VIDEO_hsync,
    HDMI_VIDEO_vblank,
    HDMI_VIDEO_vsync,
    video_clk,
    video_resetn);
  output HDMI_VIDEO_active_video;
  output [23:0]HDMI_VIDEO_data;
  output HDMI_VIDEO_field;
  output HDMI_VIDEO_hblank;
  output HDMI_VIDEO_hsync;
  output HDMI_VIDEO_vblank;
  output HDMI_VIDEO_vsync;
  input video_clk;
  input video_resetn;

  wire HDMI_VIDEO_active_video;
  wire [23:0]HDMI_VIDEO_data;
  wire HDMI_VIDEO_field;
  wire HDMI_VIDEO_hblank;
  wire HDMI_VIDEO_hsync;
  wire HDMI_VIDEO_vblank;
  wire HDMI_VIDEO_vsync;
  wire video_clk;
  wire video_resetn;

  design_1 design_1_i
       (.HDMI_VIDEO_active_video(HDMI_VIDEO_active_video),
        .HDMI_VIDEO_data(HDMI_VIDEO_data),
        .HDMI_VIDEO_field(HDMI_VIDEO_field),
        .HDMI_VIDEO_hblank(HDMI_VIDEO_hblank),
        .HDMI_VIDEO_hsync(HDMI_VIDEO_hsync),
        .HDMI_VIDEO_vblank(HDMI_VIDEO_vblank),
        .HDMI_VIDEO_vsync(HDMI_VIDEO_vsync),
        .video_clk(video_clk),
        .video_resetn(video_resetn));
endmodule
