# Build and Run

## Toolchain

This repository is set up for MSP430 GCC using the included `Makefile`.

For detailed GCC instructions, see [`gcc-build.md`](gcc-build.md).

If creating a project manually, compile these source files:

```text
main.c
SD.c
FAT.c
```

and include these headers:

```text
SD.h
FAT.h
msp430_compat.h
```

## Hardware setup

Wire the SD card module to the MSP430G2553 SPI pins described in [`wiring.md`](wiring.md).

Use a 3.3 V SD card module or proper level shifting.

## Build

From the repository root:

```bash
make
```

For older MSPGCC toolchains that use `msp430-gcc` instead of `msp430-elf-gcc`:

```bash
make TOOLCHAIN_PREFIX=msp430
```

## Flash

If `mspdebug` is installed and configured:

```bash
make flash
```

Some LaunchPad setups may need a different backend:

```bash
make flash MSPDEBUG_DRIVER=rf2500
```

## SD card preparation

The demo expects a FAT32-formatted SD card.

For the default demo, place a short 8.3 filename named `HI` in the root directory. The file should contain plain text so it can be viewed over UART.

You can also modify `main.c` to search for another 8.3 name:

```c
fat_find_83(&volume, "README.TXT", &file);
```

## UART output

The demo configures UART for 9600 baud with a 1 MHz SMCLK.

Expected messages include:

```text
MSP430 SD/FAT32 demo
SD init OK
FAT32 mount OK
--- HI ---
...
--- done ---
```

If initialization or mount fails, the firmware prints an error message and blinks the status LED.

## Notes

This package was source-reviewed but not hardware-validated in this environment. Validate timing, pin mapping, and SD module electrical behavior on the target board.
