/**
 * @file puf_encode.h
 * @brief Encodage/décodage PUF avec Reed-Solomon et répétition
 *
 * Système de correction d'erreur à deux couches :
 * 1. Reed-Solomon RS(16,20) - Corrige jusqu'à 10 erreurs d'octets
 * 2. Code de répétition (puf_config.h --> PUF_REP_FACATOR) - Corrige les bit
 * flips SRAM
 */
#ifndef PUF_ENCODE_H
#define PUF_ENCODE_H

#include "puf_config.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Données encodées après répétition
 *
 * Taille finale : (16 + 20) * 8 * 3 / 8 = 864 bytes avec REP_FACTOR=3
 */
typedef struct {
  uint8_t data[PUF_ENCODED_SIZE]; // Données encodées 36 octets
  size_t size;
} puf_encoded_t;

/**
 * @brief Codeword après Reed-Solomon
 *
 * Contient clé + parité avant répétition.
 * Taille : 16 bytes clé + 20 bytes parité = 36 bytes
 */
typedef struct {
  uint8_t data[PUF_CODEWORD_SIZE]; // clé + parity RS (36 bytes)
  size_t size;
} puf_codeword_t;

/**
 * @brief Clé PUF (16 bytes)
 */
typedef struct {
  uint8_t data[PUF_KEY_SIZE]; // clé secrete 16 bytes
  uint8_t is_generated;       // flag = 1 si generé
} puf_key_t;

/**
 * @brief Helper data pour reconstruction de clé
 *
 * Helper = encoded XOR sram_raw
 * Stocké en flash pour permettre la reconstruction.
 */
typedef struct {
  uint8_t data[PUF_ENCODED_SIZE];
  uint8_t is_enrolled;
} puf_helper_t;

/**
 * @brief Contexte Reed-Solomon (instance globale)
 * @private
 */
typedef struct {
  void *rs;
  uint8_t init;
} puf_rs_t;

/**
 * @brief Encode une clé PUF
 *
 * Génère une clé, applique Reed-Solomon puis répétition.
 *
 * @param[out] key Clé générée (16 bytes)
 * @param[out] encoded Données encodées
 * @return 0 si succès, -1 si erreur
 */
int puf_encode(puf_key_t *key, puf_encoded_t *encoded);

/**
 * @brief Décode une clé PUF depuis données bruitées
 *
 * Applique décodage répétition puis Reed-Solomon.
 *
 * @param[in]  noisy_encoded Données bruitées (SRAM XOR helper)
 * @param[out] recovered_key Clé reconstruite (16 bytes)
 * @return Nombre d'erreurs corrigées par RS, -1 si échec
 */
int puf_decode(const puf_encoded_t *noisy_encoded, puf_key_t *recovered_key);

/**
 * @brief Génère le helper data
 *
 * Helper = encoded XOR sram_raw
 * À stocker en flash pour permettre reconstruction future.
 *
 * @param[in]  encoded : Données encodées
 * @param[in]  sram_raw_bytes: SRAM brute
 * @param[out] helper : Helper data généré
 * */
void puf_generate_helper(const puf_encoded_t *encoded,
                         const uint8_t *sram_raw_bytes, puf_helper_t *helper);

#endif
