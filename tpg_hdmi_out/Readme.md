# ALINX 4EV HDMI TPG Output Project

This project generates a 1080p HDMI output using Xilinx video IP in a Vivado
block design.

- Device: `xczu4ev-sfvc784-1-i`
- Vivado: `2025.1`
- Project: `hw/tpg_hdmi_out.xpr`
- RTL top: `alinx_4ev_top`
- HDMI transmitter: ADV7511 parallel RGB interface

## Video pipeline

```text
V_TPG (RGB, 8 bits/component, 1 pixel/clock)
    -> AXI4-Stream Video
    -> V_AXI4S_VID_OUT (1 pixel/clock)
    -> ADV7511 HDMI output

V_TC generator mode -> V_AXI4S_VID_OUT timing input
```

The `V_TPG` output is configured for RGB with 8 bits per component, 3 video
components, and one sample/pixel per clock. `V_AXI4S_VID_OUT` is configured for
one pixel per clock and 8-bit native component width. The Video Timing
Controller is configured for 1080p generator mode. Vivado 2025.1 exposes the
VTC `VID_PPC` setting as 4 or 8 for this device/IP version; the stream and
video-output path remain explicitly configured for 1 PPC.

## Zynq UltraScale+ control path

The block design also contains the Zynq UltraScale+ MPSoC configured with
`scripts/alinx_4ev_ps_config_default.tcl`. PS `pl_clk0` is configured for
100 MHz and drives the AXI-Lite control domain. The PS master reaches both
video IP blocks through `smartconnect_0`:

```text
Zynq MPSoC M_AXI_HPM0_LPD (100 MHz)
    -> SmartConnect
       -> V_TC control interface
       -> AXI clock converter -> V_TPG control interface
```

The AXI clock converter crosses from the PS 100 MHz domain to the TPG video
clock domain, because the TPG control port shares its `ap_clk` with the
148.57143 MHz video pipeline. The assigned control ranges are:

```text
V_TPG CTRL: 0x8000_0000 - 0x8000_FFFF
V_TC CTRL:  0x8001_0000 - 0x8001_FFFF
```

The block design is stored at:

```text
hw/tpg_hdmi_out.srcs/sources_1/bd/design_1/design_1.bd
```

## Clocking and HDMI control

The top-level RTL converts the board's 200 MHz differential clock to:

- `148.57143 MHz` video clock for the 1080p pipeline
- `100 MHz` I²C clock for ADV7511 configuration

ADV7511 register initialization is provided by `lut_adv7511.v` and the shared
I²C master sources under `hw/tpg_hdmi_out.srcs/sources_1/new/i2c_master/`.

## Build

Run from this project directory:

```bash
make                         # clean HW/SW, build HW, then build SW
make clean_hw
make build_hw
make open_hw
make clean_sw
make build_sw
make open_vitis_workspace
```

Generated outputs are:

```text
hw/tpg_hdmi_out.runs/impl_1/alinx_4ev_top.bit
xsa/alinx_4ev_top.xsa
```

`clean_sw` removes generated Vitis workspace content while preserving
`sw/vitis_workspace/.gitkeep`. `build_sw` recreates the platform and application
from the XSA and builds the bare-metal ELF. Use
`make build_sw REBUILD_PLATFORM=1` to force a full platform rebuild.
`open_vitis_workspace` launches Vitis with `sw/vitis_workspace` as its workspace.
Set `VITIS=/path/to/Vitis/bin/vitis` when using a different Vitis installation.

## Bare-metal TPG/VTC application

The maintained Vitis application source is in [`sw/src/`](sw/src/). After
building the hardware XSA, build the application with:

```bash
cd sw
./scripts/build_vitis.sh
```

The script uses the Vitis Unified API flow recorded in
`sw/vitis_workspace/_ide/workspace_journal*.py`, keeps generated workspace
content under `sw/vitis_workspace/`, and copies the maintained source into the
generated application before building. The resulting ELF is:

```text
sw/vitis_workspace/hello_world/build/hello_world.elf
```

The workspace is ignored by Git; edit `sw/src/helloworld.c`, not the generated
copy under `sw/vitis_workspace/hello_world/src/`.
