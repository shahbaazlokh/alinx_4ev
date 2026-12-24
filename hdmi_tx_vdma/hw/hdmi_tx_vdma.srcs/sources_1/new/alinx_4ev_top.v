`timescale 1ns / 1ps
`default_nettype none

// ALINX 4EV HDMI TX VDMA top level.
// The 200 MHz board clock is converted to the 148.57143 MHz video clock used
// by the VTC and AXI4-Stream-to-video output in the block design.
module alinx_4ev_top(
    input  wire        SYS_CLK_P,
    input  wire        SYS_CLK_N,
    output wire        hdmi_out_clk,
    output wire [23:0] hdmi_out_data,
    output wire        hdmi_out_de,
    output wire        hdmi_out_hs,
    output wire        hdmi_out_vs,
    inout  wire        hdmi_out_i2c_scl_io,
    inout  wire        hdmi_out_i2c_sda_io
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

assign hdmi_out_clk = video_clk;

design_1_wrapper design_1_wrapper_inst (
    .video_clk            (video_clk),
    .hdmi_out_data        (hdmi_out_data),
    .hdmi_out_de          (hdmi_out_de),
    .hdmi_out_hs          (hdmi_out_hs),
    .hdmi_out_i2c_scl_io  (hdmi_out_i2c_scl_io),
    .hdmi_out_i2c_sda_io  (hdmi_out_i2c_sda_io),
    .hdmi_out_vs          (hdmi_out_vs)
);

endmodule

`default_nettype wire
