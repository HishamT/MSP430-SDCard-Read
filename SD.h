#ifndef SD_H
#define SD_H

#include <stdint.h>
#include <stdbool.h>

#define SD_BLOCK_LEN 512u

/* Callback used by streaming sector reads. Return false to report a consumer
 * error. The SD layer will still clock out the rest of the sector so the card
 * transaction finishes cleanly.
 */
typedef bool (*sd_byte_callback_t)(uint16_t offset, uint8_t value, void *context);

typedef enum {
  SD_OK = 0,
  SD_ERR_CMD0,
  SD_ERR_CMD8,
  SD_ERR_ACMD41,
  SD_ERR_CMD58,
  SD_ERR_CMD16,
  SD_ERR_READ_CMD,
  SD_ERR_READ_TOKEN,
  SD_ERR_CALLBACK
} sd_status_t;

void sd_spi_set_slow(void);
void sd_spi_set_fast(void);
bool sd_init(void);
bool sd_read_sector(uint32_t sector, sd_byte_callback_t callback, void *context);
bool sd_read_sector_range(uint32_t sector,
                          uint16_t start,
                          uint16_t length,
                          sd_byte_callback_t callback,
                          void *context);
sd_status_t sd_last_status(void);
bool sd_uses_block_addressing(void);

/* Compatibility wrappers kept for the original project API. New code should use
 * sd_init() and sd_read_sector().
 */
void SDDelay(uint16_t cycles);
void CMD(uint8_t command_index, uint32_t argument, uint8_t crc);
void SDReset(void);
void SDCMD8(void);
void SDOCR(void);
void SDInit(void);
void send_CSD(void);
void read(uint32_t address);
void hello(void);

#endif
