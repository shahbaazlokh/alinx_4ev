# ALINX 4EV Development Board User Manual

## 1. Scope and board identity

This manual is an English adaptation of the supplied **AXU5EV-P Development
Board User Manual** for the ALINX 4EV board used by this repository.

The boards are treated as mechanically and electrically pin-compatible for the
interfaces documented here. The principal FPGA part used by this repository is:

```text
XCZU4EV-SFVC784-1-I
```

The supplied AXU5EV-P manual describes a ZU5EV device, normally
`XCZU5EV-2SFVC784I`. Do not use the ZU5EV-only resource, speed-grade, or power
figures without checking the ALINX 4EV schematic and device datasheet.

> **Important:** This document records the pin mapping used by the repository
> constraints. It is not a replacement for the board schematic, safety
> documentation, or the AMD device datasheet.

The source manual is included at [`AXU5EV-P Development Board User Manual.pdf`](AXU5EV-P%20Development%20Board%20User%20Manual.pdf).

![ALINX 4EV core-board reference image](docs/board_manual/images/board_overview-09.png)

*Figure 1 — Core-board reference photograph from the supplied manual. The
photograph is labelled ACU5EV/AXU5EV in the source document; use it as a visual
reference and confirm the exact ALINX 4EV board revision before relying on
component placement or silkscreen labels.*

![ALINX board and carrier reference image](docs/board_manual/images/board_carrier-05.png)

*Board-plus-carrier reference photograph from page 5 of the supplied manual.
The image shows the complete development platform and its external connectors;
the exact connector population and revision should be verified on the physical
ALINX 4EV board.*

## 2. Board overview

The development platform follows a core-board plus carrier/expansion-board
architecture. The core board contains the Zynq UltraScale+ MPSoC, DDR4 memory,
non-volatile storage, clock sources, power management, and board-to-board
connectors. The carrier board provides HDMI, USB, Ethernet, storage,
communication, expansion, and debug interfaces.

![AXU5EV-P reference system overview](docs/board_manual/images/overview-06.png)

*Figure 2 — Reference system architecture from the supplied manual. The
repository uses the same HDMI, 200 MHz PL-clock, and connector pin assignments,
but targets XCZU4EV.*

### Main capabilities

- Zynq UltraScale+ EV MPSoC, repository target `XCZU4EV-SFVC784-1-I`
- PS and PL DDR4 memory on the core board
- QSPI flash and eMMC storage
- 200 MHz differential PL reference clock
- HDMI input using an Analog Devices ADV7611
- HDMI output using an Analog Devices ADV7511
- FMC LPC expansion connector
- M.2, PCIe, DisplayPort, USB 3.0, Ethernet, SFP, UART, SD, CAN, RS-485,
  MIPI, JTAG, LEDs, buttons, and fan control on the full platform

The exact availability of peripherals depends on the physical ALINX 4EV
assembly. Confirm unlisted peripherals against the board schematic before
connecting external equipment.

## 3. Clocking

The board provides a 200 MHz differential PL clock. The repository connects it
as follows:

| Signal | FPGA pin | Description |
| --- | --- | --- |
| `SYS_CLK_P` / `PL_CLK0_P` | `AE5` | 200 MHz positive clock |
| `SYS_CLK_N` / `PL_CLK0_N` | `AF5` | 200 MHz negative clock |

The HDMI projects use an `IBUFDS`, `MMCME4_ADV`, and `BUFG` clock path. The
current MMCM settings produce approximately 148.57143 MHz for video and
100 MHz for I²C/control logic:

```text
F_VCO   = 200 MHz × 6.5 / 1 = 1300 MHz
F_VIDEO = 1300 MHz / 8.75 = 148.57143 MHz
F_I2C   = 1300 MHz / 13 = 100 MHz
```

![PL clock reference](docs/board_manual/images/pl_clock-21.png)

*Figure 3 — Reference PL-clock section from the supplied manual. The ALINX 4EV
project uses the same `AE5/AF5` differential clock pins.*

### 3.1 PL DDR4 memory

The reference core board has one DDR4 device connected to the programmable
logic side of the MPSoC. The supplied manual describes a 16-bit data bus with
1 GB capacity, connected to Bank 64, with a maximum memory clock of about
1066 MHz (2133 MT/s data rate). The DDR4 device, speed grade, and timing values
must be confirmed for the ALINX 4EV assembly and the `XCZU4EV` memory
controller configuration.

![PL DDR4 reference](docs/board_manual/images/pl_ddr-11.png)

*Figure 4 — PL DDR4 reference from the supplied manual.*

#### PL DDR4 pin mapping

| Signal | FPGA bank pin | FPGA pin |
| --- | --- | --- |
| `PL_DDR4_DQS0_P` | `IO_L22P_T3U_N6_DBC_AD0P_64` | `AE2` |
| `PL_DDR4_DQS0_N` | `IO_L22N_T3U_N7_DBC_AD0N_64` | `AF2` |
| `PL_DDR4_DQS1_P` | `IO_L16P_T2U_N6_QBC_AD3P_64` | `AD2` |
| `PL_DDR4_DQS1_N` | `IO_L16N_T2U_N7_QBC_AD3N_64` | `AD1` |
| `PL_DDR4_DQ0` | `IO_L24N_T3U_N11_64` | `AG1` |
| `PL_DDR4_DQ1` | `IO_L24P_T3U_N10_64` | `AF1` |
| `PL_DDR4_DQ2` | `IO_L23N_T3U_N9_64` | `AH1` |
| `PL_DDR4_DQ3` | `IO_L23P_T3U_N8_64` | `AH2` |
| `PL_DDR4_DQ4` | `IO_L21N_T3L_N5_AD8N_64` | `AF3` |
| `PL_DDR4_DQ5` | `IO_L21P_T3L_N4_AD8P_64` | `AE3` |
| `PL_DDR4_DQ6` | `IO_L20N_T3L_N3_AD1N_64` | `AH3` |
| `PL_DDR4_DQ7` | `IO_L20P_T3L_N2_AD1P_64` | `AG3` |
| `PL_DDR4_DQ8` | `IO_L18N_T2U_N11_AD2N_64` | `AC1` |
| `PL_DDR4_DQ9` | `IO_L18P_T2U_N10_AD2P_64` | `AB1` |
| `PL_DDR4_DQ10` | `IO_L17N_T2U_N9_AD10N_64` | `AC2` |
| `PL_DDR4_DQ11` | `IO_L17P_T2U_N8_AD10P_64` | `AB2` |
| `PL_DDR4_DQ12` | `IO_L15N_T2L_N5_AD11N_64` | `AB3` |
| `PL_DDR4_DQ13` | `IO_L15P_T2L_N4_AD11P_64` | `AB4` |
| `PL_DDR4_DQ14` | `IO_L14N_T2L_N3_GC_64` | `AC3` |
| `PL_DDR4_DQ15` | `IO_L14P_T2L_N2_GC_64` | `AC4` |
| `PL_DDR4_DM0` | `IO_L19P_T3L_N0_DBC_AD9P_64` | `AG4` |
| `PL_DDR4_DM1` | `IO_L13P_T2L_N0_GC_QBC_64` | `AD5` |
| `PL_DDR4_A0` | `IO_L8N_T1L_N3_AD5N_64` | `AG8` |
| `PL_DDR4_A1` | `IO_L3P_T0L_N4_AD15P_64` | `AB8` |
| `PL_DDR4_A2` | `IO_L8P_T1L_N2_AD5P_64` | `AF8` |
| `PL_DDR4_A3` | `IO_L3N_T0L_N5_AD15N_64` | `AC8` |
| `PL_DDR4_A4` | `IO_L11P_T1U_N8_GC_64` | `AF7` |
| `PL_DDR4_A5` | `IO_L4P_T0U_N6_DBC_AD7P_64` | `AD7` |
| `PL_DDR4_A6` | `IO_L9N_T1L_N5_AD12N_64` | `AH7` |
| `PL_DDR4_A7` | `IO_L2P_T0L_N2_64` | `AE9` |
| `PL_DDR4_A8` | `IO_L9P_T1L_N4_AD12P_64` | `AH8` |
| `PL_DDR4_A9` | `IO_L1P_T0L_N0_DBC_64` | `AC9` |
| `PL_DDR4_A10` | `IO_L4N_T0U_N7_DBC_AD7N_64` | `AE7` |
| `PL_DDR4_A11` | `IO_L7N_T1L_N1_QBC_AD13N_64` | `AH9` |
| `PL_DDR4_A12` | `IO_L6N_T0U_N11_AD6N_64` | `AC6` |
| `PL_DDR4_A13` | `IO_L1N_T0L_N1_DBC_64` | `AD9` |
| `PL_DDR4_BA0` | `IO_T1U_N12_64` | `AH6` |
| `PL_DDR4_BA1` | `IO_L5N_T0U_N9_AD14N_64` | `AC7` |
| `PL_DDR4_RAS_B` | `IO_T2U_N12_64` | `AB5` |
| `PL_DDR4_CAS_B` | `IO_L5P_T0U_N8_AD14P_64` | `AB7` |
| `PL_DDR4_WE_B` | `IO_L11N_T1U_N9_GC_64` | `AF6` |
| `PL_DDR4_ACT_B` | `IO_L13N_T2L_N1_GC_QBC_64` | `AD4` |
| `PL_DDR4_CS_B` | `IO_L6P_T0U_N10_AD6P_64` | `AB6` |
| `PL_DDR4_BG0` | `IO_L2N_T0L_N3_64` | `AE8` |
| `PL_DDR4_RST` | `IO_L7P_T1L_N0_QBC_AD13P_64` | `AG9` |
| `PL_DDR4_CLK_N` | `IO_L10N_T1U_N7_QBC_AD4N_64` | `AG5` |
| `PL_DDR4_CLK_P` | `IO_L10P_T1U_N6_QBC_AD4P_64` | `AG6` |
| `PL_DDR4_CKE` | `IO_T3U_N12_64` | `AE4` |
| `PL_DDR4_ODT` *(manual: `OTD`)* | `IO_L19N_T3L_N1_DBC_AD9N_64` | `AH4` |

