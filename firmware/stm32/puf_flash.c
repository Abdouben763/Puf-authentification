#include "puf_flash.h"
#include "../generic/io.h"
#include "../generic/irq.h"
#include "autoconf.h"
#include "command.h"
#include "internal.h"
#include <stdint.h>
#include <string.h>

// Clés de déverrouillage de la Flash STM32H7
#define FLASH_KEY1 0x45670123U
#define FLASH_KEY2 0xCDEF89ABU

#define IWDG1_KR (*(volatile uint32_t *)0x58004800)
#define FEED_WATCHDOG() (IWDG1_KR = 0xAAAA)

__attribute__((section(".data.ramfunc"))) void flash_unlock(void) {
  // Si la Bank 1 est verrouillée, on envoie les clés
  if (FLASH->CR1 & FLASH_CR_LOCK) {
    FLASH->KEYR1 = FLASH_KEY1;
    FLASH->KEYR1 = FLASH_KEY2;
  }
}

__attribute__((section(".data.ramfunc"))) void flash_lock(void) {
  FLASH->CR1 |= FLASH_CR_LOCK;
}

__attribute__((section(".data.ramfunc"))) void flash_erase_sector_7(void) {
  // 1. Attendre que la Flash soit prête
  while (FLASH->SR1 & FLASH_SR_BSY) {
    FEED_WATCHDOG();
  }

  // Supprimer les potentiels flags d'erreurs
  FLASH->CCR1 = 0xFFFFFFFF;

  // 2. Sélectionner le Secteur 7 de la Bank 1
  FLASH->CR1 &= ~FLASH_CR_SNB_Msk;
  FLASH->CR1 |= (7 << FLASH_CR_SNB_Pos);

  // 3. Activer la commande d'effacement de secteur
  FLASH->CR1 |= FLASH_CR_SER;

  // 4. Lancer l'effacement
  FLASH->CR1 |= FLASH_CR_START;

  // 5. Attendre la fin de l'opération
  while (FLASH->SR1 & FLASH_SR_BSY) {
    FEED_WATCHDOG();
  }

  // 6. Désactiver la commande
  FLASH->CR1 &= ~FLASH_CR_SER;
}

__attribute__((section(".data.ramfunc"))) void
flash_write_helper(uint8_t *data, uint32_t total_size) {
  // S'assurer que la Flash est prête
  while (FLASH->SR1 & FLASH_SR_BSY) {
    FEED_WATCHDOG();
  }

  // Supprimer les potentiels flags d'erreur
  FLASH->CCR1 = 0xFFFFFFFF;

  // Activer la programmation
  FLASH->CR1 |= FLASH_CR_PG;

  // Écriture par blocs de 32 octets (8 mots de 32 bits)
  for (uint32_t i = 0; i < total_size; i += 32) {
    volatile uint32_t *dest = (uint32_t *)(HELPER_DATA_ADDR + i);
    uint32_t *src = (uint32_t *)(data + i);

    dest[0] = src[0];
    dest[1] = src[1];
    dest[2] = src[2];
    dest[3] = src[3];
    dest[4] = src[4];
    dest[5] = src[5];
    dest[6] = src[6];
    dest[7] = src[7];

    // Vide le cache et envoie les données au contrôleur flash
    __asm__ volatile("dsb" ::: "memory");

    // Attendre que le bloc de 32 octets soit écrit
    while (FLASH->SR1 & FLASH_SR_BSY) {
      FEED_WATCHDOG();
    }
  }

  // Désactiver la programmation
  FLASH->CR1 &= ~FLASH_CR_PG;
}
