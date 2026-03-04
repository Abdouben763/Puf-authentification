#!/bin/bash

GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${BLUE}=== Installation du module KLIPPUF ===${NC}"

# Recherche du dossier Klipper
KLIPPER_DIR="${HOME}/Projects/klipper"
if [ ! -d "$KLIPPER_DIR" ]; then
    KLIPPER_DIR="${HOME}/klipper"
fi

echo "Dossier Klipper trouvé : ${KLIPPER_DIR}"

# Lien symbolique Python
echo "-> Configuration du module Python..."
ln -sf "${PWD}/klipper_module/puf_test.py" "${KLIPPER_DIR}/klippy/extras/puf_test.py"

# Copie du firmware générique
echo "-> Injection des fichiers C/H (Générique)..."
cp ./firmware/src/* "${KLIPPER_DIR}/src/" 2>/dev/null || true

# Copie du firmware STM32
echo "-> Injection des fichiers C/H (STM32)..."
cp ./firmware/stm32/* "${KLIPPER_DIR}/src/stm32/" 2>/dev/null || true

echo "-> Copie des bibliothèques externes (Reed-Solomon, SHA256, TomsFastMath)..."
cp -r ./firmware/reedsolo "${KLIPPER_DIR}/src/"
cp -r ./firmware/sha256 "${KLIPPER_DIR}/src/"
cp -r ./firmware/tomsfastmath "${KLIPPER_DIR}/src/"

echo "-> Patch du Makefile de Klipper..."
MAKEFILE_PATH="${KLIPPER_DIR}/src/Makefile"

# On nettoie l'ancien patch si l'utilisateur relance le script
if grep -q "### KLIPPUF BUILD RULES ###" "$MAKEFILE_PATH"; then
    echo "Ancien patch trouvé, mise à jour..."
    sed -i '/### KLIPPUF BUILD RULES ###/,/### END KLIPPUF ###/d' "$MAKEFILE_PATH"
fi

# Injection des nouvelles règles à la fin du fichier
cat << 'EOF' >> "$MAKEFILE_PATH"
### KLIPPUF BUILD RULES ###
dirs-y += src/reedsolo src/sha256
TFM_MODULES := addsub bin bit divide exptmod misc mul mont numtheory sqr
$(foreach d,$(TFM_MODULES),$(shell mkdir -p out/src/tomsfastmath/src/$(d)))

CFLAGS += -Isrc/tomsfastmath/src/headers
CFLAGS += -DTFM_ALREADY_SET -DFP_MAX_SIZE=1024 -DTFM_NO_ASM
INCLUDES += -I$(SRCDIR)/tomsfastmath/src/headers

TFM_BASE := tomsfastmath/src/
src-y += $(foreach d,$(TFM_MODULES),$(patsubst src/%,%,$(wildcard src/tomsfastmath/src/$(d)/*.c)))

src-y += reedsolo/fec.c reedsolo/init_rs_char.c reedsolo/encode_rs_char.c reedsolo/decode_rs_char.c sha256/sha256.c
src-y += puf_project.c stm32/puf_crypto.c stm32/puf_encode.c

# Fichiers compilés conditionnellement
src-$(CONFIG_PUF_ENROLLMENT_MODE) += puf_enroll.c stm32/puf_flash.c
src-$(CONFIG_PUF_RECONSTRUCT_MODE) += puf_reconstruct.c
### END KLIPPUF ###
EOF

echo "-> Patch du Kconfig de Klipper..."
KCONFIG_PATH="${KLIPPER_DIR}/src/Kconfig"

# Nettoyage de l'ancien patch si présent
if grep -q "### KLIPPUF KCONFIG ###" "$KCONFIG_PATH"; then
    echo "Ancien menu Kconfig trouvé, mise à jour..."
    sed -i '/### KLIPPUF KCONFIG ###/,/### END KLIPPUF KCONFIG ###/d' "$KCONFIG_PATH"
fi

# Injection du nouveau menu à la fin du fichier
cat << 'EOF' >> "$KCONFIG_PATH"
### KLIPPUF KCONFIG ###
menu "PUF Security Options"
    choice
        prompt "PUF Operating Mode"
        default PUF_RECONSTRUCT_MODE
        help
          Choisir le mode de fonctionnement principal du firmware PUF.
          Ne sélectionner qu'un seul mode à la fois.

        config PUF_ENROLLMENT_MODE
            bool "Enrollment Mode"
            help
              ENROLL : Compile le code d'enrôlement du MCU. À utiliser qu'au moment de l'usinage.

        config PUF_RECONSTRUCT_MODE
            bool "Reconstruct Mode"
            help
              RECONSTRUCT : Compile le code de reconstruction de la preuve. Mode d'utilisation courant.
    endchoice

    config PUF_DUMP_MODE
        bool "Enable PUF SRAM Dump Mode"
        default n
        help
          DEBUG : Active la commande puf_dump pour extraire la SRAM via USB.
endmenu
### END KLIPPUF KCONFIG ###
EOF

# Redémarrage final
echo "-> Redémarrage du service Klipper..."
sudo systemctl restart klipper

echo -e "${GREEN}KLIPPUF est installé avec succès !${NC}"
echo -e "1. Ajoutez [puf_test] dans votre printer.cfg."
echo -e "2. Allez dans le dossier Klipper, lancez 'make menuconfig' pour choisir le mode de fonctionnement (enrôlement ou reconstruction)."
echo -e "3. Lancez 'make' et flashez la board SKR3."
