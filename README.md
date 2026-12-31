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
| [`ps_display_port`](ps_display_port/)         | PS DisplayPort output                       | Standalone Cortex-A53 app drives a 1080p60 red and green test pattern through PS DPDMA and dual-lane DisplayPort. |
| [`dp_tpg_gfx`](dp_tpg_gfx/) | 4K30 test pattern to PS DisplayPort | [Tested on the ALINX 4EV](dp_tpg_gfx/Readme.md#hardware-validation). AXI VDMA writes the 2 PPC test pattern to PS DDR. DPDMA displays the RGBA8888 frame over two HBR2 lanes at 3840×2160p30. |
| [`hdmi_in_to_dp_out`](hdmi_in_to_dp_out/) | HDMI input to PS DisplayPort | ADV7611 input through AXI VDMA and DDR to the PS live video interface at 1080p60, with a standalone Cortex-A53 app. |
| [`hdmi_in_to_dp_out_4k`](hdmi_in_to_dp_out_4k/) | FHD HDMI to UHD DisplayPort with bare-metal app | [Tested on the ALINX 4EV](hdmi_in_to_dp_out_4k/Readme.md#hardware-validation). The 1 PPC pipeline stores packed YUV 4:2:2 in DDR and scales 1080p60 HDMI input for 3840×2160p30 output over two HBR2 lanes. |
| [`tpg_hdmi_out`](tpg_hdmi_out/)               | Zynq UltraScale+ HDMI TPG output            | Vitis-controlled V_TPG/VTC/AXI4S video pipeline generating 1080p RGB color bars for the ADV7511 transmitter.                                             |
| [`hdmi_tx_vdma`](hdmi_tx_vdma/)               | HDMI output with PS DDR-backed VDMA         | AXI VDMA read path from three PS DDR frame buffers through AXI4-Stream video, VTC, fixed MMCME4_ADV video clock, and ADV7511 parallel HDMI output.       |
| [`hdmi_passthrough_vdma`](hdmi_passthrough_vdma/) | HDMI passthrough with PS DDR-backed VDMA  | HDMI input-to-DDR-to-output pipeline with EDID, fixed `MMCME4_ADV` video clock, and a standalone Vitis application.                                  |
| [`hdmi_passthrough_framebuf`](hdmi_passthrough_framebuf/) | HDMI passthrough with video framebuffer IP | HDMI input-to-DDR-to-output pipeline using `v_frmbuf_wr` and `v_frmbuf_rd`, RGB8 at 1 PPC and 1920x1080, with fixed video clock and standalone Vitis support. |

All projects target the same `xczu4ev-sfvc784-1-i` device. Depending on the
design, PL clocks come from the PS or the board's 200 MHz differential clock.
HDMI projects use the ADV7511 transmitter and/or ADV7611 receiver as described above.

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
- AMD/Xilinx Vitis 2025.1 for `tpg_hdmi_out`, `hdmi_tx_vdma`, and
  `hdmi_passthrough_vdma`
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

The `hdmi_passthrough_vdma` project includes the local custom IP repository
under `hw/repo/`:

```bash
cd hdmi_passthrough_vdma
make build_hw
make open_hw
make build_sw
```

The standalone Vitis application is maintained under
`hdmi_passthrough_vdma/sw/` and uses the project-local `build_sw` flow. The
software build reuses the repository's Vitis Python/shell flow used by
`hdmi_tx_vdma`, with project-specific XSA and application names.

### HDMI passthrough video pipeline

The project moves a 24-bit RGB video stream through PS DDR so the input and
output can run through independent AXI4-Stream clock domains:

```text
HDMI input pins
    │  ADV7611 parallel video + HDMI_IN_CLK
    ▼
v_vid_in_axi4s ──► axi_vdma_in (S2MM) ──► PS DDR frame buffers
                                      │
PS DDR frame buffers ◄── axi_vdma_out (MM2S) ◄──┘
    ▼
v_axi4s_vid_out ──► HDMI output pins + HDMI_OUT_CLK
```

The top-level `MMCME4_ADV` converts the 200 MHz board clock to approximately
148.571 MHz for the output video clock and the output VTC. The VTC input side
detects the incoming timing, while the output VTC generates 1920×1080
progressive timing. The software configures three circular RGB frame buffers
in PS DDR and starts both VDMA channels; the captured frames are then read
back to the HDMI transmitter.

### HDMI I²C configuration and EDID

The bare-metal application configures the two HDMI devices through the PS I²C
controllers:

- PS I²C0 configures the ADV7511 HDMI transmitter on
  `HDMI_OUT_I2C_SCL_IO`/`HDMI_OUT_I2C_SDA_IO`.
- PS I²C1 configures the ADV7611 HDMI receiver on
  `HDMI_IN_I2C_SCL_IO`/`HDMI_IN_I2C_SDA_IO`.
- The application also drives the HDMI reset output through the AXI GPIO
  peripheral before programming the devices.

The EDID EEPROM is a separate top-level I²C slave on `EDID_SCL` and `EDID_SDA`.
It is instantiated outside the block design and is clocked from the Zynq PS
100 MHz `FCLK0` domain. The EEPROM presents the board's display capabilities
to the HDMI source, allowing the ADV7611 input link to be established with the
expected video format.

The software sources for this flow are in
[`hdmi_passthrough_vdma/sw/src/`](hdmi_passthrough_vdma/sw/src/), and the
resulting application ELF is written to
`hdmi_passthrough_vdma/sw/vitis_workspace/hdmi_passthrough/build/hdmi_passthrough.elf`.

### HDMI passthrough framebuffer project

[`hdmi_passthrough_framebuf`](hdmi_passthrough_framebuf/) provides the same
HDMI input-to-PS-DDR-to-output function using the Xilinx video framebuffer
writer and reader IP instead of AXI VDMA:

```text
ADV7611 -> v_vid_in_axi4s -> v_frmbuf_wr -> PS DDR
PS DDR -> v_frmbuf_rd -> v_axi4s_vid_out -> ADV7511
```

The framebuffer IP is configured for 1920×1080 progressive RGB, 8 bits per
component, and one pixel per clock. The top-level `MMCME4_ADV` generates the
148.571 MHz video clock, while AXI clock converters bridge the PS control clock
to the video-clocked framebuffer control interfaces. The bare-metal application
programs the low-level `xv_frmbufrd.h` and `xv_frmbufwr.h` register APIs for
width, height, stride, RGB8 format, DDR frame-buffer address, and auto-restart.

The HDMI I²C and EDID arrangement is unchanged: PS I²C0 configures the
ADV7511, PS I²C1 configures the ADV7611, AXI GPIO controls the HDMI reset, and
the separate top-level EDID EEPROM is clocked by the PS 100 MHz `FCLK0`. The
project hardware and software have been tested on the ALINX 4EV board.

Build it from its own directory:

```bash
cd hdmi_passthrough_framebuf
make clean_hw clean_sw
make build_hw
make build_sw
```

Its generated application ELF is written to
`hdmi_passthrough_framebuf/sw/vitis_workspace/hdmi_passthrough_framebuf/build/hdmi_passthrough_framebuf.elf`.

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
