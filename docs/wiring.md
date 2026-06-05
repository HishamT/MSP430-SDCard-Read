# Wiring

Example wiring for an MSP430G2553 connected to an SD card module over SPI.

| MSP430G2553 pin | Function | SD card module |
|---|---|---|
| P1.4 | Chip select | CS |
| P1.5 | SPI clock | SCK |
| P1.6 | SPI MISO | MISO |
| P1.7 | SPI MOSI | MOSI |
| P1.1 | UART RX | Optional debug UART RX |
| P1.2 | UART TX | Debug UART TX |
| P1.0 | Status LED | LaunchPad LED |
| 3.3 V | Power | VCC |
| GND | Ground | GND |

## Electrical notes

SD cards are 3.3 V devices. Do not drive a bare SD card with 5 V signals.

Some SD card breakout boards include level shifting and regulators; others do not. Confirm the module's schematic before connecting it to the MSP430.

## SPI mode

The project configures the MSP430 USCI SPI peripheral using:

```c
UCB0CTL0 = UCCKPH | UCMSB | UCMST | UCSYNC;
```

Verify SPI clock polarity/phase against your board and SD module if you see unreliable reads.
