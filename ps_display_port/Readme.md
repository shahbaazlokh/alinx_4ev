# ALINX 4EV PS DisplayPort

This Vivado 2025.1 project targets `xczu4ev-sfvc784-1-i`. It uses the
repository's 4EV processing system configuration and the DisplayPort wiring
from the ALINX `07_ps_dp/vitis/design_1_wrapper.xsa` reference. The project
builds independently of the reference directory.

## Build

Run from `ps_display_port/` with Vivado 2025.1 on PATH.

```bash
make build_hw
make open_hw
```

Use `JOBS=8 make build_hw` to change parallelism or
`make VIVADO=/path/to/vivado build_hw` to select a Vivado executable.
`make clean_hw` removes generated outputs while preserving the project and
block design.

| Artifact | Path |
| --- | --- |
| Vivado project | `hw/ps_display_port.xpr` |
| Block design | `hw/ps_display_port.srcs/sources_1/bd/design_1/design_1.bd` |
| Bitstream | `hw/ps_display_port.runs/impl_1/design_1_wrapper.bit` |
| Vitis hardware platform with bitstream | `xsa/ps_display_port.xsa` |

## Display path

The PS DPDMA reads a graphics framebuffer from PS DDR. The PS AV buffer
feeds the DisplayPort transmitter. All display signals use dedicated PS
connections, so the top-level wrapper has no PL video ports or pin XDC.

| PS setting | Value |
| --- | --- |
| DisplayPort lane 0 | GT lane 3 |
| DisplayPort lane 1 | GT lane 2 |
| Reference clock | Ref Clk2, 27 MHz |
| AUX and hot plug | MIO 27–30 |

The reference enables the PS HPM0 LPD master with its clock connected to
PL_CLK0. There are no PL peripherals on this interface, so Vivado can
report an incomplete address path (BD 41-2670). DPDMA accesses PS DDR
internally.

## Standalone application

With Vitis 2025.1 on PATH, use the project-local hardware export to build
the 64-bit standalone platform and application for `psu_cortexa53_0`.

```bash
make build_sw
make open_vitis_workspace
```

Running `make` builds hardware and software in sequence. After replacing
the XSA, run `make clean_sw build_sw` to recreate the platform.
For a machine with limited space under HOME, use
`XILINX_VITIS_DATA_DIR=/tmp/alinx_4ev_vitis_data make build_sw`.

Edit the C sources in [sw/src](sw/src/). The [build scripts](sw/scripts/)
import those files into the generated workspace on every software build.
The executable is `sw/vitis_workspace/ps_display_port/build/ps_display_port.elf`.

The application adapts the AMD Vitis 2025.1 DPDMA driver example
(`dpdma_v1_6/examples`) for the opaque red and green graphics frame in
`07_ps_dp/vitis/auto_create_vitis/src/xdpdma_video_example`. DPDMA reads
a 256-byte-aligned RGBA8888 framebuffer from DDR with a 7680-byte stride.
The application probes the display at startup and handles hot-plug requests
in the main loop.

## Board check

1. Connect a DisplayPort monitor supporting 1920×1080 at 60 Hz and open
   the board UART at 115200 baud, 8N1.
2. In Vitis, initialize the PS and DDR using the generated platform and
   run `ps_display_port.elf` on Cortex-A53 core 0.
3. Check the UART for the application banner and `Training succeeded`.
   Verify a red upper half and green lower half at 1080p60.
4. Disconnect and reconnect the display to test link retraining.
