# ALINX 4EV Vivado board repository

This directory contains a Vivado board definition for the ALINX 4EV board:

```text
alinx.com:alinx_4ev:part0:1.0
```

The definition identifies the correct `xczu4ev-sfvc784-1-i` device and
includes a pin map derived from [`alinx_4ev_master.xdc`](../../alinx_4ev_master.xdc).
It is intended to make the board selectable in Vivado and to provide a
maintainable board-level pin reference.

The package includes a Zynq UltraScale+ PS preset converted from
[`alinx_4ev_ps_config_default.tcl`](../../tpg_hdmi_out/scripts/alinx_4ev_ps_config_default.tcl).
It contains the board's PS DDR, MIO, clocks, PCIe, DisplayPort, USB, Ethernet,
QSPI, eMMC, SD, CAN, I2C, and UART configuration. Verify the generated PS
configuration against the actual board revision before hardware use; the
original project Tcl remains the authoritative source for regeneration or
future changes.

## Install in Vivado

1. Start Vivado 2025.1.
2. Open **Tools > Settings > Vivado > Board Repositories**.
3. Add the repository directory:

   ```text
   <repository>/board_files
   ```

   Do not select the `alinx_4ev/1.0` directory itself; Vivado expects the
   directory containing the board-name directory.

4. Click **Apply** and **OK**. Restart Vivado if the board does not appear
   immediately.

In the Tcl console, the equivalent repository setting is:

```tcl
set_param board.repoPaths [list [file normalize "/absolute/path/to/alinx_4ev/board_files"]]
get_board_parts *alinx*
```

The result should include:

```text
   alinx.com:alinx_4ev:part0:1.0
```

## Use it in a new project

When creating a project, select **Boards**, choose **ALINX 4EV Development
Board**, and select the required top-level HDL module. Vivado will use the
board's device selection; the design still needs its XDC constraints and any
required IP configuration.

## Associate it with an existing project

Run this after opening the project, before generating the block design or
running synthesis:

```tcl
set repo [file normalize "/absolute/path/to/alinx_4ev/board_files"]
set_property board_part_repo_paths [list $repo] [current_project]
set_property board_part alinx.com:alinx_4ev:part0:1.0 [current_project]
```

For this repository's RTL projects, keep using the relevant XDC file. The
board definition does not replace package-pin, I/O-standard, timing, PL DDR4,
GT, or transceiver constraints. The preset configures PS IP properties when
Vivado Board Automation applies it; it does not replace the project Tcl that
creates or connects a complete PS block design.

## Validate the installation

```tcl
set_param board.repoPaths [list [file normalize "/absolute/path/to/alinx_4ev/board_files"]]
get_board_parts alinx.com:alinx_4ev:part0:1.0
```

If the command returns nothing, check that the selected path is
`board_files`, that the directory hierarchy is exactly
`alinx_4ev/1.0/board.xml`, and that Vivado has been restarted.
