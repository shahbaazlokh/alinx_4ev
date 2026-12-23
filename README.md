# ALINX 4EV FPGA Projects

Vivado RTL projects for the ALINX 4EV board, based on the Zynq UltraScale+
EV device `xczu4ev-sfvc784-1-i`. The designs target Vivado 2025.1 and use the
board's 200 MHz differential system clock, HDMI interfaces, and ADV7511/
ADV7611 video devices.

## Projects

Each project is self-contained and has its own `Makefile`, Vivado project under
`hw/`, automation scripts under `scripts/`, and project-specific `Readme.md`.

| Project | Purpose | Main hardware path / behavior |
| --- | --- | --- |
| [`hdmi_rx`](hdmi_rx/) | HDMI input and receiver bring-up | ADV7611 configuration, EDID support, and native `VIN_*` video output. |
| [`hdmi_tx`](hdmi_tx/) | HDMI output reference design | 1080p color-bar generator driving the ADV7511 parallel RGB input. |
| [`hdmi_passthourgh_pl`](hdmi_passthourgh_pl/) | HDMI repeater/pass-through | Direct ADV7611 native video to ADV7511 output, with I²C configuration for both devices. The directory spelling is retained for compatibility. |
| [`hdmi_out_pl_overlay`](hdmi_out_pl_overlay/) | HDMI output with programmable logic overlay | ADV7511 output with a 1080p color bar and selectable overlay: ROM/COE-backed `osd_display` by default, or lightweight `pl_overlay` when `USE_ROM=0`. |
| [`ps_hello`](ps_hello/) | Zynq UltraScale+ PS base design | Minimal `design_1.bd` containing the configured Zynq UltraScale+ processing system. |

All projects target the same `xczu4ev-sfvc784-1-i` device and use the board's
200 MHz differential clock. HDMI projects use the ADV7511 transmitter and/or
ADV7611 receiver as described above.

## Requirements

- ALINX 4EV board (`xczu4ev-sfvc784-1-i`)
- AMD/Xilinx Vivado 2025.1
- GNU Make and Bash
- A valid Vivado license and sufficient disk space for synthesis and
  implementation output

The Makefiles default to a local Vivado installation path. Override it when
necessary with `VIVADO=/path/to/vivado`.

## Build a Project

Run commands from the selected project directory, not from the repository root:

```bash
cd hdmi_out_pl_overlay
make clean_hw       # Remove generated Vivado state
make build_hw       # Run implementation, generate the bitstream, export XSA
make open_hw        # Open the project in Vivado GUI mode
```

Use `JOBS=8 make build_hw` to change Vivado's implementation parallelism.
Build outputs include a bitstream under `hw/*runs/impl_1/` and, for projects
that export one, an XSA under `xsa/`. Consult the project README for exact
output names, top-level ports, clocking, and hardware behavior. For example,
the overlay project exports `xsa/alinx_4ev_top.xsa` and generates its bitstream
under `hw/hdmi_out_pl_overlay.runs/impl_1/`.

## Verification and Contributions

There is no repository-wide automated simulation or test suite. A successful
batch Vivado build, review of timing/resource reports, and board-level testing
are the expected checks for hardware changes. Keep RTL, constraints, Tcl
scripts, and generated-project assumptions synchronized; update the relevant
project README when interfaces or build behavior changes.

Do not commit Vivado caches, run directories, logs, or generated exports. Use
short imperative commit subjects such as `add hdmi_tx`. Pull requests should
identify the affected project, state the Vivado version and build command, and
include hardware, waveform, or timing evidence when behavior changes.
