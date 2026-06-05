#include "msp430_compat.h"
#include <stdint.h>
#include <stdbool.h>
#include "SD.h"

#define SD_CS_BIT BIT4
#define SD_DUMMY  0xFFu

#define CMD0      0u
#define CMD8      8u
#define CMD9      9u
#define CMD16     16u
#define CMD17     17u
#define CMD55     55u
#define CMD58     58u
#define ACMD41    41u

#define R1_IDLE_STATE       0x01u
#define R1_ILLEGAL_COMMAND  0x04u

#define READ_START_TOKEN    0xFEu

static sd_status_t g_last_status = SD_OK;
static bool g_block_addressing = false;

static void cs_high(void) {
  P1OUT |= SD_CS_BIT;
}

static void cs_low(void) {
  P1OUT &= ~SD_CS_BIT;
}

static uint8_t spi_transfer(uint8_t value) {
  while (!(IFG2 & UCB0TXIFG));
  UCB0TXBUF = value;
  while (UCB0STAT & UCBUSY);
  return UCB0RXBUF;
}

void sd_spi_set_slow(void) {
  UCB0CTL1 |= UCSWRST;
  UCB0BR0 = 4;      /* 1 MHz SMCLK / 4 = 250 kHz, safe for card init. */
  UCB0BR1 = 0;
  UCB0CTL1 &= ~UCSWRST;
}

void sd_spi_set_fast(void) {
  UCB0CTL1 |= UCSWRST;
  UCB0BR0 = 1;      /* 1 MHz SMCLK after init. */
  UCB0BR1 = 0;
  UCB0CTL1 &= ~UCSWRST;
}

void SDDelay(uint16_t cycles) {
  while (cycles--) {
    spi_transfer(SD_DUMMY);
  }
}

static bool wait_not_busy(uint16_t attempts) {
  while (attempts--) {
    if (spi_transfer(SD_DUMMY) == SD_DUMMY) {
      return true;
    }
  }

  return false;
}

static uint8_t sd_command(uint8_t command, uint32_t argument, uint8_t crc) {
  uint8_t response;

  cs_high();
  spi_transfer(SD_DUMMY);
  cs_low();

  if (!wait_not_busy(50000u)) {
    return 0xFFu;
  }

  spi_transfer(0x40u | command);
  spi_transfer((uint8_t)(argument >> 24));
  spi_transfer((uint8_t)(argument >> 16));
  spi_transfer((uint8_t)(argument >> 8));
  spi_transfer((uint8_t)argument);
  spi_transfer(crc);

  for (uint8_t i = 0; i < 10u; i++) {
    response = spi_transfer(SD_DUMMY);
    if ((response & 0x80u) == 0u) {
      return response;
    }
  }

  return 0xFFu;
}

static uint8_t sd_acmd(uint8_t command, uint32_t argument) {
  uint8_t response = sd_command(CMD55, 0u, 0xFFu);

  if (response > R1_IDLE_STATE) {
    return response;
  }

  return sd_command(command, argument, 0xFFu);
}

static bool wait_read_token(void) {
  for (uint16_t i = 0; i < 65535u; i++) {
    if (spi_transfer(SD_DUMMY) == READ_START_TOKEN) {
      return true;
    }
  }

  return false;
}

bool sd_init(void) {
  uint8_t response;
  uint8_t ocr0;
  bool v2_card = false;

  g_last_status = SD_OK;
  g_block_addressing = false;

  sd_spi_set_slow();
  cs_high();

  /* SD cards require at least 74 clocks with CS high and MOSI high before CMD0. */
  for (uint8_t i = 0; i < 10u; i++) {
    spi_transfer(SD_DUMMY);
  }

  response = sd_command(CMD0, 0u, 0x95u);
  if (response != R1_IDLE_STATE) {
    g_last_status = SD_ERR_CMD0;
    cs_high();
    return false;
  }

  response = sd_command(CMD8, 0x000001AAu, 0x87u);
  if (response == R1_IDLE_STATE) {
    uint8_t r7[4];

    for (uint8_t i = 0; i < 4u; i++) {
      r7[i] = spi_transfer(SD_DUMMY);
    }

    if (r7[2] != 0x01u || r7[3] != 0xAAu) {
      g_last_status = SD_ERR_CMD8;
      cs_high();
      return false;
    }

    v2_card = true;
  } else if (response & R1_ILLEGAL_COMMAND) {
    v2_card = false;
  } else {
    g_last_status = SD_ERR_CMD8;
    cs_high();
    return false;
  }

  for (uint16_t i = 0; i < 60000u; i++) {
    response = sd_acmd(ACMD41, v2_card ? 0x40000000u : 0u);
    if (response == 0u) {
      break;
    }
  }

  if (response != 0u) {
    g_last_status = SD_ERR_ACMD41;
    cs_high();
    return false;
  }

  response = sd_command(CMD58, 0u, 0xFFu);
  if (response != 0u) {
    g_last_status = SD_ERR_CMD58;
    cs_high();
    return false;
  }

  ocr0 = spi_transfer(SD_DUMMY);
  spi_transfer(SD_DUMMY);
  spi_transfer(SD_DUMMY);
  spi_transfer(SD_DUMMY);

  g_block_addressing = v2_card && ((ocr0 & 0x40u) != 0u);

  if (!g_block_addressing) {
    response = sd_command(CMD16, SD_BLOCK_LEN, 0xFFu);
    if (response != 0u) {
      g_last_status = SD_ERR_CMD16;
      cs_high();
      return false;
    }
  }

  cs_high();
  spi_transfer(SD_DUMMY);
  sd_spi_set_fast();
  return true;
}

