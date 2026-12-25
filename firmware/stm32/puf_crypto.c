#include "puf_crypto.h"
#include "puf_config.h"
#include "sha256/sha256.h"
#include <stdint.h>
#include <string.h>
#include <tfm.h>

/**
 * @brief Initialise les paramètres du  ZKP
 *
 * Charge les valeurs p, q, g en base 10.
 * Ces paramètres sont publics et partagés.
 */
static void zkp_init_params(zkp_params_t *params) {
  fp_init(&params->p);
  fp_init(&params->q);
  fp_init(&params->g);

  fp_read_radix(&params->p,
                "81976591618376288974675763326746334297680373135326704099814139"
                "17365024536105361",
                10);
  fp_read_radix(&params->q,
                "10247073952297036121834470415843291787210046641915838012476767"
                "3967062806701317",
                10);

  fp_read_radix(&params->g, "1208925819614629174706176", 10);
}

void zkp_init_mcu_enrollment(zkp_mcu_t *mcu, const uint8_t *secret_key) {
  // parametres du mcu (p, q , g)
  zkp_init_params(&mcu->params);
  // fp_init Initialisation d'un tableau pour les grands nombres de la libraire
  // tomfastmath
  fp_init(&mcu->public_key);
  fp_init(&mcu->secret_key);

  /* conversion en grand nombre d'une valeur binaire ou hex */
  fp_read_unsigned_bin(&mcu->secret_key, secret_key, PUF_KEY_SIZE);

  /* Calcule de la clé publique avec la fontion de modulation exponentielle de
   * la bib tomfastmath */
  fp_exptmod(&mcu->params.g, &mcu->secret_key, &mcu->params.p,
             &mcu->public_key);

  /* La taille de la clé publique utilisé pour stocker en flash*/
  mcu->public_key_size = fp_unsigned_bin_size(&mcu->public_key);
  fp_to_unsigned_bin(&mcu->public_key, mcu->public_key_bytes);
  /*Flag de calcul de la clé publique*/
  mcu->is_public_key = 1;
}
/*Initialisation du contexte mcu pour l'authentification ou on charge la clé
 * publique de la memoire flash au lieu de la calculé
 */
void zkp_init_mcu_authentification(zkp_mcu_t *mcu, const uint8_t *secret_key) {
  zkp_init_params(&mcu->params);
  fp_init(&mcu->public_key);
  fp_init(&mcu->secret_key);
  fp_read_unsigned_bin(&mcu->secret_key, secret_key, PUF_KEY_SIZE);
  fp_read_unsigned_bin(&mcu->public_key, mcu->public_key_bytes,
                       mcu->public_key_size);
};

/*Fonction static pour la generatioon d'un nonce random
 * ou r [1, q-1]
 *
 */
static void zkp_generate_random_nonce(const fp_int *q, fp_int *r) {
  fp_int q_minus_1;
  fp_init(&q_minus_1);
  fp_init(r);

  // q - 1
  fp_copy(q, &q_minus_1);
  fp_sub_d(&q_minus_1, 1, &q_minus_1);

  // r € [1 , q -1]
  // genere nombre aléatoire de 8 bytes
  // fp_rand(r, 8); // Fonction qui pose problème -> appelle rand() à la fin,
  // voir tfm.h ligne 297

  extern uint8_t puf_sram[];
  uint8_t rand_bytes[32];

  // Seed basée sur le timer matériel du STM32 et la SRAM
  uint32_t seed = (*(volatile uint32_t *)0xE0001004) ^
                  (puf_sram[100] << 24 | puf_sram[200] << 16 |
                   puf_sram[300] << 8 | puf_sram[400]);

  // Génération de 32 octets pseudo-aléatoires
  for (int i = 0; i < 32; i++) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    rand_bytes[i] = (uint8_t)(seed & 0xFF);
  }

  // Charger les octets aléatoires dans le grand nombre TomFastMath
  fp_read_unsigned_bin(r, rand_bytes, 32);
  // Reduire module (q-1) pour obtenir r € [0, q-2]
  fp_mod(r, &q_minus_1, r);
  // ajouter 1 pour r € [0, q-1]
  fp_add_d(r, 1, r);
}

