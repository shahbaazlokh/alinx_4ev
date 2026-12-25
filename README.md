# ALINX 4EV FPGA Projects

Vivado RTL projects for the ALINX 4EV board, based on the Zynq UltraScale+
EV device `xczu4ev-sfvc784-1-i`. The designs target Vivado 2025.1 and use the
board's 200 MHz differential system clock, HDMI interfaces, and ADV7511/
ADV7611 video devices.

## Projects

Each project is self-contained and has its own `Makefile`, Vivado project under
`hw/`, automation scripts under `scripts/`, and project-specific `Readme.md`.

| Project                                        | Purpose                                     | Main hardware path / behavior                                                                                                                              |
| ---------------------------------------------- | ------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [`hdmi_rx`](hdmi_rx/)                         | HDMI input and receiver bring-up            | ADV7611 configuration, EDID support, and native `VIN_*` video output.                                                                                    |
| [`hdmi_tx`](hdmi_tx/)                         | HDMI output reference design                | 1080p color-bar generator driving the ADV7511 parallel RGB input.                                                                                          |
| [`hdmi_passthourgh_pl`](hdmi_passthourgh_pl/) | HDMI repeater/pass-through                  | Direct ADV7611 native video to ADV7511 output, with I²C configuration for both devices. The directory spelling is retained for compatibility.             |
| [`hdmi_out_pl_overlay`](hdmi_out_pl_overlay/) | HDMI output with programmable logic overlay | ADV7511 output with a 1080p color bar and selectable overlay: ROM/COE-backed `osd_display` by default, or lightweight `pl_overlay` when `USE_ROM=0`. |
| [`ps_hello`](ps_hello/)                       | Zynq UltraScale+ PS base design             | Minimal `design_1.bd` containing the configured Zynq UltraScale+ processing system.                                                                      |
| [`tpg_hdmi_out`](tpg_hdmi_out/)               | Zynq UltraScale+ HDMI TPG output            | Vitis-controlled V_TPG/VTC/AXI4S video pipeline generating 1080p RGB color bars for the ADV7511 transmitter.                                             |
| [`hdmi_tx_vdma`](hdmi_tx_vdma/)               | HDMI output with PS DDR-backed VDMA         | AXI VDMA read path from three PS DDR frame buffers through AXI4-Stream video, VTC, fixed MMCME4_ADV video clock, and ADV7511 parallel HDMI output.       |

All projects target the same `xczu4ev-sfvc784-1-i` device and use the board's
200 MHz differential clock. HDMI projects use the ADV7511 transmitter and/or
ADV7611 receiver as described above.

The projects are independent. Build the project that matches the required
hardware path; there is no repository-wide Vivado project or top-level build
Makefile.

## Board documentation and Vivado board definition

The repository includes the English board manual [Development_board_user_guilde.md](Development_board_user_guilde.md),
the consolidated PL constraints [alinx_4ev_master.xdc](alinx_4ev_master.xdc),
and a Vivado board repository under [`board_files/alinx_4ev`](board_files/alinx_4ev/).
The manual covers the FMC, PCIe, SFP, MIPI, CAN, RS-485, PL/PS DDR, M.2,
DisplayPort, USB 3.0, Ethernet, UART, QSPI, eMMC, SD, LEDs, keys, and board
connectors documented for the AXU5EV-P-compatible pinout.

The board part is:

```text
alinx.com:alinx_4ev:part0:1.0
```

It targets `xczu4ev-sfvc784-1-i`, contains 245 PL pin mappings, and includes a
Zynq UltraScale+ PS preset converted from
[`tpg_hdmi_out/scripts/alinx_4ev_ps_config_default.tcl`](tpg_hdmi_out/scripts/alinx_4ev_ps_config_default.tcl).
The preset includes PS DDR, MIO, clocks, PCIe, DisplayPort, USB, Ethernet,
QSPI, eMMC, SD, CAN, I2C, and UART settings.

### Install the board repository

In Vivado 2025.1, open **Tools > Settings > Vivado > Board Repositories** and
add the repository's `board_files` directory:

```text
/media/shahbaaz/xpg_s70_nvme/my_github/alinx_4ev/board_files
```

Alternatively, use the Tcl console:

```tcl
set repo [file normalize "/absolute/path/to/alinx_4ev/board_files"]
set_param board.repoPaths [list $repo]
get_board_parts *alinx_4ev*
```