bool sd_read_sector(uint32_t sector, sd_byte_callback_t callback, void *context) {
  uint32_t address = g_block_addressing ? sector : (sector * SD_BLOCK_LEN);
  bool callback_ok = true;

  if (sd_command(CMD17, address, 0xFFu) != 0u) {
    g_last_status = SD_ERR_READ_CMD;
    cs_high();
    return false;
  }

  if (!wait_read_token()) {
    g_last_status = SD_ERR_READ_TOKEN;
    cs_high();
    return false;
  }

  for (uint16_t offset = 0; offset < SD_BLOCK_LEN; offset++) {
    uint8_t value = spi_transfer(SD_DUMMY);

    if (callback != 0 && !callback(offset, value, context)) {
      callback_ok = false;
    }
  }

  /* Discard CRC16. */
  spi_transfer(SD_DUMMY);
  spi_transfer(SD_DUMMY);
  cs_high();
  spi_transfer(SD_DUMMY);

  if (!callback_ok) {
    g_last_status = SD_ERR_CALLBACK;
    return false;
  }

  g_last_status = SD_OK;
  return true;
}

typedef struct {
  uint16_t start;
  uint16_t end;
  sd_byte_callback_t callback;
  void *context;
} range_context_t;

static bool range_callback(uint16_t offset, uint8_t value, void *context) {
  range_context_t *range = (range_context_t *)context;

  if (offset < range->start || offset >= range->end) {
    return true;
  }

  return range->callback((uint16_t)(offset - range->start), value, range->context);
}

bool sd_read_sector_range(uint32_t sector,
                          uint16_t start,
                          uint16_t length,
                          sd_byte_callback_t callback,
                          void *context) {
  range_context_t range;

  if (start >= SD_BLOCK_LEN || length == 0u || (start + length) > SD_BLOCK_LEN) {
    return false;
  }

  range.start = start;
  range.end = (uint16_t)(start + length);
  range.callback = callback;
  range.context = context;

  return sd_read_sector(sector, range_callback, &range);
}

sd_status_t sd_last_status(void) {
  return g_last_status;
}

bool sd_uses_block_addressing(void) {
  return g_block_addressing;
}

/* Original API compatibility wrappers. */
void CMD(uint8_t command_index, uint32_t argument, uint8_t crc) {
  (void)sd_command(command_index, argument, crc);
}

void SDReset(void) {
  (void)sd_command(CMD0, 0u, 0x95u);
}

void SDCMD8(void) {
  (void)sd_command(CMD8, 0x000001AAu, 0x87u);
  for (uint8_t i = 0; i < 4u; i++) {
    spi_transfer(SD_DUMMY);
  }
}

void SDOCR(void) {
  (void)sd_command(CMD58, 0u, 0xFFu);
  for (uint8_t i = 0; i < 4u; i++) {
    spi_transfer(SD_DUMMY);
  }
}

void SDInit(void) {
  (void)sd_init();
}

static bool uart_byte_callback(uint16_t offset, uint8_t value, void *context) {
  (void)offset;
  (void)context;

  while (!(IFG2 & UCA0TXIFG));
  UCA0TXBUF = value;
  while (UCA0STAT & UCBUSY);
  return true;
}

void send_CSD(void) {
  (void)sd_command(CMD9, 0u, 0xFFu);
}

void read(uint32_t address) {
  (void)sd_read_sector(address, uart_byte_callback, 0);
}

void hello(void) {
  static const char text[] = "Enter the name of the file...\r\n\n";

  for (uint8_t i = 0; text[i] != '\0'; i++) {
    while (!(IFG2 & UCA0TXIFG));
    UCA0TXBUF = (uint8_t)text[i];
    while (UCA0STAT & UCBUSY);
  }
}
