# SD Card SPI Protocol Notes

SD cards can operate in SPI mode after reset. The host communicates by sending 6-byte command packets and reading response bytes from the card.

## Startup clocks

Before CMD0, the host should provide at least 74 clock cycles with chip select high and MOSI high. This project sends ten `0xFF` bytes, which provides 80 clocks.

## Command packet format

Each SD command packet is six bytes:

```text
Byte 0: 0x40 | command_index
Byte 1: argument[31:24]
Byte 2: argument[23:16]
Byte 3: argument[15:8]
Byte 4: argument[7:0]
Byte 5: CRC/end bit
```

CMD0 and CMD8 require valid CRC values in SPI mode. After initialization, most cards ignore CRC unless CRC checking is enabled.

## Initialization sequence

The fixed driver uses this initialization flow:

1. Send startup clocks with CS high.
2. Send CMD0 to enter idle state.
3. Send CMD8 to detect SD v2 cards and validate the voltage/check pattern.
4. Repeatedly send CMD55 + ACMD41 until the card leaves idle state.
5. Send CMD58 to read OCR.
6. Use the OCR CCS bit to determine SDHC/SDXC block addressing.
7. For SDSC cards, send CMD16 to set the block length to 512 bytes.
8. Increase SPI speed after initialization.

## Important commands

| Command | Purpose |
|---|---|
| CMD0 | Reset card and enter idle state |
| CMD8 | Check SD version and voltage range |
| CMD16 | Set block length for SDSC cards |
| CMD17 | Read one block |
| CMD55 | Prefix for application-specific commands |
| ACMD41 | Initialize SD card |
| CMD58 | Read OCR register |

## Data token

For a successful single-block read, the card eventually returns the data token:

```text
0xFE
```

After the token, the card sends 512 bytes of data and two CRC bytes.

## Addressing modes

SDHC and SDXC cards use block addressing for CMD17. SDSC cards use byte addressing.

The driver stores this distinction internally and converts sector numbers when needed.

## Why timeouts matter

Hardware can fail or respond unexpectedly. A robust embedded driver should avoid unbounded waits. This project uses bounded loops for command responses and data-token waits so the firmware can fail gracefully instead of hanging forever.
