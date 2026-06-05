# GitHub Setup Notes

Suggested repository name:

```text
msp430-spi-sdcard-driver
```

Suggested repository description:

```text
Bare-metal MSP430G2553 SD card driver over SPI with minimal read-only FAT32 support under 512-byte RAM constraints.
```

Suggested topics:

```text
msp430
embedded-c
spi
sd-card
fat32
bare-metal
microcontroller
driver-development
```

Suggested initial commits:

```bash
git init
git add README.md LICENSE .gitignore .gitattributes
git commit -m "Add project overview"

git add main.c SD.c SD.h FAT.c FAT.h msp430_compat.h Makefile
git commit -m "Add MSP430 SD card driver source"

git add docs CONTRIBUTING.md
git commit -m "Add project documentation"
```