DDR4 is a high-speed memory interface. Use the generated MIG/controller
constraints for the selected `XCZU4EV` device and do not treat this table as a
substitute for board-specific byte-lane, impedance, timing, or calibration
constraints.

### 3.2 PS DDR4 memory

The reference core board uses four DDR4 devices on the processing-system side,
forming a 64-bit PS memory interface with a combined capacity of 4 GB. The
manual identifies the PS memory interface as Bank 504 and specifies operation
up to approximately 1200 MHz clock rate (2400 MT/s data rate).

The table below is the complete PS DDR4 package-pin mapping from the supplied
manual. The memory device, speed grade, and PS DDR configuration must be
verified for the ALINX 4EV `XCZU4EV` assembly.

| Signal | PS bank signal | FPGA pin |
| --- | --- | --- |
| `PS_DDR4_DQS0_P` | `PS_DDR_DQS_P0_504` | `AF21` |
| `PS_DDR4_DQS0_N` | `PS_DDR_DQS_N0_504` | `AG21` |
| `PS_DDR4_DQS1_P` | `PS_DDR_DQS_P1_504` | `AF23` |
| `PS_DDR4_DQS1_N` | `PS_DDR_DQS_N1_504` | `AG23` |
| `PS_DDR4_DQS2_P` | `PS_DDR_DQS_P2_504` | `AF25` |
| `PS_DDR4_DQS2_N` | `PS_DDR_DQS_N2_504` | `AF26` |
| `PS_DDR4_DQS3_P` | `PS_DDR_DQS_P3_504` | `AE27` |
| `PS_DDR4_DQS3_N` | `PS_DDR_DQS_N3_504` | `AF27` |
| `PS_DDR4_DQS4_P` | `PS_DDR_DQS_P4_504` | `N23` |
| `PS_DDR4_DQS4_N` | `PS_DDR_DQS_N4_504` | `M23` |
| `PS_DDR4_DQS5_P` | `PS_DDR_DQS_P5_504` | `L23` |
| `PS_DDR4_DQS5_N` | `PS_DDR_DQS_N5_504` | `K23` |
| `PS_DDR4_DQS6_P` | `PS_DDR_DQS_P6_504` | `N26` |
| `PS_DDR4_DQS6_N` | `PS_DDR_DQS_N6_504` | `N27` |
| `PS_DDR4_DQS7_P` | `PS_DDR_DQS_P7_504` | `J26` |
| `PS_DDR4_DQS7_N` | `PS_DDR_DQS_N7_504` | `J27` |
| `PS_DDR4_DQ0` | `PS_DDR_DQ0_504` | `AD21` |
| `PS_DDR4_DQ1` | `PS_DDR_DQ1_504` | `AE20` |
| `PS_DDR4_DQ2` | `PS_DDR_DQ2_504` | `AD20` |
| `PS_DDR4_DQ3` | `PS_DDR_DQ3_504` | `AF20` |
| `PS_DDR4_DQ4` | `PS_DDR_DQ4_504` | `AH21` |
| `PS_DDR4_DQ5` | `PS_DDR_DQ5_504` | `AH20` |
| `PS_DDR4_DQ6` | `PS_DDR_DQ6_504` | `AH19` |
| `PS_DDR4_DQ7` | `PS_DDR_DQ7_504` | `AG19` |
| `PS_DDR4_DQ8` | `PS_DDR_DQ8_504` | `AF22` |
| `PS_DDR4_DQ9` | `PS_DDR_DQ9_504` | `AH22` |
| `PS_DDR4_DQ10` | `PS_DDR_DQ10_504` | `AE22` |
| `PS_DDR4_DQ11` | `PS_DDR_DQ11_504` | `AD22` |
| `PS_DDR4_DQ12` | `PS_DDR_DQ12_504` | `AH23` |
| `PS_DDR4_DQ13` | `PS_DDR_DQ13_504` | `AH24` |
| `PS_DDR4_DQ14` | `PS_DDR_DQ14_504` | `AE24` |
| `PS_DDR4_DQ15` | `PS_DDR_DQ15_504` | `AG24` |
| `PS_DDR4_DQ16` | `PS_DDR_DQ16_504` | `AC26` |
| `PS_DDR4_DQ17` | `PS_DDR_DQ17_504` | `AD26` |
| `PS_DDR4_DQ18` | `PS_DDR_DQ18_504` | `AD25` |
| `PS_DDR4_DQ19` | `PS_DDR_DQ19_504` | `AD24` |
| `PS_DDR4_DQ20` | `PS_DDR_DQ20_504` | `AG26` |
| `PS_DDR4_DQ21` | `PS_DDR_DQ21_504` | `AH25` |
| `PS_DDR4_DQ22` | `PS_DDR_DQ22_504` | `AH26` |
| `PS_DDR4_DQ23` | `PS_DDR_DQ23_504` | `AG25` |
| `PS_DDR4_DQ24` | `PS_DDR_DQ24_504` | `AH27` |
| `PS_DDR4_DQ25` | `PS_DDR_DQ25_504` | `AH28` |
| `PS_DDR4_DQ26` | `PS_DDR_DQ26_504` | `AF28` |
| `PS_DDR4_DQ27` | `PS_DDR_DQ27_504` | `AG28` |
| `PS_DDR4_DQ28` | `PS_DDR_DQ28_504` | `AC27` |
| `PS_DDR4_DQ29` | `PS_DDR_DQ29_504` | `AD27` |
| `PS_DDR4_DQ30` | `PS_DDR_DQ30_504` | `AD28` |
| `PS_DDR4_DQ31` | `PS_DDR_DQ31_504` | `AC28` |
| `PS_DDR4_DQ32` | `PS_DDR_DQ32_504` | `T22` |
| `PS_DDR4_DQ33` | `PS_DDR_DQ33_504` | `R22` |
| `PS_DDR4_DQ34` | `PS_DDR_DQ34_504` | `P22` |
| `PS_DDR4_DQ35` | `PS_DDR_DQ35_504` | `N22` |
| `PS_DDR4_DQ36` | `PS_DDR_DQ36_504` | `T23` |
| `PS_DDR4_DQ37` | `PS_DDR_DQ37_504` | `P24` |
| `PS_DDR4_DQ38` | `PS_DDR_DQ38_504` | `R24` |
| `PS_DDR4_DQ39` | `PS_DDR_DQ39_504` | `N24` |
| `PS_DDR4_DQ40` | `PS_DDR_DQ40_504` | `H24` |
| `PS_DDR4_DQ41` | `PS_DDR_DQ41_504` | `J24` |
| `PS_DDR4_DQ42` | `PS_DDR_DQ42_504` | `M24` |
| `PS_DDR4_DQ43` | `PS_DDR_DQ43_504` | `K24` |
| `PS_DDR4_DQ44` | `PS_DDR_DQ44_504` | `J22` |
| `PS_DDR4_DQ45` | `PS_DDR_DQ45_504` | `H22` |
| `PS_DDR4_DQ46` | `PS_DDR_DQ46_504` | `K22` |
| `PS_DDR4_DQ47` | `PS_DDR_DQ47_504` | `L22` |
| `PS_DDR4_DQ48` | `PS_DDR_DQ48_504` | `M25` |
| `PS_DDR4_DQ49` | `PS_DDR_DQ49_504` | `M26` |
| `PS_DDR4_DQ50` | `PS_DDR_DQ50_504` | `L25` |
| `PS_DDR4_DQ51` | `PS_DDR_DQ51_504` | `L26` |
| `PS_DDR4_DQ52` | `PS_DDR_DQ52_504` | `K28` |
| `PS_DDR4_DQ53` | `PS_DDR_DQ53_504` | `L28` |
| `PS_DDR4_DQ54` | `PS_DDR_DQ54_504` | `M28` |
| `PS_DDR4_DQ55` | `PS_DDR_DQ55_504` | `N28` |
| `PS_DDR4_DQ56` | `PS_DDR_DQ56_504` | `J28` |
| `PS_DDR4_DQ57` | `PS_DDR_DQ57_504` | `K27` |
| `PS_DDR4_DQ58` | `PS_DDR_DQ58_504` | `H28` |
| `PS_DDR4_DQ59` | `PS_DDR_DQ59_504` | `H27` |
| `PS_DDR4_DQ60` | `PS_DDR_DQ60_504` | `G26` |
| `PS_DDR4_DQ61` | `PS_DDR_DQ61_504` | `G25` |
| `PS_DDR4_DQ62` | `PS_DDR_DQ62_504` | `K25` |
| `PS_DDR4_DQ63` | `PS_DDR_DQ63_504` | `J25` |
| `PS_DDR4_DM0` | `PS_DDR_DM0_504` | `AG20` |
| `PS_DDR4_DM1` | `PS_DDR_DM1_504` | `AE23` |
| `PS_DDR4_DM2` | `PS_DDR_DM2_504` | `AE25` |
| `PS_DDR4_DM3` | `PS_DDR_DM3_504` | `AE28` |
| `PS_DDR4_DM4` | `PS_DDR_DM4_504` | `R23` |
| `PS_DDR4_DM5` | `PS_DDR_DM5_504` | `H23` |
| `PS_DDR4_DM6` | `PS_DDR_DM6_504` | `L27` |
| `PS_DDR4_DM7` | `PS_DDR_DM7_504` | `H26` |
| `PS_DDR4_A0` | `PS_DDR_A0_504` | `W28` |
| `PS_DDR4_A1` | `PS_DDR_A1_504` | `Y28` |
| `PS_DDR4_A2` | `PS_DDR_A2_504` | `AB28` |
| `PS_DDR4_A3` | `PS_DDR_A3_504` | `AA28` |
| `PS_DDR4_A4` | `PS_DDR_A4_504` | `Y27` |
| `PS_DDR4_A5` | `PS_DDR_A5_504` | `AA27` |
| `PS_DDR4_A6` | `PS_DDR_A6_504` | `Y22` |
| `PS_DDR4_A7` | `PS_DDR_A7_504` | `AA23` |
| `PS_DDR4_A8` | `PS_DDR_A8_504` | `AA22` |
| `PS_DDR4_A9` | `PS_DDR_A9_504` | `AB23` |
| `PS_DDR4_A10` | `PS_DDR_A10_504` | `AA25` |
| `PS_DDR4_A11` | `PS_DDR_A11_504` | `AA26` |
| `PS_DDR4_A12` | `PS_DDR_A12_504` | `AB25` |
| `PS_DDR4_A13` | `PS_DDR_A13_504` | `AB26` |
| `PS_DDR4_WE_B` | `PS_DDR_A14_504` | `AB24` |
| `PS_DDR4_CAS_B` | `PS_DDR_A15_504` | `AC24` |
| `PS_DDR4_RAS_B` | `PS_DDR_A16_504` | `AC23` |
| `PS_DDR4_ACT_B` | `PS_DDR_ACT_N_504` | `Y23` |
| `PS_DDR4_ALERT_B` | `PS_DDR_ALERT_N_504` | `U25` |
| `PS_DDR4_BA0` | `PS_DDR_BA0_504` | `V23` |
| `PS_DDR4_BA1` | `PS_DDR_BA1_504` | `W22` |
| `PS_DDR4_BG0` | `PS_DDR_BG0_504` | `W24` |
| `PS_DDR4_CS0_B` | `PS_DDR_CS_N0_504` | `W27` |
| `PS_DDR4_ODT0` | `PS_DDR_ODT0_504` | `U28` |
| `PS_DDR4_PARITY` | `PS_DDR_PARITY_504` | `V24` |
| `PS_DDR4_RESET_B` | `PS_DDR_RST_N_504` | `U23` |
| `PS_DDR4_CLK0_P` | `PS_DDR_CK0_P_504` | `W25` |
| `PS_DDR4_CLK0_N` | `PS_DDR_CK0_N_504` | `W26` |
| `PS_DDR4_CKE0` | `PS_DDR_CKE0_504` | `V28` |

