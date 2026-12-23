# ALINX 4EV HDMI Passthrough Project

This project combines the existing `hdmi_rx` and `hdmi_tx` designs into a
single HDMI passthrough pipeline for the ALINX 4EV board.

- Device: `xczu4ev-sfvc784-1-i`
- Vivado: `2025.1`
- Project: `hw/hdmi_passthourgh_pl.xpr`
- Top module: `alinx_4ev_top`

## Datapath

```text
ADV7611 VIN_CLK/DATA/HS/VS/DE
              |
              +---- direct native-video passthrough ----+
                                                       |
                                             ADV7511 HDMI output
```

The ADV7611 input video bus is connected directly to the ADV7511 parallel
input. The system clock drives `mmcm_adc`, which generates 148.57143 MHz and
100 MHz clocks. The 100 MHz clock configures both devices over their separate
I2C buses and clocks the EDID EEPROM.

No color-bar generator, RX ILA, Zynq PS block design, or `video_pll.xci` is
required in this passthrough project.

## MMCM clock calculation

```text
F_VCO   = F_IN × CLKFBOUT_MULT_F / DIVCLK_DIVIDE
        = 200 × 6.5 / 1 = 1300 MHz

F_VIDEO = F_VCO / CLKOUT0_DIVIDE_F
        = 1300 / 8.75 = 148.57143 MHz

F_I2C   = F_VCO / CLKOUT1_DIVIDE
        = 1300 / 13 = 100 MHz
```

## Top-level ports

```text
SYS_CLK_P, SYS_CLK_N       200 MHz differential system clock
VIN_CLK                    ADV7611 native pixel clock
VIN_DATA[23:0]             ADV7611 RGB video input
VIN_HS, VIN_VS, VIN_DE     ADV7611 video control input
VIN_SCL, VIN_SDA           ADV7611 configuration I2C
EDID_SCL, EDID_SDA         HDMI source DDC/EDID bus
VIN_NRESET                 ADV7611 reset output
HPD                        HDMI source hot-plug detect output
HDMI_CLK                   ADV7511 pixel clock
HDMI_DATA[23:0]            ADV7511 RGB video output
HDMI_HS, HDMI_VS, HDMI_DE  ADV7511 video control output
HDMI_SCL, HDMI_SDA         ADV7511 configuration I2C
```

Pin assignments and timing constraints are in:

```text
hw/hdmi_passthourgh_pl.srcs/constrs_1/new/alinx_4ev.xdc
```

## Build

From this project directory:

```bash
make clean_hw
make build_hw
```

`make build_hw` opens the maintained Vivado project, runs synthesis and
implementation, generates the bitstream, and exports the XSA.

Generated outputs:

```text
hw/hdmi_passthourgh_pl.runs/impl_1/alinx_4ev_top.bit
xsa/alinx_4ev_passthrough.xsa
```
