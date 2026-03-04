#include "autoconf.h"
#include "command.h" // Pour output
#include <string.h>

uint8_t puf_sram[512] __attribute__((section(".noinit"), aligned(16384)));

void command_puf_dump(uint32_t *args) {
#ifdef CONFIG_PUF_DUMP_MODE
  uint32_t offset = args[0];
  uint32_t size = args[1];
  uint32_t end = offset + size;

  if (offset == 0) {
    output("PUF_START");
    output("SRAM_ADDRESS: %u", (uint32_t)puf_sram);
  }

  for (uint32_t i = offset; i < end && i < 512; i += 4) {
    output("PUF %u: %u %u %u %u", i, puf_sram[i], puf_sram[i + 1],
           puf_sram[i + 2], puf_sram[i + 3]);
  }

  if (end >= 512) {
    output("PUF_END");
  }
#else
  output("Commande inconnue : puf_dump");
#endif
}
DECL_COMMAND(command_puf_dump, "puf_dump offset=%u size=%u");
