# ALINX 4EV HDMI Output PL Overlay Project

HDMI transmitter design for the ALINX 4EV board with a synthesizable PL text
overlay. The project follows the `hdmi_tx` directory and Makefile structure.

- Device: `xczu4ev-sfvc784-1-i`
- Vivado: `2025.1`
- Project: `hw/hdmi_out_pl_overlay.xpr`
- Top module: `alinx_4ev_top`
- Video mode: 1920x1080 timing with a color-bar test pattern and a red
  character overlay
- HDMI transmitter: ADV7511 parallel RGB interface

## TX datapath

```text
SYS_CLK_P/N -> IBUFDS -> mmcm_adc
                         |-- 148.57143 MHz -> color_bar -> PL overlay -> HDMI video
                         `-- 100 MHz       -> ADV7511 I2C configuration
```

The top-level RTL uses a native `MMCME4_ADV` instance named `mmcm_adc`.
The ADV7511 is configured through `i2c_config` using the register table in
`lut_adv7511.v`.

## MMCM clock calculation

The input oscillator is 200 MHz. The MMCM parameters are:

```text
DIVCLK_DIVIDE    = 1
CLKFBOUT_MULT_F  = 6.5
CLKOUT0_DIVIDE_F = 8.75
CLKOUT1_DIVIDE   = 13
```

```text
F_VCO   = F_IN × CLKFBOUT_MULT_F / DIVCLK_DIVIDE
        = 200 × 6.5 / 1 = 1300 MHz

F_VIDEO = F_VCO / CLKOUT0_DIVIDE_F
        = 1300 / 8.75 = 148.57143 MHz

F_I2C   = F_VCO / CLKOUT1_DIVIDE
        = 1300 / 13 = 100 MHz
```

`148.57143 MHz` is the legal MMCM output closest to the 148.5 MHz pixel clock
used by the 1080p timing generator.

## Overlay implementation

The top-level parameter selects the overlay implementation:

```verilog
parameter integer USE_ROM = 1
```

With `USE_ROM=1` (the default), `osd_display.v` uses `timing_gen_xy.v`, the
`osd_rom` block RAM, and `osd.coe`. With `USE_ROM=0`, the design instantiates
the lightweight `pl_overlay.v` implementation, which draws a fixed red
`ALINX 4EV` banner.

## Required Vivado sources

Add these files to the project and set `alinx_4ev_top` as the top:

```text
hw/hdmi_out_pl_overlay.srcs/sources_1/new/alinx_4ev_top.v
hw/hdmi_out_pl_overlay.srcs/sources_1/new/color_bar.v
hw/hdmi_out_pl_overlay.srcs/sources_1/new/pl_overlay.v
hw/hdmi_out_pl_overlay.srcs/sources_1/new/lut_adv7511.v
hw/hdmi_out_pl_overlay.srcs/sources_1/new/i2c_master/*.v
```

The design uses the native Xilinx primitives `IBUFDS`, `MMCME4_ADV`, and
`BUFG`; no `video_pll.xci` is required for the current clock path.

Do not instantiate the RX path or EDID logic in this HDMI-TX-only build.

## Top-level ports

```text
SYS_CLK_P, SYS_CLK_N       200 MHz differential system clock
HDMI_CLK                   Pixel clock to ADV7511
HDMI_DATA[23:0]            Parallel RGB video data
HDMI_DE                    Data enable
HDMI_HS, HDMI_VS           Horizontal and vertical sync
HDMI_SCL, HDMI_SDA         ADV7511 I2C interface
```

Pin assignments, I/O standards, pull-ups, and the 200 MHz input clock
constraint are in:

```text
hw/hdmi_out_pl_overlay.srcs/constrs_1/new/alinx_4ev.xdc
```

## Build

Run from the repository root:

```bash
make clean_hw
make build_hw
```

`clean_hw` removes generated Vivado state while preserving the project and
sources. `build_hw` runs synthesis, implementation, bitstream generation, and
exports the hardware platform.

Generated outputs:

```text
hw/hdmi_out_pl_overlay.runs/impl_1/alinx_4ev_top.bit
xsa/alinx_4ev_top.xsa
```
