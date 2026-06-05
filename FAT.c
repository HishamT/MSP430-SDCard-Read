#include "msp430_compat.h"
#include <stdint.h>
#include <stdbool.h>
#include "SD.h"
#include "FAT.h"

#define FAT_ENTRY_SIZE        4u
#define FAT32_EOC             0x0FFFFFF8u
#define FAT32_MASK            0x0FFFFFFFu
#define FAT_ATTR_LONG_NAME    0x0Fu
#define FAT_ATTR_VOLUME_ID    0x08u
#define FAT_ATTR_DIRECTORY    0x10u

static FAT32Volume g_volume;

static uint16_t le16(const uint8_t *p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t le32(const uint8_t *p) {
  return (uint32_t)p[0] |
         ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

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

typedef struct {
  uint8_t bytes_per_sector[2];
  uint8_t sectors_per_cluster;
  uint8_t reserved_sector_count[2];
  uint8_t number_of_fats;
  uint8_t fat_size_16[2];
  uint8_t fat_size_32[4];
  uint8_t root_cluster[4];
  uint8_t signature[2];
} boot_context_t;

static bool boot_callback(uint16_t offset, uint8_t value, void *context) {
  boot_context_t *boot = (boot_context_t *)context;

  switch (offset) {
    case 0x0B: boot->bytes_per_sector[0] = value; break;
    case 0x0C: boot->bytes_per_sector[1] = value; break;
    case 0x0D: boot->sectors_per_cluster = value; break;
    case 0x0E: boot->reserved_sector_count[0] = value; break;
    case 0x0F: boot->reserved_sector_count[1] = value; break;
    case 0x10: boot->number_of_fats = value; break;
    case 0x16: boot->fat_size_16[0] = value; break;
    case 0x17: boot->fat_size_16[1] = value; break;
    case 0x24: boot->fat_size_32[0] = value; break;
    case 0x25: boot->fat_size_32[1] = value; break;
    case 0x26: boot->fat_size_32[2] = value; break;
    case 0x27: boot->fat_size_32[3] = value; break;
    case 0x2C: boot->root_cluster[0] = value; break;
    case 0x2D: boot->root_cluster[1] = value; break;
    case 0x2E: boot->root_cluster[2] = value; break;
    case 0x2F: boot->root_cluster[3] = value; break;
    case 0x1FE: boot->signature[0] = value; break;
    case 0x1FF: boot->signature[1] = value; break;
    default: break;
  }

  return true;
}

static bool parse_boot_sector(uint32_t lba, FAT32Volume *volume) {
  boot_context_t boot = {0};
  uint16_t bytes_per_sector;
  uint16_t reserved_sector_count;
  uint16_t fat_size_16;
  uint32_t fat_size_32;

  if (!sd_read_sector(lba, boot_callback, &boot)) {
    return false;
  }

  if (boot.signature[0] != 0x55u || boot.signature[1] != 0xAAu) {
    return false;
  }

  bytes_per_sector = le16(boot.bytes_per_sector);
  reserved_sector_count = le16(boot.reserved_sector_count);
  fat_size_16 = le16(boot.fat_size_16);
  fat_size_32 = le32(boot.fat_size_32);

  if (bytes_per_sector != SD_BLOCK_LEN ||
      boot.sectors_per_cluster == 0u ||
      reserved_sector_count == 0u ||
      boot.number_of_fats == 0u ||
      fat_size_16 != 0u ||
      fat_size_32 == 0u) {
    return false;
  }

  volume->partition_lba = lba;
  volume->fat_begin_lba = lba + reserved_sector_count;
  volume->fat_size_sectors = fat_size_32;
  volume->number_of_fats = boot.number_of_fats;
  volume->sectors_per_cluster = boot.sectors_per_cluster;
  volume->root_cluster = le32(boot.root_cluster);
  volume->first_data_sector = volume->fat_begin_lba +
                              ((uint32_t)volume->number_of_fats * volume->fat_size_sectors);
  volume->mounted = true;

  return volume->root_cluster >= 2u;
}

typedef struct {
  uint8_t partition_type;
  uint8_t first_lba[4];
  uint8_t signature[2];
} mbr_context_t;

static bool mbr_callback(uint16_t offset, uint8_t value, void *context) {
  mbr_context_t *mbr = (mbr_context_t *)context;

  switch (offset) {
    case 0x1BE + 4: mbr->partition_type = value; break;
    case 0x1BE + 8: mbr->first_lba[0] = value; break;
    case 0x1BE + 9: mbr->first_lba[1] = value; break;
    case 0x1BE + 10: mbr->first_lba[2] = value; break;
    case 0x1BE + 11: mbr->first_lba[3] = value; break;
    case 0x1FE: mbr->signature[0] = value; break;
    case 0x1FF: mbr->signature[1] = value; break;
    default: break;
  }

  return true;
}

bool fat_mount(FAT32Volume *volume) {
  mbr_context_t mbr = {0};
  uint32_t first_lba;

  if (parse_boot_sector(0u, volume)) {
    return true;
  }

  if (!sd_read_sector(0u, mbr_callback, &mbr)) {
    return false;
  }

  if (mbr.signature[0] != 0x55u || mbr.signature[1] != 0xAAu) {
    return false;
  }

  first_lba = le32(mbr.first_lba);
  if (first_lba == 0u || mbr.partition_type == 0u) {
    return false;
  }

  return parse_boot_sector(first_lba, volume);
}

uint32_t fat_cluster_to_sector(const FAT32Volume *volume, uint32_t cluster) {
  return volume->first_data_sector + ((cluster - 2u) * volume->sectors_per_cluster);
}

typedef struct {
  uint16_t wanted_offset;
  uint8_t bytes[4];
} fat_entry_context_t;

static bool fat_entry_callback(uint16_t offset, uint8_t value, void *context) {
  fat_entry_context_t *entry = (fat_entry_context_t *)context;

  if (offset >= entry->wanted_offset && offset < (entry->wanted_offset + 4u)) {
    entry->bytes[offset - entry->wanted_offset] = value;
  }

  return true;
}

static bool fat_next_cluster(FAT32Volume *volume, uint32_t cluster, uint32_t *next_cluster) {
  uint32_t fat_offset = cluster * FAT_ENTRY_SIZE;
  uint32_t sector = volume->fat_begin_lba + (fat_offset / SD_BLOCK_LEN);
  fat_entry_context_t entry;

  entry.wanted_offset = (uint16_t)(fat_offset % SD_BLOCK_LEN);
  entry.bytes[0] = 0u;
  entry.bytes[1] = 0u;
  entry.bytes[2] = 0u;
  entry.bytes[3] = 0u;

  if (!sd_read_sector(sector, fat_entry_callback, &entry)) {
    return false;
  }

  *next_cluster = le32(entry.bytes) & FAT32_MASK;
  return true;
}

static uint8_t upper_ascii(uint8_t c) {
  if (c >= 'a' && c <= 'z') {
    return (uint8_t)(c - ('a' - 'A'));
  }

  return c;
}

static bool make_83_name(const char *name, uint8_t out[11]) {
  uint8_t i;
  uint8_t out_index = 0u;
  bool in_extension = false;

  for (i = 0u; i < 11u; i++) {
    out[i] = ' ';
  }

  while (*name != '\0') {
    uint8_t c = upper_ascii((uint8_t)*name++);

    if (c == '.') {
      if (in_extension) {
        return false;
      }
      in_extension = true;
      out_index = 8u;
      continue;
    }

    if (c == ' ' || c == '/' || c == '\\') {
      return false;
    }

    if ((!in_extension && out_index >= 8u) || (in_extension && out_index >= 11u)) {
      return false;
    }

    out[out_index++] = c;
  }

  return true;
}

static bool make_original_name(uint8_t *original, uint8_t out[11]) {
  uint8_t length = original[0];

  for (uint8_t i = 0u; i < 11u; i++) {
    out[i] = ' ';
  }

  if (length == 0u || length > 11u) {
    return false;
  }

  for (uint8_t i = 0u; i < length && i < 11u; i++) {
    out[i] = upper_ascii(original[i + 1u]);
  }

  return true;
}

typedef struct {
  uint8_t target[11];
  uint8_t entry[32];
  FATFile *file;
  bool found;
  bool end_of_directory;
} dir_context_t;

static bool process_entry(dir_context_t *dir) {
  uint8_t attr = dir->entry[11];
  uint16_t cluster_high;
  uint16_t cluster_low;

  if (dir->entry[0] == 0x00u) {
    dir->end_of_directory = true;
    return true;
  }

  if (dir->entry[0] == 0xE5u) {
    return true;
  }

  if ((attr & FAT_ATTR_LONG_NAME) == FAT_ATTR_LONG_NAME) {
    return true;
  }

  if ((attr & FAT_ATTR_VOLUME_ID) != 0u || (attr & FAT_ATTR_DIRECTORY) != 0u) {
    return true;
  }

  for (uint8_t i = 0u; i < 11u; i++) {
    if (dir->entry[i] != dir->target[i]) {
      return true;
    }
  }

  cluster_high = le16(&dir->entry[20]);
  cluster_low = le16(&dir->entry[26]);

  dir->file->cluster = ((uint32_t)cluster_high << 16) | cluster_low;
  dir->file->FileLength = le32(&dir->entry[28]);
  dir->file->attributes = attr;
  dir->file->valid = true;
  dir->found = true;

  return true;
}

static bool dir_callback(uint16_t offset, uint8_t value, void *context) {
  dir_context_t *dir = (dir_context_t *)context;
  uint8_t entry_offset = (uint8_t)(offset % 32u);

  dir->entry[entry_offset] = value;

  if (entry_offset == 31u) {
    return process_entry(dir);
  }

  return true;
}

static bool find_target_83(FAT32Volume *volume, const uint8_t target[11], FATFile *file) {
  uint32_t cluster = volume->root_cluster;
  uint16_t chain_guard = 0u;
  dir_context_t dir = {0};

  for (uint8_t i = 0u; i < 11u; i++) {
    dir.target[i] = target[i];
  }

  file->cluster = 0u;
  file->FileLength = 0u;
  file->attributes = 0u;
  file->valid = false;
  dir.file = file;

  while (cluster >= 2u && cluster < FAT32_EOC && chain_guard++ < 1024u) {
    uint32_t first_sector = fat_cluster_to_sector(volume, cluster);

    for (uint8_t sector_offset = 0u; sector_offset < volume->sectors_per_cluster; sector_offset++) {
      if (!sd_read_sector(first_sector + sector_offset, dir_callback, &dir)) {
        return false;
      }

      if (dir.found) {
        return true;
      }

      if (dir.end_of_directory) {
        return false;
      }
    }

    if (!fat_next_cluster(volume, cluster, &cluster)) {
      return false;
    }
  }

  return false;
}

bool fat_find_83(FAT32Volume *volume, const char *name, FATFile *file) {
  uint8_t target[11];

  if (!volume->mounted || !make_83_name(name, target)) {
    return false;
  }

  return find_target_83(volume, target, file);
}

typedef struct {
  uint16_t bytes_to_write;
} print_context_t;

static bool print_callback(uint16_t offset, uint8_t value, void *context) {
  print_context_t *print = (print_context_t *)context;

  if (offset < print->bytes_to_write) {
    uart_write(value);
  }

  return true;
}

bool fat_print_file_uart(FAT32Volume *volume, const FATFile *file) {
  uint32_t cluster;
  uint32_t remaining;
  uint16_t chain_guard = 0u;

  if (!volume->mounted || !file->valid || file->cluster < 2u) {
    return false;
  }

  cluster = file->cluster;
  remaining = file->FileLength;

  while (remaining > 0u && cluster >= 2u && cluster < FAT32_EOC && chain_guard++ < 1024u) {
    uint32_t first_sector = fat_cluster_to_sector(volume, cluster);

    for (uint8_t sector_offset = 0u;
         sector_offset < volume->sectors_per_cluster && remaining > 0u;
         sector_offset++) {
      print_context_t print;
      print.bytes_to_write = remaining > SD_BLOCK_LEN ? SD_BLOCK_LEN : (uint16_t)remaining;

      if (!sd_read_sector(first_sector + sector_offset, print_callback, &print)) {
        return false;
      }

      remaining -= print.bytes_to_write;
    }

    if (remaining > 0u && !fat_next_cluster(volume, cluster, &cluster)) {
      return false;
    }
  }

  return remaining == 0u;
}

void MBR(void) {
  (void)fat_mount(&g_volume);
}

void C1(void) {
  (void)fat_mount(&g_volume);
}

FATFile search(uint8_t *fName) {
  uint8_t target[11];
  FATFile file;

  file.cluster = 0u;
  file.FileLength = 0u;
  file.attributes = 0u;
  file.valid = false;

  if (!g_volume.mounted && !fat_mount(&g_volume)) {
    return file;
  }

  if (!make_original_name(fName, target)) {
    return file;
  }

  (void)find_target_83(&g_volume, target, &file);
  return file;
}

uint32_t block(FATFile file) {
  if (!g_volume.mounted || !file.valid) {
    return 0u;
  }

  return fat_cluster_to_sector(&g_volume, file.cluster);
}

void PRINT(FATFile file, uint32_t first_sector) {
  (void)first_sector;
  (void)fat_print_file_uart(&g_volume, &file);
}
