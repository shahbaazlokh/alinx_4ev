# HDMI Passthrough Framebuffer

HDMI passthrough framebuffer design for the ALINX 4EV board. The project contains the
Vivado block design, HDMI constraints, EDID sources, a top-level `MMCME4_ADV`
clock generator, and a standalone Vitis application.

All external top-level ports use uppercase names, and all pin, I/O-standard,
clock, delay, and bitstream constraints are consolidated in
`hw/hdmi_passthrough_framebuf.srcs/constrs_1/new/alinx_4ev.xdc`.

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

The generated bitstream is under `hw/hdmi_passthrough_framebuf.runs/impl_1/`
and the exported hardware platform is `xsa/hdmi_passthrough_framebuf.xsa`.

## Software

The bare-metal application in `sw/src/` initializes the ADV7611 HDMI receiver,
ADV7511 HDMI transmitter, output VTC, and the Xilinx video framebuffer writer
and reader. The video path is:

```text
ADV7611 -> video-to-AXI4-Stream -> v_frmbuf_wr -> PS DDR
PS DDR -> v_frmbuf_rd -> AXI4-Stream-to-video -> ADV7511
```

Both framebuffer IPs are configured for RGB, 8 bits/component, 1 pixel/clock,
and 1920x1080 progressive video. The fixed top-level MMCM supplies the video
clock, so the application does not use an AXI dynamic-clock driver. The AXI
control path crosses from the PS control clock to the video clock through
project-local AXI clock converters.

The application uses the generated low-level `xv_frmbufrd.h` and
`xv_frmbufwr.h` APIs to set the frame width, height, stride, RGB8 format, DDR
buffer address, and auto-restart before starting both cores.

Build the software after `make build_hw` has produced the XSA:

```bash
make clean_sw
XILINX_VITIS_DATA_DIR=/tmp/alinx_4ev_vitis_data make build_sw
```

Set `VITIS=/path/to/Vitis/bin/vitis` when Vitis is not in `PATH`. The generated
Vitis workspace is under `sw/vitis_workspace/` and is not a source tree.
