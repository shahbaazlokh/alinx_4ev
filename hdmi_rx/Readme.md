# ALINX 4EV HDMI Receiver Project

This project targets the ALINX 4EV board using a Zynq UltraScale+ EV device and
implements the RTL portion of an ADV7611 HDMI receiver:

- Device: `xczu4ev-sfvc784-1-i`
- Vivado: 2025.1
- Vivado project: `hw/hdmi_rx.xpr`
- RTL top: `alinx_4ev_top` (HDMI RX only; no HDMI TX datapath)
- Block design: `design_1.bd` (currently retained as a separate PS source)

## Hardware

The RTL design contains ADV7611 I²C configuration, EDID EEPROM emulation, and
the native RX video/control interfaces. The `VIN_*` native video signals are
marked for debug so an ILA can be connected manually. Generated outputs are:

The 200 MHz differential system clock is converted by a direct `MMCME4_ADV`
instance. `CLKOUT0` is nominally 148.5 MHz and is implemented as 148.57143 MHz;
`CLKOUT1` is 100 MHz.

The MMCM clock equations are:

```text
F_VCO     = F_IN × CLKFBOUT_MULT_F / DIVCLK_DIVIDE
F_CLKOUT0 = F_VCO / CLKOUT0_DIVIDE_F
F_CLKOUT1 = F_VCO / CLKOUT1_DIVIDE
```

With the current parameters:

```text
F_VCO      = 200 × 6.5 / 1    = 1300 MHz
F_CLKOUT0  = 1300 / 8.75      = 148.57143 MHz
F_CLKOUT1  = 1300 / 13        = 100 MHz
```

```text
xsa/alinx_4ev_top.xsa
hw/hdmi_rx.runs/impl_1/alinx_4ev_top.bit
```

The XSA is the exported hardware platform file.

## Top-level ports

The top-level module uses uppercase port names:

```text
SYS_CLK_P, SYS_CLK_N       Differential system clock
VIN_CLK                    ADV7611 native pixel clock
VIN_DATA[23:0]             ADV7611 native RGB video data
VIN_HS, VIN_VS, VIN_DE     Native video synchronization signals
VIN_SCL, VIN_SDA           ADV7611 configuration I2C
EDID_SCL, EDID_SDA         HDMI DDC/EDID I2C
VIN_NRESET                 ADV7611 reset control
HPD                        HDMI hot-plug detect
```

There is no HDMI TX datapath or `VOUT_*` interface. The native `VIN_*` video
signals are marked with `MARK_DEBUG` for manual ILA connection.

Pin assignments and timing constraints are defined in:

```text
hw/hdmi_rx.srcs/constrs_1/new/alinx_4ev.xdc
```

## Make targets

Run these commands from the repository root:

```bash
make clean_hw
make build_hw
```

`clean_hw` removes generated Vivado state and build products while preserving
the project sources and `hw/hdmi_rx.xpr`. `build_hw` runs Vivado in batch mode,
generates the bitstream, and exports the XSA to `xsa/`.

## Repository policy

Tracked files include the Vivado sources and project scripts. Generated Vivado state, logs, and build products are excluded through `.gitignore`.
