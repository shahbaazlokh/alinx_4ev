# ALINX 4EV HDMI TX VDMA Project

This project is a Vivado reference design for streaming video from Zynq
UltraScale+ PS DDR memory through AXI VDMA to an HDMI transmitter. It is based
on the reference project in `course_s2/21_vdma_hdmi_out` and follows the
repository's standard project layout.

- Device: `xczu4ev-sfvc784-1-i`
- Vivado project: `hw/hdmi_tx_vdma.xpr`
- Top-level RTL: `hw/hdmi_tx_vdma.srcs/sources_1/new/ALINX_4EV_TOP.v`
- Block design: `design_1.bd`
- Block-design top: `design_1_wrapper`
- Video output: 24-bit parallel RGB to the ADV7511 interface
- Video mode: 1920×1080 HDMI timing

## Video datapath

```text
Zynq UltraScale+ PS DDR
        |
        v
   AXI VDMA read channel
        |
        v
   AXI4-Stream Video -> V_AXI4S_VID_OUT -> ADV7511 HDMI output
                              ^
                              |
                         VTC timing
```

The design uses a top-level `MMCME4_ADV` and `BUFG` in
`hw/hdmi_tx_vdma.srcs/sources_1/new/ALINX_4EV_TOP.v` to
generate the 148.571 MHz video clock from the 200 MHz differential board clock.
The block design contains the Zynq UltraScale+ PS, AXI interconnect/converters,
reset logic, VDMA, VTC, and HDMI output I/O; its `video_clk` input is driven by
the top-level MMCM.

## Project structure

```text
hdmi_tx_vdma/
├── hw/
│   ├── hdmi_tx_vdma.xpr
│   └── hdmi_tx_vdma.srcs/
│       ├── constrs_1/new/alinx_4ev.xdc
│       ├── sources_1/bd/design_1/design_1.bd
│       └── sources_1/new/
│           ├── ALINX_4EV_TOP.v
│           └── DESIGN_1_WRAPPER.v
├── scripts/
│   ├── build_hw.tcl
│   └── open_hw.tcl
├── xsa/
├── Makefile
└── Readme.md
```

## Build

Run from this directory:

```bash
make clean_hw
make build_hw
make open_hw
```

`build_hw` runs synthesis and implementation, writes the bitstream, and exports
`xsa/alinx_4ev_top.xsa`. The bitstream is generated under
`hw/hdmi_tx_vdma.runs/impl_1/`.

Use a different Vivado installation or implementation parallelism with:

```bash
VIVADO=/path/to/vivado JOBS=8 make build_hw
```

The reference project also contained Vitis and boot-image artifacts. Those
generated artifacts are intentionally not copied into this repository project;
the hardware project and XSA export are the maintained starting point for a
future Vitis application.

## Bare-metal VDMA application

The maintained bare-metal application is under [`sw/`](sw/). It is adapted from
the ALINX VDMA HDMI reference design and uses the fixed top-level MMCM clock;
the removed AXI dynamic-clock driver is not required.

After building the hardware XSA, build the application with:

```bash
make build_sw
```

The maintained C sources are in `sw/src/`, the Vitis build scripts are in
`sw/scripts/`, and generated Vitis components are placed in
`sw/vitis_workspace/`. Use `REBUILD_PLATFORM=1 make build_sw` to force a
platform rebuild.

## HDMI ports

The top-level wrapper exposes:

```text
hdmi_out_clk
hdmi_out_data[23:0]
hdmi_out_de
hdmi_out_hs
hdmi_out_vs
hdmi_out_i2c_scl_io
hdmi_out_i2c_sda_io
```

Package pins and I/O standards are defined in
`hw/hdmi_tx_vdma.srcs/constrs_1/new/alinx_4ev.xdc`.
