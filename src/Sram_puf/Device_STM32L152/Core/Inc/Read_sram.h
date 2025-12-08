#ifndef READ_SRAM_H
#define READ_SRAM_H

#include "mask.h"
#include <stdint.h>

extern uint32_t _sbss;

// #define SRAM_START ((uint32_t)&_sbss)
#define SRAM_START (0x20000000) //

#define SRAM_SIZE (512)
#define SRAM_END (SRAM_START + SRAM_SIZE)
#define puf_bits_size (SRAM_SIZE * 8)

// partie sram brut
#ifdef SRAM_BRUT
extern __attribute__((section(".noinit"))) uint32_t SRAM_backup[SRAM_SIZE / 4];
extern __attribute__((section(".noinit"))) uint32_t SRAM_backup_size;
#endif

// partie sram masked
#ifdef SRAM_MASKED
extern __attribute__((section(".noinit"))) uint32_t masked_bits[puf_bits_size];
extern __attribute__((section(".noinit"))) uint32_t masked_count;
#endif
void ReadSRAM_init_values(void);

#endif
