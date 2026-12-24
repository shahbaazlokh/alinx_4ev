# ALINX 4EV HDMI TX VDMA bare-metal software

This application is adapted from the ALINX VDMA HDMI reference design in
`course_s2/21_vdma_hdmi_out/vitis`. It configures the PS I²C interface and
ADV7511, programs the VTC for 1920×1080 progressive video, creates RGB color
bars in PS DDR frame buffers, and starts the AXI VDMA MM2S read channel.

The hardware design generates the 148.571 MHz video clock with the top-level
`MMCME4_ADV`; therefore this application does not use the reference design's
`axi_dynclk` driver or registers.

## Build

Build hardware first so that `xsa/alinx_4ev_top.xsa` exists, then run:

```bash
./scripts/build_vitis.sh
```

or from the project root:

```bash
make build_sw
```

Use `REBUILD_PLATFORM=1 make build_sw` to rebuild the Vitis platform. The
generated workspace is under `vitis_workspace/`; maintained source files are in
`src/` and should be edited there.

The application ELF is generated at:

```text
vitis_workspace/hdmi_vdma/build/hdmi_vdma.elf
```
