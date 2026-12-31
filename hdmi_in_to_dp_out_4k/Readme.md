# FHD HDMI input to 4K30 PS DisplayPort

Vivado and Vitis 2025.1 project for the ALINX 4EV
(`xczu4ev-sfvc784-1-i`). The target modes are 1920×1080p60 RGB input
and 3840×2160p30 RGB output at 8 bits per component.

**[Tested on the ALINX 4EV](#hardware-validation)** with live HDMI input
and a DisplayPort monitor. The scaler upsamples the FHD image to UHD, so
the picture retains the detail of the original 1080p source.

## Build

Run these commands from `hdmi_in_to_dp_out_4k/` with Vivado and Vitis on PATH.

```bash
make clean_hw clean_sw
JOBS=8 make build_hw
make build_sw
```

With the current XSA, run only `make build_sw`. After replacing the XSA,
run `make clean_sw build_sw` to recreate the platform. The default
`make` target builds hardware and software. Open the project with
`make open_hw` or `make open_vitis_workspace`. Use `VIVADO=/path/to/vivado make build_hw`
to select the executable. The project uses stock Vivado IP and local RTL.
It follows the FP2 `sbs_x1_hdmi_vdma` VPSS and AXI subset converter
configuration and the ALINX `hdmi_in_to_dp_out` board connections.
The PS live video connections follow the
[KV260 4K TPG reference](https://www.hackster.io/nikilthapa/4k-tpg-video-streaming-in-kria-kv260-baremetal-part-1-c0c9d6).
The ALINX design uses a scaled HDMI stream as the source. No reference
tree is required to build.

| Artifact | Path |
| --- | --- |
| Project | `hw/hdmi_in_to_dp_out_4k.xpr` |
| Block design | `hw/hdmi_in_to_dp_out_4k.srcs/sources_1/bd/design_1/design_1.bd` |
| Bitstream | `hw/hdmi_in_to_dp_out_4k.runs/impl_1/alinx_4ev_top.bit` |
| Hardware export including bitstream | `xsa/hdmi_in_to_dp_out_4k.xsa` |

## Video pipeline

| Stage | Format | Pixels per clock | AXI stream width |
| --- | --- | ---: | ---: |
| ADV7611 and video input bridge | FHD RGB | 1 | 24 bits |
| VPSS CSC only, then `pack_422` | FHD YUV 4:2:2 | 1 | 24 → 16 bits |
| AXI VDMA S2MM to PS DDR | Packed YUV 4:2:2 | 1 | 16 bits |
| AXI VDMA MM2S from PS DDR | Packed YUV 4:2:2 | 1 | 16 bits |
| `unpack_422`, then VPSS CSC only | FHD RGB | 1 | 16 → 24 bits |
| VPSS scaler only, bilinear | UHD RGB | 1 | 24 bits |
| AXI4-Stream to Video Out | UHD RGB | 1 | 24 bits |

The subset converters preserve frame and line markers. The writer keeps
the low 16 bits per beat. The reader restores the padded CSC input by
placing the 16 payload bits in the low bits of a 24-bit beat. At 1920
pixels per line the packed stride is **3840 bytes**. Each frame occupies
4,147,200 bytes. Both VDMAs use three frame stores and share the S2MM
frame pointer for genlock. Storage stays at FHD resolution.

## Clocks and reset

| Source | Frequency | Loads |
| --- | ---: | --- |
| ADV7611 pixel clock | 148.5 MHz at FHD60 | Native input, input VTC and ILA |
| PS PL0 | 100 MHz | AXI-Lite control, scaler control and EDID |
| PS PL1 | 150 MHz | Capture bridge AXI output, input CSC, packer, S2MM stream, both VDMA memory interfaces, DDR interconnect and HP0 |
| PS PL2 | 300 MHz | MM2S stream, unpacker, output CSC, scaler and Video Out AXI input |
| MMCM `dp_clk` | 297 MHz | Output VTC, native Video Out and PS DisplayPort live input |

The MMCM derives the DP clock from the 200 MHz board reference.
The HDMI input clock is independent of the PS and MMCM. Both video
bridges and the read VDMA use asynchronous clocking. The write VDMA
uses PL1 for both stream and memory. The existing `rst_video_148M`
block now synchronizes capture reset release to PL1 after MMCM lock.
The two CSC control ports use their respective video clocks through
AXI interconnect clock converters. The scaler supplies the downstream
AXI stream reset.

Channel 1 of `axi_gpio_0` controls the active-low ADV7611 reset.
Channel 2 bit 0 (GPIO2_DATA at `0x80040008`) resets all three VPSS
blocks together. Write 1 to assert reset and 0 to release it (default).
Each `rst_vpss_*` controller retains the original domain reset and
synchronizes release to the capture CSC (150 MHz), display CSC (300 MHz)
or scaler control (100 MHz) clock. The app pulses reset for 10 µs at
startup and waits 10 µs after release before continuing. If resetting
again, stop streaming first and reconfigure all three VPSS blocks.

The scaler feeds Video Out directly at 1 PPC. Each 24-bit RGB transfer
carries one pixel. TUSER marks the start of frame and TLAST marks the
end of each line. Video Out controls the VTC through `vtg_ce` and
`gen_clken` and expands each 8-bit component to 12 bits for the 36-bit
PS live port. The PS outputs 8-bit RGB over two HBR2 lanes.

## Standalone application

The Vitis application runs on Cortex-A53 core 0 in 64-bit standalone mode.
Edit the sources in `sw/src/`. The build imports them into the generated
workspace and links the ELF at
`sw/vitis_workspace/hdmi_in_to_dp_out_4k/build/hdmi_in_to_dp_out_4k.elf`.

1. Connect a 1920×1080p60 RGB source to the ADV7611 and a 4K30 monitor
   to DisplayPort. Use a cable and sink supporting two HBR2 lanes.
2. In Vitis, use the current platform's PS initialization and bitstream.
   Run the ELF on `psu_cortexa53_0`. Monitor the board UART at 115200 8N1.
3. Follow the nine numbered UART messages. The app stops at the first
   initialization failure. After startup it reports HDMI lock changes and
   handles DisplayPort hot-plug events. Check for successful DP training.

| Stage | Configuration |
| --- | --- |
| 1 | VPSS and HDMI resets, PS I²C1 and ADV7611 |
| 2 | Input VTC detector, with lock monitoring independent of startup |
| 3 | Initialize the capture CSC, display CSC and scaler, then wait two seconds |
| 4 | Output VTC generator at 297 MHz, 1 PPC |
| 5 | Configure capture CSC for RGB to YUV 4:2:2 at 1080p60 |
| 6 | Configure S2MM and MM2S using the three packed FHD buffers and external genlock |
| 7 | Configure display CSC for YUV 4:2:2 to RGB at 1080p30, then scale to UHD30 |
| 8 | Start capture CSC, S2MM, MM2S, display CSC and scaler in order |
| 9 | PS DisplayPort live RGB input and hot-plug handling |

The app uses the FP2 reference functions `rgb_yuv_stream(rows, cols)`,
`yuv_rgb_stream(rows, cols)` and `scaler_stream(rows, cols)`. All three
receive the full 1080 rows and 1920 columns because this design has a
single scaler. Each calls `XVprocSs_Stop`, `XVprocSs_SetVidStreamIn`,
`XVprocSs_SetVidStreamOut` and `XVprocSs_SetSubsystemConfig` in order.
The CSCs use the Vitis 2025.1 driver default BT.601 coefficients.

The driver starts CSC-only and scaler-only cores during subsystem
configuration. Stage 8 also issues the explicit `XVprocSs_Start` calls
from the reference. The two `XAxiVdma_DmaStart` calls trigger the VSIZE
writes after both channels and the downstream streams are configured.

Vitis 2025.1 generates an unsized `subcoreRepo` array in the SDT VPSS
driver. GCC allocates only one entry. The app build compiles a local
copy of that driver with `XPAR_XVPROCSS_NUM_INSTANCES` entries so the
two CSCs and the scaler have separate storage. The generated BSP and
installed driver remain unchanged.

At **1 PPC UHD30**, each active line takes 3840 AXI transfers.
The VTC uses 4400 clocks per line and 2250 lines per frame, with HSYNC
at 4016–4104 and VSYNC at 2167–2177. The native pixel clock is 297 MHz.

The `xv_procss_example` and `xv_procss_example_1` workspace examples are optional and
preserved by `make clean_sw`.

## Hardware validation

The monitor displayed live video on the ALINX 4EV. The ADV7611 reported
device ID `0x2051`, all nine startup stages completed, and DisplayPort
training succeeded on two lanes at HBR2 (link rate code `20`, or 5.4 Gbit/s
per lane).

The input VTC first detected `1920x1200p`, lost lock, then locked to
`1920x1080p`. These messages describe the **HDMI input**. If the unsupported
timing warning persists, set the HDMI source to 1920×1080p60 RGB.
The application configures the **DisplayPort output** for 3840×2160p30.
Check the monitor's input information menu to confirm the received mode.

### UART capture

Captured at 115200 baud, 8N1.

```text
Zynq MP First Stage Boot Loader
Release 2025.1   Dec 31 2026  -  09:06:26
PMU-FW is not running, certain applications may not be supported.
ALINX 4EV FHD HDMI to 4K30 DisplayPort bare-metal application
HDMI 1080p60 RGB -> YUV422 DDR, stride 3840 -> UHD30 RGB
[1/9] VPSS reset and HDMI input receiver
ADV7611 on PS I2C1 base=0xFF030000, 100 kHz, GPIO reset
ADV7611 ID=0x2051
ADV7611 initialized
[2/9] Input VTC detector
[3/9] Initialize capture CSC, display CSC and scaler
[4/9] Output VTC generator
Output VTC: UHD30, 4400 clocks x 2250 lines
[5/9] RGB to YUV422, 1080p60
[6/9] Configure packed YUV422 S2MM and MM2S
[7/9] YUV422 to RGB, then 1080p30 to UHD30 scaling
[8/9] Start capture CSC, S2MM, MM2S, display CSC and scaler
[9/9] PS DisplayPort live input
PS DisplayPort live video 3840x2160p30 RGB
Input VTC locked: 1920x1200p
Unsupported HDMI timing, set source to 1920x1080p60 RGB
! Connected.
Lane count =    2
Link rate =     20

Starting Training...
        ! Training succeeded.
DONE!
Input VTC waiting for HDMI lock
Input VTC locked: 1920x1080p
```

## AXI-Lite address map

| AXI-Lite base | Peripheral |
| --- | --- |
| `0x80000000` | Input VTC |
| `0x80010000` | Read VDMA |
| `0x80020000` | Output VTC |
| `0x80030000` | Write VDMA |
| `0x80040000` | HDMI and VPSS reset GPIO |
| `0x80050000` | `v_proc_ss_rgb_yuv` |
| `0x80060000` | `v_proc_ss_yuv_rgb` |
| `0x80080000` | `v_proc_ss_scaler` |

Use the PS initialization generated from this XSA to enable PL2. The
output displays 30 frames per second from the 60 Hz input.
