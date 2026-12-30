# ALINX 4EV HDMI input to DisplayPort

Connect a 1920×1080 progressive 60 Hz HDMI source to the ADV7611 input
and a 1080p60 monitor to the board's PS DisplayPort connector. This is
a fixed-mode, video-only design for `xczu4ev-sfvc784-1-i`.

## Build

Use Vivado and Vitis 2025.1 from this directory.

```bash
make clean_hw clean_sw
JOBS=8 make build_hw
make build_sw
```

`make` builds both stages. Use `make open_hw` to inspect the block design
and `make open_vitis_workspace` for the generated Vitis workspace. Set
`VIVADO` or `VITIS` to override the executable paths. After changing the
hardware export, use `make clean_sw build_sw` to recreate the platform.

| Output | Location |
| --- | --- |
| Project | `hw/hdmi_in_to_dp_out.xpr` |
| Bitstream | `hw/hdmi_in_to_dp_out.runs/impl_1/alinx_4ev_top.bit` |
| Hardware handoff | `xsa/hdmi_in_to_dp_out.xsa` |
| Application | `sw/vitis_workspace/hdmi_in_to_dp_out/build/hdmi_in_to_dp_out.elf` |

Both targets run [check_xsa.py](scripts/check_xsa.py) with Python 3 to
check the bitstream, VDMA frame count, frame pointer and live DP wiring.
To inspect an existing export, run `python3 scripts/check_xsa.py`.

Edit software in [sw/src](sw/src/). The Vitis build imports these sources
into a standalone 64-bit Cortex-A53 application.

## Video path

```text
ADV7611 RGB888 -> Video In to AXI4-Stream -> AXI VDMA S2MM
                                                  |
                                              PS DDR (HP0)
                                                  |
PS DisplayPort <- PS live video <- AXI4-Stream to Video Out <- AXI VDMA MM2S
```

The design follows the live DisplayPort connection in the ALINX
`scalereo_sbs` reference. It uses the repository's paired AXI VDMA engines
for DDR access. It has no HLS processing, side-by-side conversion, scaling,
pixel mapping, camera control or external IP repository dependency.

* The ADV7611 supplies the input pixel clock. The external EDID EEPROM
  advertises 1080p60. PS I²C1 uses EMIO for the ADV7611, and AXI GPIO
  drives the HDMI reset.
* Each of three RGB buffers has 1080 lines of 5760 bytes. The MM2S
  genlock slave follows the S2MM master with a one-frame delay.
* The 200 MHz differential board clock feeds an MMCME4_ADV producing
  148.5 MHz. The output VTC generates 2200 × 1125 total timing.
* The output bridge expands each RGB component to 12 bits for the PS
  36-bit live video port. The PS uses the PL clock and timing. It sends
  RGB at 8 bits per component. The PS DisplayPort example negotiates
  the lane count and link rate with the monitor.

## DisplayPort software

The application uses a local copy of the `ps_display_port` configuration
header and adapts its `xdpdma_video_example.c` and `xdppsu_interrupt.c`.
The HDMI application owns `main()`. The AV buffer selects live PL video
and the 148.5 MHz PL clock. The test-pattern framebuffer and PS DPDMA
graphics channel are unused.

Run `make clean_sw build_sw` when upgrading a workspace containing the
previous `display_port.c` implementation. An ADV7611 initialization failure
stops startup before DisplayPort training. Check the I²C address, register
and status printed on the UART in that case.

## Board check

1. Set the HDMI source to 1080p60 with an unprotected RGB test pattern.
   Use a red, green and blue pattern to check channel order.
2. Open the board UART at 115200 baud, 8N1. Program the PL, initialize
   the PS and DDR from this platform, and run the ELF on Cortex-A53 core 0.
3. Check for ADV7611 initialization, the output VTC, both VDMA channels
   and the DP `Training succeeded` message. Verify a moving image on the monitor.
4. Disconnect and reconnect the DP monitor. The hot-plug interrupt
   schedules link training in the main loop.

A trained DP link alone does not confirm a valid HDMI source. For a blank
image, check the source mode and use the input ILA to inspect sync, data
enable and pixel data with the receiver pixel clock running.
