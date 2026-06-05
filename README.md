# MSP430 SPI SD Card Driver

A bare-metal embedded C project that implements SD card communication over SPI on the MSP430G2553, with basic read-only FAT32 file access.

This project demonstrates how an SD card can be initialized, commanded, and read without using an operating system or filesystem library. It focuses on register-level SPI communication, SD command packets, sector reads, FAT32 metadata parsing, and memory-constrained design on a microcontroller with only 512 bytes of RAM.

> Status: educational driver-development project. The fixed version improves SD initialization, error handling, and FAT32 parsing, but it is still intentionally small and not a complete production filesystem stack.

## Why this project is interesting

An SD card sector is 512 bytes. The MSP430G2553 also has only 512 bytes of RAM. A typical SD/FAT implementation would allocate a full sector buffer, but that is not practical here.

This project uses streaming sector reads instead: bytes are processed as they arrive from the SD card. That design keeps RAM usage low while still allowing the code to parse boot sectors, directory entries, FAT entries, and file contents.

## Features

- Bare-metal MSP430G2553 SPI setup using direct register access
- SD card SPI-mode initialization using CMD0, CMD8, CMD55/ACMD41, and CMD58
- SDHC/SDSC addressing detection
- CMD16 block-length configuration for SDSC cards
- Timeout-based command and data-token waits
- Single-sector reads using CMD17
- Streaming sector callback API to avoid a 512-byte RAM buffer
- FAT32 boot-sector parsing
- Superfloppy and first-partition MBR layout support
- Root-directory 8.3 filename lookup
- Basic FAT cluster-chain traversal for multi-cluster reads
- UART output demo for printing a file from the SD card
- GCC build support through a repository-level `Makefile`

## Hardware target

This project targets the **MSP430G2553**.

Assumed connections:

| MSP430G2553 pin | Function | SD card module |
|---|---|---|
| P1.4 | Chip select | CS |
| P1.5 | SPI clock | SCK |
| P1.6 | SPI MISO | MISO |
| P1.7 | SPI MOSI | MOSI |
| P1.1 | UART RX | Debug UART RX, optional |
| P1.2 | UART TX | Debug UART TX |
| 3.3 V | Power | VCC |
| GND | Ground | GND |

Use **3.3 V logic**. Do not connect a bare SD card or non-level-shifted SD card module to 5 V signals.

## Demo behavior

`main.c` performs this sequence:

1. Configure the MSP430 clock, GPIO, UART, and SPI peripherals.
2. Initialize the SD card in SPI mode.
3. Mount a FAT32 volume.
4. Search the root directory for a file named `HI`.
5. Print the file contents over UART at 9600 baud.
6. Blink the status LED.

To read a different file, change the call in `main.c`:

```c
fat_find_83(&volume, "HI", &file)
```

Examples:

```c
fat_find_83(&volume, "README.TXT", &file);
fat_find_83(&volume, "DATA.CSV", &file);
```

Only short 8.3 filenames are supported by this demo.

## Repository layout

```text
.
├── main.c              Application entry point and hardware setup
├── SD.c                SD-over-SPI command and sector-read implementation
├── SD.h                SD driver interface
├── msp430_compat.h     MSP430 GCC device-header wrapper
├── FAT.c               Minimal read-only FAT32 implementation
├── FAT.h               FAT32 data structures and API
├── Makefile            MSP430 GCC build file
├── docs/
│   ├── architecture.md
│   ├── build-and-run.md
│   ├── gcc-build.md
│   ├── limitations.md
│   ├── protocol-notes.md
│   ├── roadmap.md
│   └── wiring.md
├── LICENSE
└── .gitignore
```


## Building with GCC

The repository includes a `Makefile` for MSP430 GCC:

```bash
make
```

By default, the Makefile uses `msp430-elf-gcc` and targets `msp430g2553`. For older MSPGCC toolchains that use `msp430-gcc`, run:

```bash
make TOOLCHAIN_PREFIX=msp430
```

Build products are written to `build/`. See [`docs/gcc-build.md`](docs/gcc-build.md) for flashing and toolchain details.

## Core APIs

The SD layer exposes a streaming sector-read API:

```c
typedef bool (*sd_byte_callback_t)(uint16_t offset, uint8_t value, void *context);

bool sd_init(void);
bool sd_read_sector(uint32_t sector, sd_byte_callback_t callback, void *context);
bool sd_read_sector_range(uint32_t sector,
                          uint16_t start,
                          uint16_t length,
                          sd_byte_callback_t callback,
                          void *context);
```

The FAT layer builds on that API:

```c
bool fat_mount(FAT32Volume *volume);
bool fat_find_83(FAT32Volume *volume, const char *name, FATFile *file);
bool fat_print_file_uart(FAT32Volume *volume, const FATFile *file);
uint32_t fat_cluster_to_sector(const FAT32Volume *volume, uint32_t cluster);
```

## Skills demonstrated

This project demonstrates:

- Embedded C programming
- Register-level peripheral configuration
- SPI bus communication
- SD card command-frame construction
- Timeout-based hardware polling
- Filesystem metadata parsing
- FAT32 cluster-to-sector translation
- Memory-constrained design
- Modular driver organization
- Hardware-oriented debugging

## Current limitations

This is a compact educational implementation, not a complete SD/FAT library.

Major limitations:

- FAT32 only
- Read-only
- Root-directory file lookup only
- Short 8.3 filenames only
- Long filename entries are skipped
- No write support
- No subdirectory traversal
- No full partition-table scan beyond the first partition entry
- No data-block CRC validation
- No automated hardware test harness included

See [`docs/limitations.md`](docs/limitations.md) for more detail.

## Documentation

- [`docs/architecture.md`](docs/architecture.md): module boundaries and design decisions
- [`docs/build-and-run.md`](docs/build-and-run.md): build, flash, and demo instructions
- [`docs/protocol-notes.md`](docs/protocol-notes.md): SD card SPI protocol summary
- [`docs/wiring.md`](docs/wiring.md): hardware wiring assumptions
- [`docs/limitations.md`](docs/limitations.md): known limitations and tradeoffs
- [`docs/roadmap.md`](docs/roadmap.md): suggested future improvements

## License

MIT License. See [`LICENSE`](LICENSE).