## 4. HDMI interfaces

### 4.1 HDMI input

The HDMI input uses an ADV7611 receiver. It provides a native parallel RGB
video interface and an I²C control bus. The HDMI source DDC bus is connected to
the FPGA for EDID emulation.

The repository’s HDMI receiver pin mapping is:

| Signal | FPGA pin |
| --- | --- |
| `VIN_CLK` | `AB11` |
| `VIN_DE` | `AA13` |
| `VIN_HS` | `AA12` |
| `VIN_VS` | `Y12` |
| `VIN_NRESET` | `AD10` |
| `VIN_SCL` | `AF12` |
| `VIN_SDA` | `AE12` |
| `EDID_SCL` | `F10` |
| `EDID_SDA` | `G11` |
| `HPD` | `E8` |

#### `VIN_DATA[23:0]`

| Bit | FPGA pin | Bit | FPGA pin |
| ---: | --- | ---: | --- |
| 0 | `Y14` | 12 | `AB9` |
| 1 | `Y13` | 13 | `AB10` |
| 2 | `AB13` | 14 | `Y10` |
| 3 | `AC12` | 15 | `W10` |
| 4 | `AC14` | 16 | `W11` |
| 5 | `AC13` | 17 | `W12` |
| 6 | `AD12` | 18 | `W13` |
| 7 | `AD11` | 19 | `W14` |
| 8 | `AD15` | 20 | `AB15` |
| 9 | `AD14` | 21 | `AB14` |
| 10 | `AG13` | 22 | `AG11` |
| 11 | `AH13` | 23 | `AF11` |

