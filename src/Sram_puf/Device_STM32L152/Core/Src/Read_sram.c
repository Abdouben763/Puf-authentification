#include "Read_sram.h"
#include "mask.h"
#include "stm32l152xe.h"
#include <stdint.h>

// Attributs pour Application du mask
#ifdef SRAM_MASKED
__attribute__((section(".noinit"))) uint32_t masked_bits[puf_bits_size];
__attribute__((section(".noinit"))) uint32_t masked_count;
#endif

// Attributs pour lecture de la sram brut
#ifdef SRAM_BRUT
__attribute__((section(".noinit"))) uint32_t SRAM_backup[SRAM_SIZE / 4];
__attribute__((section(".noinit"))) uint32_t SRAM_backup_size;
#endif

int is_unstable(uint32_t pos) {
    for (uint32_t i = 0; i < mask_size; i++) {
        if (mask[i] == pos)
            return 1;
    }
    return 0;
}
/* USER CODE BEGIN 0 */
void ReadSRAM_init_values(void) {
    volatile uint32_t *ptr = (uint32_t *)SRAM_START;
    // Lecture de la sram brut

#ifdef SRAM_BRUT
    for (uint32_t i = 0; i < SRAM_SIZE / 4; i++) {

        SRAM_backup[i] = ptr[i];
    }
    SRAM_backup_size = SRAM_SIZE / 4;
#endif

// Application du mask directement sur les données bruts
#ifdef SRAM_MASKED
    masked_count = 0;

    uint32_t bit_pos = 0;
    for (uint32_t i = 0; i < SRAM_SIZE / 4; i++) {
        uint32_t word = ptr[i];
        for (int bit = 31; bit >= 0; bit--) {
            uint8_t bit_val = (word >> bit) & 1;

            if (!is_unstable(bit_pos)) {
                masked_bits[masked_count++] = bit_val;
            }
            bit_pos++;
        }
    }
#endif
}