For a new project, select **ALINX 4EV Development Board**. For an existing
project, associate the board before creating or configuring the PS IP:

```tcl
set_property board_part_repo_paths [list $repo] [current_project]
set_property board_part alinx.com:alinx_4ev:part0:1.0 [current_project]
```

When customizing `zynq_ultra_ps_e`, use **Apply Board Preset** to apply the
ALINX 4EV PS settings. Keep the project-specific XDC files: the board
definition does not replace package-pin, I/O-standard, timing, PL DDR4, GT, or
transceiver constraints, nor does it create and connect a complete PS block
design by itself.

Validate the board package with:

```bash
vivado -mode batch -source scripts/validate_alinx_4ev_board.tcl
```

The detailed board-repository instructions are in
[`board_files/alinx_4ev/README.md`](board_files/alinx_4ev/README.md).

## Requirements

- ALINX 4EV board (`xczu4ev-sfvc784-1-i`)
- AMD/Xilinx Vivado 2025.1
- AMD/Xilinx Vitis 2025.1 for `tpg_hdmi_out` and `hdmi_tx_vdma`
- GNU Make and Bash
- A valid Vivado license and sufficient disk space for synthesis and
  implementation output

The project Makefiles resolve `vivado` and `vitis` from `PATH`, so no
machine-specific installation path is stored in the repository. Override the
executables when necessary with `VIVADO=/path/to/vivado` or
`VITIS=/path/to/Vitis/bin/vitis`.

## Build a Project

Run commands from the selected project directory, not from the repository root:

```bash
cd hdmi_tx                 # choose one project directory
make                      # Build the project (hardware, then software where supported)
make help                 # Show targets for this project
make clean                # Remove generated project state
make clean_hw             # Remove generated Vivado state and XSA
make build_hw             # Run implementation, generate the bitstream, export XSA
make open_hw              # Open the project in Vivado GUI mode
```

Use `JOBS=8 make build_hw` to change Vivado's implementation parallelism.
Build outputs include a bitstream under `hw/*runs/impl_1/` and, for projects
that export one, an XSA under `xsa/`. Consult the project README for exact
output names, top-level ports, clocking, and hardware behavior. For example,
the overlay project exports `xsa/alinx_4ev_top.xsa` and generates its bitstream
under `hw/hdmi_out_pl_overlay.runs/impl_1/`.

The `tpg_hdmi_out` project has an additional software flow:

```bash
cd tpg_hdmi_out
make build_sw                # build the bare-metal TPG/VTC application
make clean_sw                # remove generated Vitis workspace content
make open_vitis_workspace    # open sw/vitis_workspace in Vitis
```

The same software targets are available in `hdmi_tx_vdma`. Both projects use
their project-local `sw/scripts/build_vitis.sh`, which invokes `vitis` from
`PATH` by default or the executable supplied through `VITIS`:

```bash
VITIS=/path/to/Vitis/bin/vitis make build_sw
```

Its maintained application source is [`tpg_hdmi_out/sw/src/`](tpg_hdmi_out/sw/src/);
the generated workspace is intentionally ignored by Git. The resulting ELF is
`tpg_hdmi_out/sw/vitis_workspace/hello_world/build/hello_world.elf`. See the
[TPG project README](tpg_hdmi_out/Readme.md) and
[software README](tpg_hdmi_out/sw/README.md) for the complete flow.

The `hdmi_tx_vdma` project has a separate PS DDR-backed HDMI TX application:

```bash
cd hdmi_tx_vdma
make clean_hw clean_sw
make build_hw
make build_sw
```

The application configures the ADV7511 over PS I²C, programs the VTC for
1920×1080 progressive timing, creates RGB color bars in three PS DDR frame
buffers, and starts the AXI VDMA MM2S channel. The video clock is generated by
the top-level `MMCME4_ADV` at 148.571 MHz; no AXI dynamic-clock IP or driver is
used. The ELF is written to
`hdmi_tx_vdma/sw/vitis_workspace/hdmi_vdma/build/hdmi_vdma.elf`.

The generated Vivado and Vitis artifacts are intentionally excluded from Git.
Use `make clean_hw clean_sw` before preparing a source-only commit. Detailed
hardware and software instructions are available in the
[HDMI TX VDMA README](hdmi_tx_vdma/Readme.md) and
[software README](hdmi_tx_vdma/sw/README.md).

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
