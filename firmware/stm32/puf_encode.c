#include "puf_encode.h"
#include "reedsolo/fec.h"
#include <stdint.h>
#include <string.h>

// Instance Globale Reed-Solomon
static puf_rs_t g_puf_rs = {.rs = NULL, .init = 0};

/*
 * @brief Initalise le contexte Reed solo
 * Configuration : RS(16,20)
 *  - 16 Bytes de données (PUF_KEY_SIZE)
 *  - 20 Bytes de parité (PUF_ECC_SYMBOLS)
 *  - Totoal = 36 bytes (PUF_CODEWORD_SIZE)
 */
static int puf_rs_init(void) {
  if (g_puf_rs.init == 1) {
    return 0;
  }
  // Initialiser RS avec :
  // - 8 bits par symbole
  // - Polynôme primitif 0x11d
  // - FCR = 0, PRIM = 1
  // - 20 symboles de parité
  // - Pad = 219
  g_puf_rs.rs = init_rs_char(8, 0x11d, 0, 1, 20, 219);

  if (!g_puf_rs.rs) {
    g_puf_rs.init = 0;
    return -1;
  }

  g_puf_rs.init = 1;
  return 0;
}

/*
 * @brief Libere l'instance de reed solo
 * Evite les memory leaks
 *
 */
// static void puf_rs_free(void) {
//   if (g_puf_rs.rs && g_puf_rs.init) {
//     free_rs_char(g_puf_rs.rs);
//     g_puf_rs.rs = NULL;
//     g_puf_rs.init = 0;
//   }
// }
/**
 * @brief Génère une clé de test
 *
 *
 */

