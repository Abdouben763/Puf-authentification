/**
 * @file puf_config.h
 * @brief Configuration globale du système PUF
 *
 * Centralise tous les paramètres configurables :
 * - Tailles SRAM
 * - Paramètres Reed-Solomon
 * - Facteur de répétition
 * - Adresses flash
 */
#ifndef PUF_CONFIG_H
#define PUF_CONFIG_H

// Configuration SRAM
#define SRAM_SIZE (512)

// Configuration encodage/décodage
#define PUF_KEY_SIZE 16    // Taille de clé secrete
#define PUF_REP_FACTOR 13  // facteur de répétition
#define PUF_ECC_SYMBOLS 20 // symbole parité RS
/** Taille codeword RS : clé + parité */
#define PUF_CODEWORD_SIZE (PUF_KEY_SIZE + PUF_ECC_SYMBOLS) // 36 octets
/** Taille finale après répétition */
#define PUF_ENCODED_SIZE ((PUF_CODEWORD_SIZE * 8 * PUF_REP_FACTOR + 7) / 8)

// Adresse de sauvegarde en FLASH
#define FLASH_HELPER_DATA 0x080E0000
#define FLASH_PUBLIC_KEY (FLASH_HELPER_DATA + 0x200)
#endif // PUF_CONFIG_H
