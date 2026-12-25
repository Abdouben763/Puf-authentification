/* Common code for intializing a Reed-Solomon control block
 * (MODIFIÉ POUR KLIPPER - PLUS DE MALLOC)
 */
{
  int i, j, sr, root, iprim;

  /* Check parameter ranges */
  if (symsize < 0 || symsize > 8 * sizeof(data_t)) {
    rs = NULL;
    goto done;
  }

  if (fcr < 0 || fcr >= (1 << symsize)) {
    rs = NULL;
    goto done;
  }
  if (prim <= 0 || prim >= (1 << symsize)) {
    rs = NULL;
    goto done;
  }
  if (nroots < 0 || nroots >= (1 << symsize)) {
    rs = NULL;
    goto done;
  }
  if (pad < 0 || pad >= ((1 << symsize) - 1 - nroots)) {
    rs = NULL;
    goto done;
  }

  // --- KLIPPER : Utilisation de l'instance statique ---
  // struct rs *rs = (struct rs *)calloc(1, sizeof(struct rs)); -> RETIRÉ

  rs->mm = symsize;
  rs->nn = (1 << symsize) - 1;
  rs->pad = pad;

  // --- KLIPPER : Branchement sur les tableaux statiques ---
  rs->alpha_to = static_alpha_to;
  rs->index_of = static_index_of;

  /* Generate Galois field lookup tables */
  rs->index_of[0] = A0; /* log(zero) = -inf */
  rs->alpha_to[A0] = 0; /* alpha**-inf = 0 */
  sr = 1;
  for (i = 0; i < rs->nn; i++) {
    rs->index_of[sr] = i;
    rs->alpha_to[i] = sr;
    sr <<= 1;
    if (sr & (1 << symsize))
      sr ^= gfpoly;
    sr &= rs->nn;
  }
  if (sr != 1) {
    /* field generator polynomial is not primitive! */
    rs = NULL;
    goto done;
  }

  /* Form RS code generator polynomial from its roots */
  // --- KLIPPER : Branchement sur le tableau statique ---
  rs->genpoly = static_genpoly;

  rs->fcr = fcr;
  rs->prim = prim;
  rs->nroots = nroots;

  /* Find prim-th root of 1, used in decoding */
  for (iprim = 1; (iprim % prim) != 0; iprim += rs->nn)
    ;
  rs->iprim = iprim / prim;

  rs->genpoly[0] = 1;
  for (i = 0, root = fcr * prim; i < nroots; i++, root += prim) {
    rs->genpoly[i + 1] = 1;

    /* Multiply rs->genpoly[] by  @**(root + x) */
    for (j = i; j > 0; j--) {
      if (rs->genpoly[j] != 0)
        rs->genpoly[j] =
            rs->genpoly[j - 1] ^
            rs->alpha_to[modnn(rs, rs->index_of[rs->genpoly[j]] + root)];
      else
        rs->genpoly[j] = rs->genpoly[j - 1];
    }
    /* rs->genpoly[0] can never be zero */
    rs->genpoly[0] =
        rs->alpha_to[modnn(rs, rs->index_of[rs->genpoly[0]] + root)];
  }
  /* convert rs->genpoly[] to index form for quicker encoding */
  for (i = 0; i <= nroots; i++)
    rs->genpoly[i] = rs->index_of[rs->genpoly[i]];
done:;
}
