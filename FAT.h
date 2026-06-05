#ifndef FAT_H
#define FAT_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
  uint32_t partition_lba;
  uint32_t fat_begin_lba;
  uint32_t first_data_sector;
  uint32_t root_cluster;
  uint32_t fat_size_sectors;
  uint8_t sectors_per_cluster;
  uint8_t number_of_fats;
  bool mounted;
} FAT32Volume;

typedef struct {
  uint32_t cluster;
  uint32_t FileLength;
  uint8_t attributes;
  bool valid;
} FATFile;

bool fat_mount(FAT32Volume *volume);
bool fat_find_83(FAT32Volume *volume, const char *name, FATFile *file);
bool fat_print_file_uart(FAT32Volume *volume, const FATFile *file);
uint32_t fat_cluster_to_sector(const FAT32Volume *volume, uint32_t cluster);

/* Compatibility names used by the original main.c. These operate on a single
 * internal mounted volume.
 */
void MBR(void);
void C1(void);
FATFile search(uint8_t *fName);
uint32_t block(FATFile file);
void PRINT(FATFile file, uint32_t first_sector);

#endif
