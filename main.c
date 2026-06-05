#include "msp430_compat.h"
#include <stdint.h>
#include <stdbool.h>
#include "SD.h"
#include "FAT.h"

#define LED_BIT BIT0
#define CS_BIT  BIT4

static void uart_write(uint8_t value) {
  while (!(IFG2 & UCA0TXIFG));
  UCA0TXBUF = value;
  while (UCA0STAT & UCBUSY);
}

static void uart_write_string(const char *text) {
  while (*text != '\0') {
    uart_write((uint8_t)*text++);
  }
}

static void configure_clock(void) {
  BCSCTL1 = CALBC1_1MHZ;
  DCOCTL = CALDCO_1MHZ;
}

static void configure_gpio(void) {
  P1DIR |= LED_BIT | CS_BIT;
  P1OUT |= CS_BIT;
  P1OUT &= ~LED_BIT;
}

static void configure_uart(void) {
  P1SEL |= BIT1 | BIT2;
  P1SEL2 |= BIT1 | BIT2;

  UCA0CTL1 |= UCSWRST;
  UCA0CTL1 |= UCSSEL_2;
  UCA0BR0 = 104;       /* 9600 baud at 1 MHz SMCLK. */
  UCA0BR1 = 0;
  UCA0MCTL = UCBRS0;
  UCA0CTL1 &= ~UCSWRST;
}

static void configure_spi(void) {
  P1SEL |= BIT5 | BIT6 | BIT7;
  P1SEL2 |= BIT5 | BIT6 | BIT7;

  UCB0CTL1 |= UCSWRST;
  UCB0CTL0 = UCCKPH | UCMSB | UCMST | UCSYNC; /* SPI mode 0-ish: sample on first edge. */
  UCB0CTL1 = UCSWRST | UCSSEL_2;
  UCB0BR0 = 4;
  UCB0BR1 = 0;
  UCB0CTL1 &= ~UCSWRST;
}

int main(void) {
  FAT32Volume volume;
  FATFile file;

  WDTCTL = WDTPW | WDTHOLD;

  configure_clock();
  configure_gpio();
  configure_uart();
  configure_spi();

  __delay_cycles(100000);
  uart_write_string("MSP430 SD/FAT32 demo\r\n");

  if (!sd_init()) {
    uart_write_string("SD init failed\r\n");
    while (1) {
      P1OUT ^= LED_BIT;
      __delay_cycles(250000);
    }
  }

  uart_write_string("SD init OK\r\n");

  if (!fat_mount(&volume)) {
    uart_write_string("FAT32 mount failed\r\n");
    while (1) {
      P1OUT ^= LED_BIT;
      __delay_cycles(250000);
    }
  }

  uart_write_string("FAT32 mount OK\r\n");

  if (!fat_find_83(&volume, "HI", &file)) {
    uart_write_string("File not found: HI\r\n");
    while (1) {
      P1OUT ^= LED_BIT;
      __delay_cycles(250000);
    }
  }

  uart_write_string("--- HI ---\r\n");
  if (!fat_print_file_uart(&volume, &file)) {
    uart_write_string("\r\nFile read failed\r\n");
  }
  uart_write_string("\r\n--- done ---\r\n");

  while (1) {
    P1OUT ^= LED_BIT;
    __delay_cycles(1000000);
  }
}
