# Building with MSP430 GCC

This repository includes a `Makefile` for building the demo with an MSP430 GCC toolchain.

## Expected toolchain

The default Makefile command names use the newer TI/MSP430 ELF toolchain style:

```bash
msp430-elf-gcc
msp430-elf-objcopy
msp430-elf-objdump
msp430-elf-size
```

Older MSPGCC installations may use names like `msp430-gcc`. In that case, build with:

```bash
make TOOLCHAIN_PREFIX=msp430
```

## Build

From the repository root:

```bash
make
```

The build outputs are written to `build/`:

```text
build/msp430-spi-sdcard-driver.elf
build/msp430-spi-sdcard-driver.hex
build/msp430-spi-sdcard-driver.map
```

## Select the target MCU

The default MCU is the MSP430G2553:

```make
MCU ?= msp430g2553
```

To override it from the command line:

```bash
make MCU=msp430g2553
```

The Makefile passes this value to GCC using:

```bash
-mmcu=msp430g2553
```

That option selects the correct linker script, startup code, and device definitions through `<msp430.h>`.

## Flashing

If `mspdebug` is installed and configured, try:

```bash
make flash
```

The default backend is `tilib`:

```bash
make flash MSPDEBUG_DRIVER=tilib
```

Some LaunchPad setups use the older `rf2500` backend:

```bash
make flash MSPDEBUG_DRIVER=rf2500
```

## Clean

```bash
make clean
```

## Device header

The source files include `msp430_compat.h`, which wraps the standard MSP430 GCC device header:

```c
#include <msp430.h>
```

The target device is selected by the Makefile using the `-mmcu` option.
