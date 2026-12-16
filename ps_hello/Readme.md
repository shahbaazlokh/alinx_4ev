# ALINX 4EV Zynq UltraScale+ MPSoC Project

This project targets the ALINX 4EV board using a Zynq UltraScale+ EV device:

- Device: `xczu4ev-sfvc784-1-i`
- Vivado: 2025.1
- Hardware top: `design_1_wrapper`
- Block design: `design_1.bd`
- Processor: `psu_cortexa53_0`

## Hardware

The Vivado design contains the configured Zynq UltraScale+ processing system. Generated outputs are:

```text
xsa/alinx_4ev_top.xsa
hw/ps_hello.runs/impl_1/alinx_4ev_top.bit
```

The XSA is the exported hardware platform file.

## Make targets

Run these commands from the `ps_hello` project directory:

```bash
make build_hw
```

## Repository policy

Tracked files include the Vivado sources and project scripts. Generated Vivado state, logs, and build products are excluded through `.gitignore`.
