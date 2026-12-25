#ifndef PUF_FLASH_H
#define PUF_FLASH_H

#include <stdint.h>

// L'adresse du Secteur 7, Bank 1 de la flash
#define HELPER_DATA_ADDR 0x080E0000

// Tailles
#define HELPER_DATA_REAL_SIZE 468

void flash_unlock(void);
void flash_lock(void);
void flash_erase_sector_7(void);
void flash_write_helper(uint8_t *data, uint32_t total_size);

#endif
