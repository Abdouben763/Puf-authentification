/**
 * @file puf_crypto.h
 * @brief Zero-Knowledge Proof (ZKP) pour authentification PUF
 */

/**
 * @brief Paramètres du protocole ZKP (p, q, g)
 */
#ifndef PUF_CRYPTO_H
#include <stdint.h>
#include <tfm.h>

typedef struct {
  fp_int p;
  fp_int q;
  fp_int g;
} zkp_params_t;

/**
 * @brief Preuve ZKP (commit, challenge, response)
 */
typedef struct {
  fp_int commit;
  fp_int response;
  fp_int challenge;
} zkp_proof_t;

/**
 * @brief Contexte MCU pour ZKP
 */
typedef struct {
  zkp_params_t params;
  fp_int public_key;
  fp_int secret_key;
  uint8_t public_key_size;
  uint8_t public_key_bytes[80];
  uint8_t is_public_key;
} zkp_mcu_t;

/**
 * @brief Initialise ZKP pour enrollment (calcule clé publique)
 *
 *
 * @param mcu Contexte ZKP
 * @param secret_key Clé secrète PUF (16 bytes)
 */
void zkp_init_mcu_enrollment(zkp_mcu_t *mcu, const uint8_t *secret_key);

/**
 * @brief Initialise ZKP pour authentication (charge clé publique)
 * Utilise la clé publique récupere de la mémoire flash
 *
 * @param mcu Contexte ZKP
 * @param secret_key Clé secrète PUF recovered (16 bytes)
 */
void zkp_init_mcu_authentification(zkp_mcu_t *mcu, const uint8_t *secret_key);

/**
 * @brief Génère une preuve zero-knowledge
 *
 * Prouve la connaissance de secret_key sans la révéler.
 *
 * @param mcu Contexte ZKP (secret_key sera effacée)
 * @param proof Structure de preuve générée
 * @param response Réponse clalcué
 * @param commit_c Engagement calculé
 */
void zkp_generate_proof(zkp_mcu_t *mcu, zkp_proof_t *proof, char *response,
                        char *commit_c);

#endif // !PUF_CRYPTO_H