The repository applies a 148.5 MHz-class source-clock constraint to `VIN_CLK`
and input delays to the data and synchronization signals. See
[`hdmi_rx/.../alinx_4ev.xdc`](hdmi_rx/hw/hdmi_rx.srcs/constrs_1/new/alinx_4ev.xdc).

### 4.2 HDMI output

The HDMI output uses an ADV7511 transmitter. The FPGA supplies parallel RGB
video, sync, data-enable, pixel clock, and the ADV7511 I²C control bus.

| Signal | FPGA pin |
| --- | --- |
| `HDMI_CLK` | `F11` |
| `HDMI_DE` | `L14` |
| `HDMI_HS` | `L13` |
| `HDMI_VS` | `A15` |
| `HDMI_SCL` | `AF13` |
| `HDMI_SDA` | `AE13` |

#### `HDMI_DATA[23:0]`

| Bit | FPGA pin | Bit | FPGA pin |
| ---: | --- | ---: | --- |
| 0 | `C14` | 12 | `J12` |
| 1 | `C13` | 13 | `K14` |
| 2 | `B14` | 14 | `J14` |
| 3 | `A14` | 15 | `H13` |
| 4 | `B13` | 16 | `H14` |
| 5 | `A13` | 17 | `F13` |
| 6 | `E14` | 18 | `G13` |
| 7 | `E13` | 19 | `G14` |
| 8 | `F12` | 20 | `G15` |
| 9 | `A11` | 21 | `D14` |
| 10 | `A12` | 22 | `D15` |
| 11 | `H12` | 23 | `B15` |

![HDMI output reference](docs/board_manual/images/hdmi-41.png)

*Figure 5 — ADV7511 HDMI output reference diagram from the supplied manual.*

![HDMI input reference](docs/board_manual/images/hdmi-42.png)

*Figure 6 — HDMI input reference page from the supplied manual.*

The repository’s HDMI output projects are:

- [`hdmi_tx`](hdmi_tx/): 1080p color-bar generator.
- [`hdmi_out_pl_overlay`](hdmi_out_pl_overlay/): color bars with a selectable
  ROM or RTL overlay.
- [`hdmi_passthourgh_pl`](hdmi_passthourgh_pl/): registered ADV7611-to-ADV7511
  native-video passthrough.
- [`tpg_hdmi_out`](tpg_hdmi_out/): Xilinx video-IP-based test-pattern path.

## 5. Core-board connectors

The reference manual describes four 120-pin board-to-board connectors, J29 to
J32. Their broad functions are:

| Connector | Main function |
| --- | --- |
| J29 | PL banks 65 and 66 I/O |
| J30 | PL I/O, JTAG, and Bank 505 MGT connections |
| J31 | PL banks 43 and 44 I/O and MGT connections |
| J32 | PS MIO, boot-mode signals, bank supplies, +12 V, and ground |

![Core-board connector reference](docs/board_manual/images/core_connectors-24.png)

*Figure 7 — Core-board connector reference from the supplied manual.*

The board-to-board pinout is inherited from the supplied AXU5EV-P manual. The
FPGA part number must be changed when creating Vivado projects, but the package
pin names listed by the manual should only be used after confirming that the
ALINX 4EV assembly has the same connector wiring.

## 6. FMC LPC expansion

The reference platform provides an FMC LPC connector with differential PL I/O.
The principal FMC mapping is carried by Banks 65 and 66. The supplied manual
lists FMC reference clocks and `FMC_LA00` through `FMC_LA33` pairs.

![FMC reference](docs/board_manual/images/fmc-49.png)

*Figure 8 — FMC connector reference from the supplied manual.*

### Complete FMC LPC pin mapping

The following table is transcribed from the FMC connector table in the supplied
manual. `Bank signal` is the Zynq UltraScale+ bank/lane name and `FPGA pin` is
the package pin. The mapping is retained for the ALINX 4EV on the stated
pin-compatible-board assumption.