static uint32_t xorshift32(uint32_t *state) {
  uint32_t x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

static void puf_generate_key(puf_key_t *key) {
  // Seed aléatoire en mélangeant le timer du processeur
  // et les premiers octets de SRAM
  extern uint8_t puf_sram[];

  // DWT->CYCCNT est le compteur de cycles du STM32
  uint32_t seed = (*(volatile uint32_t *)0xE0001004) ^
                  (puf_sram[12] << 24 | puf_sram[34] << 16 | puf_sram[56] << 8 |
                   puf_sram[78]);

  // On génère la clé de 16 octets
  for (int i = 0; i < 16; i++) {
    key->data[i] = (uint8_t)(xorshift32(&seed) & 0xFF);
  }

  key->is_generated = 1;
}

void puf_generate_helper(const puf_encoded_t *encoded,
                         const uint8_t *sram_raw_bytes, puf_helper_t *helper) {

  for (int i = 0; i < PUF_ENCODED_SIZE; i++) {
    helper->data[i] = encoded->data[i] ^ sram_raw_bytes[i];
  }

  helper->is_enrolled = 1;
}

/**
 * @brief Encode la clé avec Reed-Solomon
 *
 * Ajoute 20 bytes de parité pour correction d'erreur.
 * Codeword = [16 bytes clé | 20 bytes parité] = 36 bytes
 */
static int puf_rs_encode(const puf_key_t *key, puf_codeword_t *codeword) {
  if (!key || !codeword || !g_puf_rs.init) {
    return -1;
  }
  // Buffer pour les bytes de parité
  uint8_t parity[PUF_ECC_SYMBOLS];

  // Calculer les 20 bytes de parité
  encode_rs_char(g_puf_rs.rs, (uint8_t *)key->data, parity);

  // Construire le Codeword : [data | parity]
  memcpy(codeword->data, key->data, PUF_KEY_SIZE);
  memcpy(codeword->data + PUF_KEY_SIZE, parity, PUF_ECC_SYMBOLS);
  codeword->size = PUF_CODEWORD_SIZE;

  return 0;
}

/**
 * @brief Décode le codeword avec Reed-Solomon
 *
 * Corrige jusqu'à 10 erreurs d'octets dans le codeword.
 *
 * @return Nombre d'erreurs corrigées, ou -1 si trop d'erreurs
 */
static int puf_rs_decode(const puf_codeword_t *codeword,
                         puf_key_t *decoded_key) {
  if (!codeword || !decoded_key || !g_puf_rs.init) {
    return -1;
  }
  // codeword temporaire (reed solo rique de modifier le codeword)
  uint8_t temp_codeword[PUF_CODEWORD_SIZE];
  memcpy(temp_codeword, codeword->data, PUF_CODEWORD_SIZE);

  // Décoder et corriger les erreurs
  // Retroune le nombre d'erreurs corrigées
  int errors = decode_rs_char(g_puf_rs.rs, temp_codeword, NULL, 0);
  if (errors < 0) {
    // trop d'erreur pour reed solo
    decoded_key->is_generated = 0;
    return -1;
  }
  // extraire a clé du codeword premier 16 bytes
  memcpy(decoded_key->data, temp_codeword, PUF_KEY_SIZE);
  decoded_key->is_generated = 1;
  return errors;
}

/**
 * @brief Encode avec répétition (facteur PUF_REP_FACTOR)
 *
 * Chaque bit est répété selone le facteur de repetition
 * Permet de reduire le BER.
 *
 * Exemple avec REP_FACTOR=13 :
 * - Bit original : 1
 * - Après répétition : 1 1 1 1 1 1 1 1 1 1 1 1 1
 * - Si SRAM bruitée : 1 0 1 1 1 1 0 1 0 1 1 1 1  → Décodage majoritaire → 1
 */
static void puf_repetition_encode(const puf_codeword_t *codeword,
                                  puf_encoded_t *encoded) {

  memset(encoded->data, 0, PUF_ENCODED_SIZE);
  uint32_t bit_pos = 0;

  // pour chaque byte de codeword
  for (int byte_idx = 0; byte_idx < PUF_CODEWORD_SIZE; byte_idx++) {
    // pour chaque bit (msb first)
    for (int bit_idx = 7; bit_idx >= 0; bit_idx--) {
      // Extraire le bit
      uint8_t bit_val = (codeword->data[byte_idx] >> bit_idx) & 1;
      // repeter le bit rep_factor fois
      for (int rep = 0; rep < PUF_REP_FACTOR; rep++) {
        uint16_t out_byte = bit_pos / 8;
        uint8_t out_bit = 7 - (bit_pos % 8);
        if (bit_val == 1) {
          encoded->data[out_byte] |= (1 << out_bit);
        }
        bit_pos++;
      }
    }
  }

  encoded->size = PUF_ENCODED_SIZE;
}
/**
 * @brief Décode par vote majoritaire
 *
 * Pour chaque bit répété REP_FACTOR fois, compte les 1 et les 0,
 * puis choisit la valeur majoritaire.
 *
 */
static void puf_repetition_decode(const puf_encoded_t *encoded,
                                  puf_codeword_t *recovered_codeword) {
  memset(recovered_codeword->data, 0, PUF_CODEWORD_SIZE);

  // pour chaque bit du codeword
  for (int bit_index = 0; bit_index < (PUF_CODEWORD_SIZE * 8); bit_index++) {

    int count_ones = 0;
    // compter les 1 dans les rep_factor fois
    for (int rep = 0; rep < PUF_REP_FACTOR; rep++) {
      uint32_t global_pos = bit_index * PUF_REP_FACTOR + rep;

      uint16_t in_byte = global_pos / 8;
      uint8_t in_bit = 7 - (global_pos % 8);

      uint8_t bit_value = (encoded->data[in_byte] >> in_bit) & 1;

      count_ones += bit_value;
    }
    // vote majoritaire
    uint8_t decoded_bit = (count_ones > (PUF_REP_FACTOR / 2)) ? 1 : 0;

    uint16_t out_byte = bit_index / 8;
    uint8_t out_bit = 7 - (bit_index % 8);

    if (decoded_bit == 1) {
      recovered_codeword->data[out_byte] |= (1 << out_bit);
    }
  }
}
int puf_encode(puf_key_t *key, puf_encoded_t *encoded) {
  if (!key || !encoded) {
    return -1;
  }
  // Initialiser Reed-Solomon
  if (puf_rs_init() != 0) {
    return -1;
  }

  // Généere la clé
  puf_generate_key(key);

  puf_codeword_t codeword; // instance du la structure codeword

  // Encodage reed solomon
  if (puf_rs_encode(key, &codeword) != 0) {
    return -1;
  }

  // encodage par repetition
  puf_repetition_encode(&codeword, encoded);

  if (encoded->size != PUF_ENCODED_SIZE) {
    return -1;
  }
  return 0;
}

int puf_decode(const puf_encoded_t *noisy_encoded, puf_key_t *recovered_key) {
  if (!noisy_encoded || !recovered_key) {
    return -1;
  }

  // Initialiser Reed Solomon

  if (puf_rs_init() != 0) {
    return -1;
  }

  puf_codeword_t recovered_codeword; // codeword recuperer
  puf_repetition_decode(noisy_encoded, &recovered_codeword);

  int errors = puf_rs_decode(&recovered_codeword, recovered_key);

  if (errors < 0) {
    // trop d'erreurs (+10 bytes)
    return -1;
  }
  // Retourne les erreurs
  return errors;
}
