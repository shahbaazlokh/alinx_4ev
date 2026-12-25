# HDMI Passthrough VDMA

HDMI passthrough VDMA design for the ALINX 4EV board. The project contains the
Vivado block design, HDMI constraints, EDID sources, a top-level `MMCME4_ADV`
clock generator, and a standalone Vitis application.

All external top-level ports use uppercase names, and all pin, I/O-standard,
clock, delay, and bitstream constraints are consolidated in
`hw/hdmi_passthrough_vdma.srcs/constrs_1/new/alinx_4ev.xdc`.

The EDID EEPROM is instantiated by `alinx_4ev_top.v`, outside the block design.
Its EDID I2C pins remain top-level pins, while its `SampleClk` is driven by the
Zynq UltraScale+ PS `FCLK0` configured for 100 MHz. The synchronized reset is
provided by the block design through `eeprom_reset`.

## Build

Run from this directory with Vivado available in `PATH`:

```bash
make clean_hw
make build_hw
```

Use `VIVADO=/path/to/vivado make build_hw` to select a specific Vivado
executable, or `JOBS=8 make build_hw` to change implementation parallelism.

The generated bitstream is under `hw/hdmi_passthrough_vdma.runs/impl_1/` and
the exported hardware platform is `xsa/hdmi_passthrough_vdma.xsa`.

## Software

The bare-metal application in `sw/src/` initializes the ADV7611 HDMI receiver,
ADV7511 HDMI transmitter, output VTC, and the input/output AXI VDMA channels.
The fixed top-level MMCM supplies the video clock, so the application does not
use an AXI dynamic-clock driver.

Build the software after `make build_hw` has produced the XSA:

```bash
make clean_sw
XILINX_VITIS_DATA_DIR=/tmp/alinx_4ev_vitis_data make build_sw
```

Set `VITIS=/path/to/Vitis/bin/vitis` when Vitis is not in `PATH`. The generated
Vitis workspace is under `sw/vitis_workspace/` and is not a source tree.