| FMC signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `FMC_CLK0_P` | `B65_L11_P` | `K4` | Reference clock 0 P |
| `FMC_CLK0_N` | `B65_L11_N` | `K3` | Reference clock 0 N |
| `FMC_CLK1_P` | `B65_L14_P` | `M6` | Reference clock 1 P |
| `FMC_CLK1_N` | `B65_L14_N` | `L5` | Reference clock 1 N |
| `FMC_LA00_CC_P` | `B65_L12_P` | `L3` | LA00 clock-capable P |
| `FMC_LA00_CC_N` | `B65_L12_N` | `L2` | LA00 clock-capable N |
| `FMC_LA01_CC_P` | `B65_L13_P` | `L7` | LA01 clock-capable P |
| `FMC_LA01_CC_N` | `B65_L13_N` | `L6` | LA01 clock-capable N |
| `FMC_LA02_P` | `B65_L10_P` | `H4` | LA02 P |
| `FMC_LA02_N` | `B65_L10_N` | `H3` | LA02 N |
| `FMC_LA03_P` | `B65_L4_P` | `R8` | LA03 P |
| `FMC_LA03_N` | `B65_L4_N` | `T8` | LA03 N |
| `FMC_LA04_P` | `B65_L7_P` | `L1` | LA04 P |
| `FMC_LA04_N` | `B65_L7_N` | `K1` | LA04 N |
| `FMC_LA05_P` | `B65_L20_P` | `J6` | LA05 P |
| `FMC_LA05_N` | `B65_L20_N` | `H6` | LA05 N |
| `FMC_LA06_P` | `B65_L22_P` | `K8` | LA06 P |
| `FMC_LA06_N` | `B65_L22_N` | `K7` | LA06 N |
| `FMC_LA07_P` | `B65_L16_P` | `P7` | LA07 P |
| `FMC_LA07_N` | `B65_L16_N` | `P6` | LA07 N |
| `FMC_LA08_P` | `B65_L15_P` | `N7` | LA08 P |
| `FMC_LA08_N` | `B65_L15_N` | `N6` | LA08 N |
| `FMC_LA09_P` | `B65_L17_P` | `N9` | LA09 P |
| `FMC_LA09_N` | `B65_L17_N` | `N8` | LA09 N |
| `FMC_LA10_P` | `B65_L6_P` | `R6` | LA10 P |
| `FMC_LA10_N` | `B65_L6_N` | `T6` | LA10 N |
| `FMC_LA11_P` | `B65_L5_P` | `R7` | LA11 P |
| `FMC_LA11_N` | `B65_L5_N` | `T7` | LA11 N |
| `FMC_LA12_P` | `B65_L9_P` | `K2` | LA12 P |
| `FMC_LA12_N` | `B65_L9_N` | `J2` | LA12 N |
| `FMC_LA13_P` | `B65_L21_P` | `J7` | LA13 P |
| `FMC_LA13_N` | `B65_L21_N` | `H7` | LA13 N |
| `FMC_LA14_P` | `B65_L19_P` | `J5` | LA14 P |
| `FMC_LA14_N` | `B65_L19_N` | `J4` | LA14 N |
| `FMC_LA15_P` | `B65_L18_P` | `M8` | LA15 P |
| `FMC_LA15_N` | `B65_L18_N` | `L8` | LA15 N |
| `FMC_LA16_P` | `B65_L23_P` | `K9` | LA16 P |
| `FMC_LA16_N` | `B65_L23_N` | `J9` | LA16 N |
| `FMC_LA17_CC_P` | `B66_L11_P` | `D4` | LA17 clock-capable P |
| `FMC_LA17_CC_N` | `B66_L11_N` | `C4` | LA17 clock-capable N |
| `FMC_LA18_CC_P` | `B66_L12_P` | `C3` | LA18 clock-capable P |
| `FMC_LA18_CC_N` | `B66_L12_N` | `C2` | LA18 clock-capable N |
| `FMC_LA19_P` | `B66_L3_P` | `F2` | LA19 P |
| `FMC_LA19_N` | `B66_L3_N` | `E2` | LA19 N |
| `FMC_LA20_P` | `B66_L2_P` | `E1` | LA20 P |
| `FMC_LA20_N` | `B66_L2_N` | `D1` | LA20 N |
| `FMC_LA21_P` | `B66_L15_P` | `G6` | LA21 P |
| `FMC_LA21_N` | `B66_L15_N` | `F6` | LA21 N |
| `FMC_LA22_P` | `B66_L1_P` | `G1` | LA22 P |
| `FMC_LA22_N` | `B66_L1_N` | `F1` | LA22 N |
| `FMC_LA23_P` | `B66_L5_P` | `E4` | LA23 P |
| `FMC_LA23_N` | `B66_L5_N` | `E3` | LA23 N |
| `FMC_LA24_P` | `B66_L20_P` | `C6` | LA24 P |
| `FMC_LA24_N` | `B66_L20_N` | `B6` | LA24 N |
| `FMC_LA25_P` | `B66_L4_P` | `G3` | LA25 P |
| `FMC_LA25_N` | `B66_L4_N` | `F3` | LA25 N |
| `FMC_LA26_P` | `B66_L16_P` | `G8` | LA26 P |
| `FMC_LA26_N` | `B66_L16_N` | `F7` | LA26 N |
| `FMC_LA27_P` | `B66_L6_P` | `G5` | LA27 P |
| `FMC_LA27_N` | `B66_L6_N` | `F5` | LA27 N |
| `FMC_LA28_P` | `B66_L10_P` | `B4` | LA28 P |
| `FMC_LA28_N` | `B66_L10_N` | `A4` | LA28 N |
| `FMC_LA29_P` | `B66_L7_P` | `C1` | LA29 P |
| `FMC_LA29_N` | `B66_L7_N` | `B1` | LA29 N |
| `FMC_LA30_P` | `B66_L13_P` | `D7` | LA30 P |
| `FMC_LA30_N` | `B66_L13_N` | `D6` | LA30 N |
| `FMC_LA31_P` | `B66_L9_P` | `B3` | LA31 P |
| `FMC_LA31_N` | `B66_L9_N` | `A3` | LA31 N |
| `FMC_LA32_P` | `B65_L24_P` | `H9` | LA32 P |
| `FMC_LA32_N` | `B65_L24_N` | `H8` | LA32 N |
| `FMC_LA33_P` | `B66_L8_P` | `A2` | LA33 P |
| `FMC_LA33_N` | `B66_L8_N` | `A1` | LA33 N |
| `FMC_PRSNT` | `B45_L12_N` | `C12` | FMC module present |
| `PWRGD` | `B44_L2_N` | `AH14` | FMC power-good |

Typical FMC design requirements:

- Confirm the carrier VADJ/VCCO setting before attaching a module.
- Do not drive a bank above its configured I/O voltage.
- Treat differential P/N polarity and lane numbering as schematic-defined.
- Add package pin, I/O standard, clock, and timing constraints to the Vivado
  project before using an FMC peripheral.

## 7. Storage, communication, and control peripherals

The supplied board family manual describes the following carrier-board
functions. These are included here as a functional reference; verify exact
population and FPGA routing on the ALINX 4EV schematic.

### M.2 PCIe x1 interface

The M.2 connector is an M-key PCIe x1 interface. It is intended for PCIe/NVMe
SSD devices and does not support SATA devices. The reference design connects
the lane to the PS MGT Bank 505 interface and provides a 100 MHz reference
clock from the carrier clock generator.

