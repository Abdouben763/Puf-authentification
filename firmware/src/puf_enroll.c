#include "autoconf.h"
#include "command.h"
#include "generic/irq.h"
#include "stm32/puf_crypto.h"
#include "stm32/puf_encode.h"
#include "stm32/puf_flash.h"
#include <string.h>


extern uint8_t puf_sram[512];
// 480 du Helper et 96 de la clé public
#define HELP_ZKP_FLASH_SIZE 576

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

void command_puf_export_pubkey(uint32_t *args) {
  uint8_t *flash_ptr = (uint8_t *)HELPER_DATA_ADDR;

  // L'octet 480 contient la taille de la clé
  uint8_t pk_size = flash_ptr[480];

  // On vérifie que la taille est cohérente
  // et qu'on ne lit pas une Flash vide
  if (pk_size == 0 || pk_size == 255) {
    output("PUF_ERROR: Aucune cle publique en Flash !");
    return;
  }

  output("---Strart exporting PubKey---");

  char hex_chunk[33];
  const char hex_chars[] = "0123456789ABCDEF";

  // On parcourt la clé par sauts de 16 octets
  for (uint32_t i = 0; i < pk_size; i += 16) {
    // On calcule combien d'octets il reste à lire
    uint32_t chunk_len = (pk_size - i > 16) ? 16 : (pk_size - i);

    // On convertit ce bloc en Hexadécimal
    for (uint32_t j = 0; j < chunk_len; j++) {
      uint8_t byte = flash_ptr[481 + i + j];
      hex_chunk[j * 2] = hex_chars[byte >> 4];
      hex_chunk[j * 2 + 1] = hex_chars[byte & 0x0F];
    }

    hex_chunk[chunk_len * 2] = '\0';

    // On envoie petit bloc
    sendf("pk_part offset=%u data=%s", i, hex_chunk);
  }

  output("--- END PUBKEY ---");
}
DECL_COMMAND(command_puf_export_pubkey, "puf_export_pubkey");

void command_puf_enroll(uint32_t *args) {
  // On met tout en static pour stocker sur le heap et pas sur le stack
  static puf_key_t key;
  static puf_encoded_t encoded;
  static puf_helper_t helper_data;
  static zkp_mcu_t mcu;
  static uint8_t flash_data[HELP_ZKP_FLASH_SIZE];

  // Vide les zones mémoires utiles
  memset(&key, 0, sizeof(key));
  memset(&encoded, 0, sizeof(encoded));
  memset(&helper_data, 0, sizeof(helper_data));
  memset(flash_data, 0, sizeof(flash_data));

  // puf_encode : genere la clé, encode avec reed solomon + repetition, Voir -->
  // puf_encode.c
  if (puf_encode(&key, &encoded) != 0) {
    output("PUF ERROR: échec de l'encodage reed solomon");
    return;
  }

  // Etape 2 : Calcul zkp
  zkp_init_mcu_enrollment(&mcu, key.data);

  output("ZKP_ok");

  // Supprimer la clé secrète de la ram
  memset(&key, 0, sizeof(key));
  memset(&mcu.secret_key, 0, sizeof(mcu.secret_key));

  // Étape 3 : Généreration du helper data
  puf_generate_helper(&encoded, puf_sram, &helper_data);

  // Copie des 468 octets calculés
  memcpy(flash_data, helper_data.data, HELPER_DATA_REAL_SIZE);
  // Octet 480 : La taille de la clé publique (1 byte)
  flash_data[480] = mcu.public_key_size;

  // Octer 481 à la fin (576) : clé publique
  memcpy(flash_data + 481, mcu.public_key_bytes, mcu.public_key_size);

  /*
  output("RAM_DEBUG: %u %u %u %u %u %u %u %u", flash_data[0], flash_data[1],
         flash_data[2], flash_data[3], flash_data[4], flash_data[5],
         flash_data[6], flash_data[7]);
  */

  output("TAILLE_ENCODEE: %u", encoded.size);

  // Etape 4 : Ecriture dans la Flash
  irq_disable();
  flash_unlock();
  flash_erase_sector_7();
  flash_write_helper(flash_data, HELP_ZKP_FLASH_SIZE);
  flash_lock();

  output("PUF_ENROLL_SUCCESS");

  irq_enable();
}
DECL_COMMAND(command_puf_enroll, "puf_enroll");
