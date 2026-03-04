#include "autoconf.h"
#include "command.h"
#include "generic/irq.h"
#include "stm32/puf_crypto.h"
#include "stm32/puf_encode.h"
#include "stm32/puf_flash.h"
#include <string.h>

extern uint8_t puf_sram[512];

static char response[100];
static char commit[100];

void command_puf_verify(uint32_t *args) {
  uint8_t *flash_memory = (uint8_t *)HELPER_DATA_ADDR;

  // On lit et on affiche les 8 premiers octets de la Flash
  output("HELPER_DATA: %u %u %u %u %u %u %u %u", flash_memory[0],
         flash_memory[1], flash_memory[2], flash_memory[3], flash_memory[4],
         flash_memory[5], flash_memory[6], flash_memory[7]);
  uint8_t pk_size = flash_memory[480];
  sendf("puf_verify_pk size=%c b0=%c b1=%c b2=%c b3=%c", pk_size,
        flash_memory[489], flash_memory[490], flash_memory[491],
        flash_memory[492]);
}
DECL_COMMAND(command_puf_verify, "puf_verify");

void command_puf_reconstruct(uint32_t *args) {
  // Allocation statique pour ne pas remplir la pile
  static puf_key_t recovered_key;
  static puf_encoded_t noisy_encoded;
  static zkp_mcu_t mcu;
  static zkp_proof_t proof;

  memset(&recovered_key, 0, sizeof(recovered_key));
  memset(&noisy_encoded, 0, sizeof(noisy_encoded));
  memset(response, 0, sizeof(response));
  memset(commit, 0, sizeof(commit));

  // Charger le helper data
  uint8_t *pflash = (uint8_t *)HELPER_DATA_ADDR;

  for (int i = 0; i < HELPER_DATA_REAL_SIZE; i++) {
    noisy_encoded.data[i] = puf_sram[i] ^ pflash[i];
  }

  noisy_encoded.size = HELPER_DATA_REAL_SIZE;

  // Décode avec répétition pui Reed solomon
  // voir implem dans puf_encode.c
  int errors = puf_decode(&noisy_encoded, &recovered_key);

  mcu.public_key_size = pflash[480];
  memcpy(mcu.public_key_bytes, pflash + 481, mcu.public_key_size);

  // Initialiser ZKP avec la clé reconstruite
  zkp_init_mcu_authentification(&mcu, recovered_key.data);

  // Génère la preuve ZKP (commit , challenge , response)
  zkp_generate_proof(&mcu, &proof, response, commit);

  memset(&recovered_key, 0, sizeof(recovered_key));
  memset(&mcu.secret_key, 0, sizeof(mcu.secret_key));

  if (errors >= 0) {
    sendf("zkp_status errors=%u", (uint32_t)errors);
    output("AUTH_SUCCESS"); // Message console
  } else {
    sendf("puf_auth_failed error_code=%u", errors);
    output("AUTH_FAILED"); // Message console
  }
}
DECL_COMMAND(command_puf_reconstruct, "puf_reconstruct");

// Commande pour récupérer le Commit sans saturer l'USB
void command_puf_export_commit(uint32_t *args) {
  for (uint32_t i = 0; i < strlen(commit); i += 30) {
    char chunk[31] = {0};
    uint32_t len = (strlen(commit) - i > 30) ? 30 : (strlen(commit) - i);
    memcpy(chunk, commit + i, len);
    sendf("zkp_commit part=%u data=%*s", i, (int)len, chunk);
  }
}
DECL_COMMAND(command_puf_export_commit, "puf_export_commit");

// Commande pour récupérer la Response sans saturer l'USB
void command_puf_export_response(uint32_t *args) {
  for (uint32_t i = 0; i < strlen(response); i += 30) {
    char chunk[31] = {0};
    uint32_t len = (strlen(response) - i > 30) ? 30 : (strlen(response) - i);
    memcpy(chunk, response + i, len);
    sendf("zkp_response part=%u data=%*s", i, (int)len, chunk);
  }
}
DECL_COMMAND(command_puf_export_response, "puf_export_response");
