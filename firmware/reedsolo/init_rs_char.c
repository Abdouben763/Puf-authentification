/* Initialize a RS codec (MODIFIÉ POUR KLIPPER - BARE-METAL)
 * Copyright 2002 Phil Karn, KA9Q
 */
#include "char.h"
#include "rs-common.h"
#include <stddef.h>

// --- ALLOCATION STATIQUE POUR KLIPPER ---
// Taille maximale pour un code sur 8 bits (symsize=8)
#define MAX_NN 256
#define MAX_ROOTS 256

static struct rs static_rs_instance;
static data_t static_alpha_to[MAX_NN];
static data_t static_index_of[MAX_NN];
static data_t static_genpoly[MAX_ROOTS];
static int is_initialized = 0;

void free_rs_char(void *p) {}

/* Initialize a Reed-Solomon codec */
void *init_rs_char(int symsize, int gfpoly, int fcr, int prim, int nroots,
                   int pad) {
  struct rs *rs = &static_rs_instance;

  // Si déjà initialisé, on retourne directement l'instance
  if (is_initialized) {
    return rs;
  }

#include "init_rs.h"

  is_initialized = 1;
  return rs;
}
