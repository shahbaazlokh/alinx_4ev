# ALINX 4EV test pattern to DisplayPort graphics

This project generates color bars in programmable logic and displays them at
**3840×2160p30** through the PS DisplayPort graphics layer. The pattern comes
from the video test pattern generator (TPG). No HDMI source is needed.

## Build

Use Vivado and Vitis 2025.1 with the ALINX 4EV part `xczu4ev-sfvc784-1-i`.
Run these commands from `dp_tpg_gfx/`.

```bash
make clean_hw clean_sw
JOBS=8 make build_hw
make build_sw
```

A plain `make` builds hardware and then software. After changing hardware,
use `make clean_sw build_sw` with the new XSA to regenerate the platform.
Use `make open_hw` and `make open_vitis_workspace` to open the GUI projects.
The Makefile accepts `VIVADO` and `VITIS` executable paths. If the Vitis
configuration area is full, use
`XILINX_VITIS_DATA_DIR=/tmp/alinx_4ev_vitis_data make build_sw`.

| File | Location |
| --- | --- |
| Vivado project | `hw/dp_tpg_gfx.xpr` |
| Block design | `hw/dp_tpg_gfx.srcs/sources_1/bd/design_1/design_1.bd` |
| Bitstream | `hw/dp_tpg_gfx.runs/impl_1/design_1_wrapper.bit` |
| Hardware export | `xsa/dp_tpg_gfx.xsa` |
| Maintained application | [sw/src/main.c](sw/src/main.c) |
| Cortex-A53 ELF | `sw/vitis_workspace/dp_tpg_gfx/build/dp_tpg_gfx.elf` |

## Video path

```text
TPG → AXI4-Stream subset converter → AXI VDMA S2MM → PS DDR
PS DDR → DPDMA graphics → AV buffer → DisplayPort
```

The PS supplies the 100 MHz control clock and 150 MHz stream and memory
clock. The PS also owns the DDR, UART and DisplayPort pins. The top-level
wrapper has no external PL ports and needs no board pin XDC.

| Stage | Configuration |
| --- | --- |
| `v_tpg_0` at `0x80000000` | RGB color bars with overlay ID 1, 10 bits per component, two pixels per clock |
| `axis_subset_converter_0` | Selects the upper eight bits of each component and adds opaque alpha for two RGBA8888 pixels per beat |
| `axi_vdma_0` at `0x80010000` | 64-bit S2MM stream to PS DDR through HPC0 |
| DPDMA | Reads the same 256-byte-aligned graphics buffer, 15,360 bytes per line and 33,177,600 bytes per frame |
| DisplayPort | RGB, 8 bits per component, 297 MHz pixel clock, two HBR2 lanes on GT lanes 3 and 2 |

The app parks the writer on frame zero and points every VDMA slot at one
shared frame. It checks the last pixel's alpha byte before starting DPDMA.
The writer and display can access the frame concurrently, so moving patterns
may tear. Edit `sw/src/` and rebuild with `make build_sw` to change the pattern.

## Hardware validation

**Passed on the ALINX 4EV.** The DisplayPort monitor showed the test
pattern with the application configured for 3840×2160p30 RGB. The UART
log confirms that the TPG and S2MM writer started with a 15,360-byte
RGBA8888 stride and that link training succeeded on two HBR2 lanes
(link rate code `20`, 5.4 Gbit/s per lane).

### UART capture

The final line contains repeated clock messages and ends mid-message.
It is reproduced as received.

```text
Zynq MP First Stage Boot Loader
Release 2025.1   Dec 31 2026  -  11:29:52
PMU-FW is not running, certain applications may not be supported.
ALINX 4EV TPG to DisplayPort graphics, 3840x2160p30 RGB
TPG and S2MM running, RGBA8888 stride 15360 bytes
! Connected.
Lane count =    2
Link rate =     20

Starting Training...
        ! Training succeeded.
AVBuf Input Ref Clk = 3333333333 HzAVBuf Input Ref Clk = 3333333333 HzDisplayPort graphics0
```

### Repeat the board check

1. Connect a UHD30 monitor to DisplayPort and open the PS UART at 115200 8N1.
2. Use the generated platform's PS initialization and bitstream, then run
   `dp_tpg_gfx.elf` on `psu_cortexa53_0`.
3. Check for `TPG and S2MM running` and `Training succeeded`. Confirm the color bars
   and the monitor's input mode. Unplug and reconnect the cable to test
   hot-plug handling.

If the app reports `No complete TPG frame`, check the S2MM status printed
on UART and the PL clocks. If training fails, check that the cable and
monitor support two HBR2 lanes.
