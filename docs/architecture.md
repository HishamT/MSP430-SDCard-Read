# Architecture

This project is organized into three layers:

```text
Application layer
  main.c

Filesystem layer
  FAT.c / FAT.h

Block-device layer
  SD.c / SD.h

Hardware
  MSP430G2553 USCI SPI peripheral, GPIO chip select, UART output
```

## Application layer

`main.c` owns board setup and demo behavior:

- stops the watchdog
- configures the 1 MHz DCO clock
- configures GPIO pins
- configures UART at 9600 baud
- configures SPI
- initializes the SD card
- mounts FAT32
- finds a file
- prints the file over UART

The application intentionally stays small so the driver and filesystem code are easier to inspect.

## SD-over-SPI layer

`SD.c` handles the block-device protocol:

- chip-select control
- SPI byte transfers
- SD command packet construction
- command-response waits
- CMD0/CMD8/CMD55/ACMD41/CMD58 initialization
- SDHC/SDSC address conversion
- CMD17 single-sector reads
- streaming sector callbacks

The key design decision is that `sd_read_sector()` does not require the caller to pass a 512-byte buffer. Instead, the caller provides a callback that receives one byte at a time:

```c
bool sd_read_sector(uint32_t sector, sd_byte_callback_t callback, void *context);
```

This keeps RAM usage low on the MSP430G2553.

## FAT32 layer

`FAT.c` parses enough FAT32 metadata to support a read-only demo:

- boot-sector signature
- bytes per sector
- sectors per cluster
- reserved sector count
- number of FATs
- FAT size
- root-directory cluster
- first data sector
- 8.3 root-directory entries
- FAT cluster-chain traversal

The filesystem layer also uses streaming callbacks. It extracts only the fields it needs from each sector instead of storing a complete sector in RAM.

## Compatibility wrappers

The fixed version includes compatibility wrappers for names used by the original project:

```c
SDInit();
MBR();
search();
block();
PRINT();
```

New code should prefer the explicit APIs:

```c
sd_init();
fat_mount();
fat_find_83();
fat_print_file_uart();
```

## Memory model

The MSP430G2553 has 512 bytes of RAM, which is the same size as one SD card sector. Because of that, this project avoids a conventional full-sector buffer.

Instead of this:

```c
uint8_t sector[512];
```

it uses this pattern:

```c
bool callback(uint16_t offset, uint8_t value, void *context) {
  /* consume selected bytes as they stream from the card */
  return true;
}
```

This makes the code more constrained than a desktop or larger-MCU implementation, but it highlights the memory tradeoffs common in small embedded systems.