/*
 * @brief Calcule le challenge c = HASH(g, q , public_key, commit)
 *
 * Utilise SHA256 pour le protocole non interactif (fiat shamir heruistic )
 *
 */
static void zkp_compute_challenge(const zkp_params_t *params,
                                  const fp_int *public_key,
                                  const fp_int *commit, fp_int *challenge) {

  SHA256_CTX ctx;
  sha256_init(&ctx);

  // Calculer les tailles des big numbers en bytes
  int size_q = fp_unsigned_bin_size(&params->q);
  int size_g = fp_unsigned_bin_size(&params->g);
  int size_public_key = fp_unsigned_bin_size(public_key);
  int size_commit = fp_unsigned_bin_size(commit);

  // Buffer pour conversioon big number -> bytes
  BYTE g_byte[size_g];
  BYTE q_byte[size_q];
  BYTE public_key_byte[size_public_key];
  BYTE commit_byte[size_commit];

  // Convertir les big numbers en bytes
  fp_to_unsigned_bin(&params->g, g_byte);
  fp_to_unsigned_bin(&params->q, q_byte);
  fp_to_unsigned_bin(public_key, public_key_byte);
  fp_to_unsigned_bin(commit, commit_byte);

  // Hasher tous les éléments du protocole
  sha256_update(&ctx, g_byte, size_g);
  sha256_update(&ctx, q_byte, size_q);
  sha256_update(&ctx, public_key_byte, size_public_key);
  sha256_update(&ctx, commit_byte, size_commit);

  // Hash finale sur 32 bytes
  BYTE hash[32];
  sha256_final(&ctx, hash);
  // Conversion de hash en big number
  fp_init(challenge);
  fp_read_unsigned_bin(challenge, hash, 32);
  // Réduire modulo q  pour obtenir challenge € [0, q-1]
  fp_mod(challenge, &params->q, challenge);
}

/**
 * @brief Calcule la réponse response = (r + secret_key * challenge) mod q
 *
 * C'est la preuve que le prouveur connaît secret_key sans la révéler.
 */
static void zkp_compute_response(const fp_int *secret_key, fp_int *r,
                                 const fp_int *challenge, const fp_int *q,
                                 fp_int *response) {

  fp_int temp;
  fp_init(&temp);
  fp_init(response);

  // temp = (secret_key * challenge) mod q
  fp_mulmod(secret_key, challenge, q, &temp);
  // respone = (temp + r ) mod q = (secret * challenge +r ) mod q
  fp_addmod(&temp, r, q, response);
}

void zkp_generate_proof(zkp_mcu_t *mcu, zkp_proof_t *proof, char *response,
                        char *commit_c) {
  fp_int r;

  // Générer un nonce aléatoire
  zkp_generate_random_nonce(&mcu->params.q, &r);

  // Calculer l'engagement : commit = g^r mod p
  fp_init(&proof->commit);
  fp_exptmod(&mcu->params.g, &r, &mcu->params.p, &proof->commit);

  // Calculer le challenge c = hash(g, q, public_key, commit)
  zkp_compute_challenge(&mcu->params, &mcu->public_key, &proof->commit,
                        &proof->challenge);

  // Calcul de la réponse = response = (r + secret_key *c ) mod q
  zkp_compute_response(&mcu->secret_key, &r, &proof->challenge, &mcu->params.q,
                       &proof->response);

  // Conversion des big numbers en string decimales pour transmission uart
  fp_toradix(&proof->response, response, 10);
  fp_toradix(&proof->commit, commit_c, 10);
  // Effecer la clé secrete
  memset(&mcu->secret_key, 0, PUF_KEY_SIZE);
}