![M.2 PCIe reference](docs/board_manual/images/ps_io-34.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PCIE_TX_P` | `505_TX0_P` | `E25` | M.2 transmit positive |
| `PCIE_TX_N` | `505_TX0_N` | `E26` | M.2 transmit negative |
| `PCIE_RX_P` | `505_RX0_P` | `F27` | M.2 receive positive |
| `PCIE_RX_N` | `505_RX0_N` | `F28` | M.2 receive negative |
| `505_PCIE_REFCLK_P` | `505_CLK0_P` | `F23` | M.2 reference clock positive |
| `505_PCIE_REFCLK_N` | `505_CLK0_N` | `F24` | M.2 reference clock negative |
| `PCIE_RSTn_MIO37` | `PS_MIO37_501` | `J17` | M.2 reset |

### PS DisplayPort interface

The DisplayPort output uses PS MGT Bank 505 lanes 2 and 3 for the main link.
The auxiliary channel, output-enable, and hot-plug detect signals use PS MIO.

![DisplayPort reference](docs/board_manual/images/ps_io-35.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `GT0_DP_TX_P` | `505_TX3_P` | `B23` | DP lower-lane transmit positive |
| `GT0_DP_TX_N` | `505_TX3_N` | `B24` | DP lower-lane transmit negative |
| `GT1_DP_TX_P` | `505_TX2_P` | `C25` | DP upper-lane transmit positive |
| `GT1_DP_TX_N` | `505_TX2_N` | `C26` | DP upper-lane transmit negative |
| `505_CLK1_P` | `505_CLK2_P` | `C21` | DP reference clock positive |
| `505_CLK1_N` | `505_CLK2_N` | `C22` | DP reference clock negative |
| `DP_AUX_OUT` | `PS_MIO27` | `J15` | DP auxiliary output |
| `DP_AUX_IN` | `PS_MIO30` | `F16` | DP auxiliary input |
| `DP_OE` | `PS_MIO29` | `G16` | DP auxiliary output enable |
| `DP_HPD` | `PS_MIO28` | `K15` | DisplayPort hot-plug detect |

### USB 3.0 host interface

The carrier provides four USB 3.0 Type-A host ports through a USB 3.0 hub.
SuperSpeed uses PS MGT Bank 505 lane 1. The USB 2.0 ULPI interface uses PS
MIO signals associated with Bank 502 and an external USB3320C PHY.

![USB 3.0 reference](docs/board_manual/images/ps_io-36.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `USB_SSTXP` | `505_TX1_P` | `D23` | USB 3.0 transmit positive |
| `USB_SSTXN` | `505_TX1_N` | `D24` | USB 3.0 transmit negative |
| `USB_SSRXP` | `505_RX1_P` | `D27` | USB 3.0 receive positive |
| `USB_SSRXN` | `505_RX1_N` | `D28` | USB 3.0 receive negative |
| `USB_DATA0` | `PS_MIO56` | `C16` | USB 2.0 ULPI data bit 0 |
| `USB_DATA1` | `PS_MIO57` | `A16` | USB 2.0 ULPI data bit 1 |
| `USB_DATA2` | `PS_MIO54` | `F17` | USB 2.0 ULPI data bit 2 |
| `USB_DATA3` | `PS_MIO59` | `E17` | USB 2.0 ULPI data bit 3 |
| `USB_DATA4` | `PS_MIO60` | `C17` | USB 2.0 ULPI data bit 4 |
| `USB_DATA5` | `PS_MIO61` | `D17` | USB 2.0 ULPI data bit 5 |
| `USB_DATA6` | `PS_MIO62` | `A17` | USB 2.0 ULPI data bit 6 |
| `USB_DATA7` | `PS_MIO63` | `E18` | USB 2.0 ULPI data bit 7 |
| `USB_STP` | `PS_MIO58` | `F18` | ULPI stop |
| `USB_DIR` | `PS_MIO53` | `D16` | ULPI direction |
| `USB_CLK` | `PS_MIO52` | `G18` | ULPI clock |
| `USB_NXT` | `PS_MIO55` | `B16` | ULPI next |
| `USB_RESET_N` | `PS_MIO31` | `H16` | USB PHY reset |

### Gigabit Ethernet interfaces

The reference platform has two KSZ9031RNX Ethernet PHYs: one connected to the
PS RGMII interface in the Bank 502/PS-MIO region, and one connected to PL Bank
66. Both support 10/100/1000 Mbps operation.

![Gigabit Ethernet reference](docs/board_manual/images/ps_io-37.png)
![Gigabit Ethernet pin reference](docs/board_manual/images/ps_io-38.png)

#### PS Ethernet — Bank 502 / PS MIO

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PHY1_TXCK` | `PS_MIO64` | `E19` | RGMII transmit clock |
| `PHY1_TXD0` | `PS_MIO65` | `A18` | Transmit data bit 0 |
| `PHY1_TXD1` | `PS_MIO66` | `G19` | Transmit data bit 1 |
| `PHY1_TXD2` | `PS_MIO67` | `B18` | Transmit data bit 2 |
| `PHY1_TXD3` | `PS_MIO68` | `C18` | Transmit data bit 3 |
| `PHY1_TXCTL` | `PS_MIO69` | `D19` | Transmit enable/control |
| `PHY1_RXCK` | `PS_MIO70` | `C19` | RGMII receive clock |
| `PHY1_RXD0` | `PS_MIO71` | `B19` | Receive data bit 0 |
| `PHY1_RXD1` | `PS_MIO72` | `G20` | Receive data bit 1 |
| `PHY1_RXD2` | `PS_MIO73` | `G21` | Receive data bit 2 |
| `PHY1_RXD3` | `PS_MIO74` | `D20` | Receive data bit 3 |
| `PHY1_RXCTL` | `PS_MIO75` | `A19` | Receive data valid/control |
| `PHY1_MDC` | `PS_MIO76` | `B20` | MDIO management clock |
| `PHY1_MDIO` | `PS_MIO77` | `F20` | MDIO management data |

#### PL Ethernet — Bank 66

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PHY2_TXCK` | `B66_L21_P` | `A7` | RGMII transmit clock |
| `PHY2_TXD0` | `B66_L18_P` | `E9` | Transmit data bit 0 |
| `PHY2_TXD1` | `B66_L18_N` | `D9` | Transmit data bit 1 |
| `PHY2_TXD2` | `B66_L23_P` | `A9` | Transmit data bit 2 |
| `PHY2_TXD3` | `B66_L23_N` | `A8` | Transmit data bit 3 |
| `PHY2_TXCTL` | `B66_L24_N` | `B9` | Transmit enable/control |
| `PHY2_RXCK` | `B66_L14_P` | `E5` | RGMII receive clock |
| `PHY2_RXD0` | `B66_L19_N` | `A5` | Receive data bit 0 |
| `PHY2_RXD1` | `B66_L19_P` | `B5` | Receive data bit 1 |
| `PHY2_RXD2` | `B66_L17_P` | `F8` | Receive data bit 2 |
| `PHY2_RXD3` | `B66_L24_P` | `C9` | Receive data bit 3 |
| `PHY2_RXCTL` | `B66_L22_N` | `B8` | Receive data valid/control |
| `PHY2_MDC` | `B66_L21_N` | `A6` | MDIO management clock |
| `PHY2_MDIO` | `B66_L22_P` | `C8` | MDIO management data |
| `PHY2_RESET` | `B66_L14_N` | `D5` | PHY reset |

### PS UART and PL UART

The carrier provides two USB-UART bridges, typically using CP2102 devices:
one connected to the PS UART and one connected to a PL UART.

![USB-UART reference](docs/board_manual/images/ps_io-39.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PS_UART0_TX` | `PS_MIO43` | `K19` | PS UART transmit |
| `PS_UART0_RX` | `PS_MIO42` | `L18` | PS UART receive |
| `PL_UART_TX` | `B43_L9_P` | `AA11` | PL UART transmit |
| `PL_UART_RX` | `B43_L9_N` | `AA10` | PL UART receive |

### QSPI flash

The reference core board includes a 256 Mbit Quad-SPI flash device on the PS
Bank 500 MIO interface. The supplied manual identifies the device as Winbond
`MT25QU256ABA1EW9` with a 1.8 V CMOS interface and an 8-bit QSPI data path.
QSPI can store the boot image, FPGA bitstream, ARM software, and user data.

![QSPI flash reference](docs/board_manual/images/qspi-17.png)

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `MIO0_QSPI0_SCLK` | `PS_MIO0_500` | `AG15` | QSPI clock |
| `MIO1_QSPI0_IO1` | `PS_MIO1_500` | `AG16` | QSPI data I/O 1 |
| `MIO2_QSPI0_IO2` | `PS_MIO2_500` | `AF15` | QSPI data I/O 2 |
| `MIO3_QSPI0_IO3` | `PS_MIO3_500` | `AH15` | QSPI data I/O 3 |
| `MIO4_QSPI0_IO0` | `PS_MIO4_500` | `AH16` | QSPI data I/O 0 |
| `MIO5_QSPI0_SS_B` | `PS_MIO5_500` | `AD16` | QSPI chip select, active low |

### eMMC flash

The reference core board contains an 8 GB eMMC device connected to the PS
Bank 500 MIO interface through an 8-bit HS-MMC bus. The supplied manual lists
Micron `MTFC8GAKAJCN-4M` and JEDEC e-MMC 5.0 support. Confirm the fitted
device and supported voltage range on the ALINX 4EV revision.

![eMMC reference](docs/board_manual/images/emmc-19.png)

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `MMC_DAT0` | `PS_MIO13_500` | `AH18` | eMMC data bit 0 |
| `MMC_DAT1` | `PS_MIO14_500` | `AG18` | eMMC data bit 1 |
| `MMC_DAT2` | `PS_MIO15_500` | `AE18` | eMMC data bit 2 |
| `MMC_DAT3` | `PS_MIO16_500` | `AF18` | eMMC data bit 3 |
| `MMC_DAT4` | `PS_MIO17_500` | `AC18` | eMMC data bit 4 |
| `MMC_DAT5` | `PS_MIO18_500` | `AC19` | eMMC data bit 5 |
| `MMC_DAT6` | `PS_MIO19_500` | `AE19` | eMMC data bit 6 |
| `MMC_DAT7` | `PS_MIO20_500` | `AD19` | eMMC data bit 7 |
| `MMC_CMD` | `PS_MIO21_500` | `AC21` | eMMC command |
| `MMC_CCLK` | `PS_MIO22_500` | `AB20` | eMMC clock |
| `MMC_RSTN` | `PS_MIO23_500` | `AB18` | eMMC reset, active low |

### MicroSD card

The carrier provides a MicroSD slot for boot images, Linux filesystems, and
user data. The SD interface uses PS Bank 501 MIO signals and a TXS02612 level
translator because the PS I/O domain is 1.8 V while the SD card interface is
3.3 V.

![MicroSD reference](docs/board_manual/images/sd-40.png)

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `SD_CLK` | `PS_MIO51` | `L21` | SD clock |
| `SD_CMD` | `PS_MIO50` | `M19` | SD command |
| `SD_D0` | `PS_MIO46` | `L20` | SD data 0 |
| `SD_D1` | `PS_MIO47` | `H21` | SD data 1 |
| `SD_D2` | `PS_MIO48` | `J21` | SD data 2 |
| `SD_D3` | `PS_MIO49` | `M18` | SD data 3 |
| `SD_CD` | `PS_MIO45` | `K20` | Card detect |

### LEDs

The core board has power and configuration/DONE indicators. The carrier board
has a power indicator plus PS and PL user-controlled LEDs. The supplied manual
states that the user LEDs are active when their FPGA control signal is high.

![LED reference](docs/board_manual/images/led_key-54.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PS_LED1` | `PS_MIO40` | `K18` | PS user LED |
| `PL_LED1` | `B44_L1_P` | `AE15` | PL user LED |

### Buttons and reset key

The carrier provides one system reset key and two user keys. The PS and PL user
keys are active low. The reset key is connected to the board reset circuitry;
its exact PS reset path should be verified against the ALINX 4EV schematic.

![Button and key reference](docs/board_manual/images/led_key-55.png)

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PS_KEY1` | `PS_MIO26` | `L15` | PS user-key input, active low |
| `PL_KEY1` | `B44_L1_N` | `AE14` | PL user-key input, active low |

### JTAG debug interface

The carrier provides a 10-pin 2.54 mm JTAG header for programming and
debugging the Zynq UltraScale+ device and for programming non-volatile boot
memory. The reference design includes protection on the JTAG signals for
safer cable connection. The exact header pin order is connector-specific and
should be taken from the ALINX 4EV schematic.

![JTAG reference](docs/board_manual/images/jtag_rtc-52.png)

### RTC and backup battery

The MPSoC RTC uses an external 32.768 kHz passive crystal and a backup battery
input so timekeeping can continue when the main board power is removed. The
reference manual identifies the RTC crystal signals as:

| Signal | FPGA pin | Function |
| --- | --- | --- |
| `PS_PADI_503` | `N17` | RTC crystal input |
| `PS_PADO_503` | `N18` | RTC crystal output |

![RTC reference](docs/board_manual/images/jtag_rtc-53.png)

### EEPROM and temperature sensor

The board includes a 24LC04 I²C EEPROM and an LM75 digital temperature sensor.
Both devices are connected through the PS Bank 500 I²C interface.

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PS_IIC1_SCL` | `PS_MIO24` | `AB19` | EEPROM/temperature I²C clock |
| `PS_IIC1_SDA` | `PS_MIO25` | `AB21` | EEPROM/temperature I²C data |

### Boot-mode switch

The four-position SW1 switch selects the PS boot source through `PS_MODE[3:0]`.
The switch states below are transcribed from the supplied manual; verify the
silkscreen orientation on the ALINX 4EV revision before changing the switch.

| SW1 positions 1–4 | `MODE[3:0]` | Boot mode |
| --- | --- | --- |
| ON, ON, ON, ON | `0000` | PS JTAG |
| ON, ON, OFF, ON | `0010` | QSPI flash |
| ON, OFF, ON, OFF | `0101` | MicroSD card |
| ON, OFF, OFF, ON | `0110` | eMMC |

![Boot switch reference](docs/board_manual/images/switch_power_fan-56.png)

### Power input and rail summary

The reference platform uses a 12 V DC input. The carrier generates the main
5 V, 3.3 V, and 1.8 V rails. A selectable 1.2 V rail is used for Bank 65 in
the reference design, while Bank 66 uses 1.8 V.

| Rail | Typical function |
| --- | --- |
| `+5.0 V` | USB power |
| `+3.3 V` | Ethernet, USB 2.0, SD, DisplayPort, CAN, RS-485 |
| `+1.8 V` | Ethernet, USB 2.0, Bank 66 |
| `+1.2 V` | Bank 65 when selected for the relevant interface |

Confirm the ALINX 4EV power tree, jumper configuration, and current limits
before connecting FMC or MIPI hardware.

### Cooling fan

The carrier includes a fan and heatsink for the MPSoC. The reference manual
connects the fan-enable control to Bank 44 pin `AG14`; a high output enables the
fan through the board MOSFET and a low output disables it.

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `FAN_EN` | Bank 44 I/O | `AG14` | Fan enable, active high |

![Power and fan reference](docs/board_manual/images/switch_power_fan-57.png)

### 7.1 SFP optical interfaces

The reference platform provides two SFP/SFP+ optical interfaces connected to
two GTH transceiver lanes in Bank 224. The supplied manual specifies up to
12.5 Gb/s per lane and a 125 MHz differential transceiver reference clock from
the carrier clock generator.

![SFP reference](docs/board_manual/images/highspeed-44.png)

*Figure 9 — SFP interface reference from the supplied manual.*

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `SFP1_TX_N` | `224_TX0_N` | `W3` | SFP module 1 transmit negative |
| `SFP1_TX_P` | `224_TX0_P` | `W4` | SFP module 1 transmit positive |
| `SFP1_RX_N` | `224_RX0_N` | `Y1` | SFP module 1 receive negative |
| `SFP1_RX_P` | `224_RX0_P` | `Y2` | SFP module 1 receive positive |
| `SFP2_TX_N` | `224_TX1_N` | `U3` | SFP module 2 transmit negative |
| `SFP2_TX_P` | `224_TX1_P` | `U4` | SFP module 2 transmit positive |
| `SFP2_RX_N` | `224_RX1_N` | `V1` | SFP module 2 receive negative |
| `SFP2_RX_P` | `224_RX1_P` | `V2` | SFP module 2 receive positive |
| `SFP_TX_DIS` | `B45_L12_P` | `D12` | Optical transmitter disable, active high |
| `SFP1_LOSS` | `B45_L9_N` | `B10` | SFP module 1 loss-of-signal input |
| `SFP2_LOSS` | `B45_L9_P` | `C11` | SFP module 2 loss-of-signal input |

The SFP transceiver reference-clock package pin is not included in the SFP
signal table in the supplied manual. Confirm its exact Bank 224 clock pin in
the ALINX 4EV schematic before creating a GTH reference-clock constraint.

### 7.2 PCI Express x2 interface

The reference platform routes two PCIe lanes to the Bank 224 GTH transceivers.
The TX pairs are AC-coupled on the board. `PCIE_PERST` is a separate FPGA I/O
reset signal associated with Bank 43.

![PCIe reference](docs/board_manual/images/highspeed-45.png)

*Figure 10 — PCIe x2 reference from the supplied manual.*

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PCIE_RX0_N` | `224_RX2_N` | `T1` | PCIe lane 0 receive negative |
| `PCIE_RX0_P` | `224_RX2_P` | `T2` | PCIe lane 0 receive positive |
| `PCIE_RX1_N` | `224_RX3_N` | `P1` | PCIe lane 1 receive negative |
| `PCIE_RX1_P` | `224_RX3_P` | `P2` | PCIe lane 1 receive positive |
| `PCIE_TX0_N` | `224_TX2_N` | `R3` | PCIe lane 0 transmit negative |
| `PCIE_TX0_P` | `224_TX2_P` | `R4` | PCIe lane 0 transmit positive |
| `PCIE_TX1_N` | `224_TX3_N` | `N3` | PCIe lane 1 transmit negative |
| `PCIE_TX1_P` | `224_TX3_P` | `N4` | PCIe lane 1 transmit positive |
| `PCIE_PERST` | `B43_L8_N` | `AC11` | PCIe endpoint reset |

The supplied manual describes the connector as PCIe x2, compatible with PCIe
3.0 and PCIe 2.0 operation. Link speed, lane reversal, reference-clock mode,
reset polarity, and sideband wiring must be confirmed against the carrier
schematic and the endpoint being used.

### 7.3 CAN interfaces

The reference platform provides two CAN interfaces connected to the PS MIO
signals through SN65HVD232C transceivers.

![CAN reference](docs/board_manual/images/can_rs485-46.png)

*Figure 11 — CAN interface reference from the supplied manual.*

| Signal | PS signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PS_CAN1_TX` | `PS_MIO32` | `J16` | CAN channel 1 transmit |
| `PS_CAN1_RX` | `PS_MIO33` | `L16` | CAN channel 1 receive |
| `PS_CAN2_TX` | `PS_MIO39` | `H19` | CAN channel 2 transmit |
| `PS_CAN2_RX` | `PS_MIO38` | `H18` | CAN channel 2 receive |

### 7.4 RS-485 interfaces

The reference platform provides two RS-485 interfaces using MAX3485
transceivers. The data and direction-control signals are connected to PL I/O
in Banks 43 and 45.

![RS-485 reference](docs/board_manual/images/can_rs485-47.png)

*Figure 12 — RS-485 interface reference from the supplied manual.*

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `PL_485_TXD1` | `B43_L1_P` | `AG10` | Channel 1 transmit data |
| `PL_485_RXD1` | `B43_L1_N` | `AH10` | Channel 1 receive data |
| `PL_485_DE1` | `B45_L10_N` | `A10` | Channel 1 driver enable |
| `PL_485_TXD2` | `B43_L3_N` | `AH11` | Channel 2 transmit data |
| `PL_485_RXD2` | `B43_L3_P` | `AH12` | Channel 2 receive data |
| `PL_485_DE2` | `B45_L10_P` | `B11` | Channel 2 driver enable |

The RS-485 transceivers are half-duplex devices. Confirm the board-level
termination, fail-safe biasing, connector pin order, and enable polarity before
connecting an external bus.

### 7.5 MIPI camera interface

The reference carrier provides a 15-pin MIPI camera connector for a two-lane
camera module such as the OV5640/AN5641. The MIPI clock and data pairs are
routed to Bank 65 differential I/O. The camera control signals are routed to
Bank 43.

![MIPI camera reference](docs/board_manual/images/mipi-48.png)

*Figure 13 — MIPI camera interface reference from the supplied manual.*

| Signal | Bank signal | FPGA pin | Function |
| --- | --- | --- | --- |
| `MIPI_CLK_P` | `B65_L1_P` | `W8` | MIPI input clock positive |
| `MIPI_CLK_N` | `B65_L1_N` | `Y8` | MIPI input clock negative |
| `MIPI_LAN0_P` | `B65_L2_P` | `U9` | MIPI data lane 0 positive |
| `MIPI_LAN0_N` | `B65_L2_N` | `V9` | MIPI data lane 0 negative |
| `MIPI_LAN1_P` | `B65_L3_P` | `U8` | MIPI data lane 1 positive |
| `MIPI_LAN1_N` | `B65_L3_N` | `V8` | MIPI data lane 1 negative |
| `CAM_GPIO` | `B43_L4_P` | `AE10` | Camera GPIO control |
| `CAM_CLK` | `B43_L4_N` | `AF10` | Camera clock input |
| `CAM_SCL` | `B43_L11_P` | `Y9` | Camera I²C clock |
| `CAM_SDA` | `B43_L11_N` | `AA8` | Camera I²C data |

The supplied manual specifies 1.2 V for the Bank 65 MIPI differential signals
and 3.3 V for the Bank 43 control signals. It also identifies a carrier-board
jumper setting for the MIPI supply. Confirm the ALINX 4EV jumper position and
I/O voltage before connecting a camera or assigning XDC I/O standards.

| Interface | Typical device or function |
| --- | --- |
| M.2 | PCIe/NVMe storage |
| DisplayPort | Display output |
| USB 3.0 | Host ports through a USB hub |
| Ethernet | 10/100/1000M network interfaces |
| USB-UART | CP2102-based serial debug ports |
| MicroSD | Boot and removable storage |
| SFP | High-speed optical transceiver interfaces |
| PCIe | External high-speed expansion |
| CAN | Two CAN transceiver interfaces |
| RS-485 | Two half-duplex industrial serial interfaces |
| MIPI | Camera input connector |
| JTAG | FPGA/MPSoC programming and debug |
| RTC | 32.768 kHz clock and battery-backed timekeeping |
| EEPROM/temperature | I²C identification and temperature monitoring |
| LEDs/buttons | Power, configuration, user status, reset, and user input |
| Fan | FPGA-controlled cooling fan |

## 8. Power and electrical precautions

The reference manual specifies a 12 V carrier-board input and generated rails
for USB, Ethernet, SD, display, communication, and PL banks. The ALINX 4EV
power tree must be checked before applying power or changing a bank voltage.

Observe these rules:

1. Use the specified DC input voltage and current-rated supply.
2. Confirm the VCCO/VADJ setting before connecting FMC or MIPI hardware.
3. Keep Bank 65/66 voltage within the FPGA and board limits.
4. Never connect two active outputs together.
5. Use proper ESD protection when connecting HDMI, FMC, MIPI, PCIe, or SFP.
6. Do not change boot-mode switches while the board is powered.

## 9. Boot modes and programming

The reference platform provides boot-mode selection for JTAG, QSPI, SD, and
eMMC. The exact switch positions are board-revision dependent. Consult the
silkscreen and ALINX schematic rather than assuming the AXU5EV-P switch table
applies unchanged.

For this repository, the normal hardware-development flow is:

```bash
cd hdmi_tx                 # or another project directory
make build_hw
```

The Makefiles invoke Vivado 2025.1, synthesize and implement the selected
project, generate a bitstream, and export an XSA where configured.

## 10. Mechanical reference

![Board mechanical reference](docs/board_manual/images/dimensions-58.png)

*Figure 14 — Mechanical reference reproduced from the supplied manual. Confirm
the actual ALINX 4EV outline, mounting-hole dimensions, and connector placement
against the physical board revision.*

## 11. Repository constraint reference

The authoritative pin mappings used by the current FPGA projects are:

- [`alinx_4ev_master.xdc`](alinx_4ev_master.xdc)
- [`hdmi_rx/alinx_4ev.xdc`](hdmi_rx/hw/hdmi_rx.srcs/constrs_1/new/alinx_4ev.xdc)
- [`hdmi_passthourgh_pl/alinx_4ev.xdc`](hdmi_passthourgh_pl/hw/hdmi_passthourgh_pl.srcs/constrs_1/new/alinx_4ev.xdc)
- [`hdmi_tx/alinx_4ev.xdc`](hdmi_tx/hw/hdmi_tx.srcs/constrs_1/new/alinx_4ev.xdc)
- [`hdmi_out_pl_overlay/alinx_4ev.xdc`](hdmi_out_pl_overlay/hw/hdmi_out_pl_overlay.srcs/constrs_1/new/alinx_4ev.xdc)

When a conflict exists between this adaptation, the source PDF, a project XDC,
and the physical board, stop and verify the schematic and board revision before
applying power or building hardware.

