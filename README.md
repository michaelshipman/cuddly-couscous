# cuddly-couscous

This repository contains embedded firmware for the STM32WLE5JC microcontroller (ARM Cortex-M4 with a Sub-GHz radio).

## Overview

The firmware initializes the system clock, LPUART1 serial port, and Sub-GHz radio. In the main loop, it sends test messages and the current radio status over LPUART1.

## Repository Structure

- `Firmware/`: Main firmware source code, build scripts, and vendor libraries.
  - `components/core/`: System startup, clock setup, syscalls, and `main.c`.
  - `components/peripheral/`: Drivers for `usart` (LPUART1) and `radio` (Sub-GHz TCXO, calibration, and status).
  - `vendor/`: CMSIS and STM32WL HAL/LL driver libraries.
  - `lib/ff16/`: FatFs library.
  - `deploy/`: OpenOCD configuration (`openocd.cfg`).
  - `SConstruct`: SCons build configuration that outputs `build/program.elf` and `build/program.map`.
  - `deploy_to_pi_bench.sh`: Script that cleans, builds, and copies the firmware to `pi-bench.local`.
- `Reference/`: STMicroelectronics reference manuals for the STM32WL microcontroller and HAL/LL drivers.

## Build

Requirements:
- `arm-none-eabi-gcc`
- `scons`

To build the firmware:

```bash
cd Firmware
scons
```

This creates `Firmware/build/program.elf` and `Firmware/build/program.map`.

To clean the build outputs:

```bash
cd Firmware
scons -c
```

## Deploy

To build and copy the firmware to the test bench (`pi-bench.local`):

```bash
cd Firmware
./deploy_to_pi_bench.sh
```
