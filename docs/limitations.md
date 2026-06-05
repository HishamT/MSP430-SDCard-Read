# Limitations

This project is an educational embedded systems project, not a full production SD/FAT driver.

## Filesystem limitations

The FAT implementation is intentionally small. It currently supports:

- FAT32 only
- read-only access
- root-directory lookup
- short 8.3 filenames
- basic FAT cluster-chain traversal

It does not currently support:

- FAT12 or FAT16
- long file names
- subdirectories
- writing files
- creating files
- deleting files
- updating FAT tables
- scanning multiple partitions
- recovering from corrupted filesystem structures

## SD protocol limitations

The SD layer handles the standard SPI initialization path for common SD cards, but it is still a compact implementation.

Notable limitations:

- no data-block CRC validation
- no multi-block read optimization
- no write commands
- no card-detect pin handling
- no retry policy beyond initialization polling
- no detailed error reporting over UART beyond high-level failure messages

## Testing limitations

The project is designed for real hardware validation. This repository does not currently include:

- a simulator test harness
- mocked SPI transaction tests
- automated FAT image tests
- continuous integration build checks

## Hardware constraints

The MSP430G2553 has only 512 bytes of RAM. This project avoids a full 512-byte sector buffer by processing bytes as they stream in from the card. That makes the implementation more memory-efficient, but it also makes parsing logic more stateful and harder to generalize.
