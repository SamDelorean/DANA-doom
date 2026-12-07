/* sdcard.h - files from one of the two SD cards (SPI1). */
#ifndef SDCARD_H
#define SDCARD_H
#include <stdint.h>
int sd_init(int card);                  /* 0 or 1 */
int sd_read(uint32_t lba, uint8_t *buf);
/* Copies the file `name` (8.3) from the root directory (card 0, else card 1)
 * to dest; dest needs room for the size rounded up to 512 bytes.
 * Returns its size, or 0. */
uint32_t sd_load_file(const char *name, uint8_t *dest, uint32_t max);
#endif
