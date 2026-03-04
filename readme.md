# Klippuf : Zero Trust Architecture pour Klipper

Klippuf est un module de sécurité avancé basé sur les **PUF** (*Physical Unclonable Functions*) pour l'écosystème Klipper.

## Fonctionnalités principales :
* **Identité Matérielle Unique (PUF)** : Chaque puce de silicium a son idendité numérique unique gravée au moment de la production.
* **Zero-Knowledge Proof asymétrique** : Authentification via le protocole de Schnorr. La clé secrète ne sort pas du microcontrôleur.
* **Correction d'Erreurs Embarquée** : Algorithme Reed-Solomon exécuté directement sur le MCU éliminer le bruit de la SRAM.
* **Gestion Centralisée (SQLite)** : Base de données intégrée à Klipper pour gérer l'enrôlement et l'authentification de multiples MCU.
* **Installation rapide et facile** : Script d'installation s'intégrant au système de build de Klipper (Makefile & Kconfig).

---
## Prérequis :
1. Un système hôte (Raspberry Pi, PC Linux) exécutant **Klipper** dans un dossier ~/Projects/.
*Pour installer Klipper, se référer au [dépôt Klipper](https://github.com/Klipper3d/klipper) et à la [documentation Klipper](https://www.klipper3d.org/fr/)* 
2. Une board SKR3 (Klippuf a été développé et testé sur le STM32H723).
3. Une carte SD (idéalement 8 ou 16 Go) d'une seule partition formattée en fat32.
4. Une interface web et API pour klipper (Mainsail, Moonraker ont été utilisés pour tester klippuf). *Pour installer et mettre en place une interface web, se référer à [KIAUH](https://github.com/dw-0/kiauh) (Klipper Install And Update Helper)*
--- 

## Installation
1\. Clonez ce dépôt sur votre machine :
```bash
git clone 
cd klippuf
```

2\. Rendez le script d'installation exécutable et lancez-le :
```bash
chmod +x install.sh
./install.sh
```
Le script copiera les bibliothèques cryptographiques (TomsFastMath, Reed-Solomon), mettra à jour le système de compilation et liera le module Python à Klipper.

3\. Ajoutez la ligne suivante au fichier `printer.cfg` (généralement situé dans ~/printer_data/config/printer.cfg) pour activer le module Python :
```TOML
[puf_test]
```
---

## Compilation et flash :
Klippuf ajoute un nouveau menu de sécurité dans l'interface de configuration matérielle de Klipper.
Rendez-vous dans le dossier de Klipper et lancez la configuration :
```bash
cd ~/klipper
make menuconfig
```
Dans le menu, allez dans **"PUF Security Options" -> "PUF Operating Mode"**. Deux modes sont disponibles :

1. **Enrollment Mode (Mode Usine)** :
À compiler et flasher une seule fois lors de l'initialisation de la carte. Ce firmware, génère une clé secrète aléatoire, extrait la SRAM, génère le Helper Data et la clé publique du ZKP et les écrit dans la mémoire Flash du MCU.

2. **Reconstruct Mode (Mode Production)** :
Le firmware d'utilisation quotidienne. Il lit la Flash, reconstruit la clé publique à la volée via la SRAM et génère une preuve mathématiques qu'il envoie à l'hôte (PC linux, Raspberry PI) via USB.

Une fois le mode sélectionné, nettoyez le dossier de sortie Klipper et compilez le code :
```bash
make clean
make
```
Il faut maintenant flasher le MCU, pour ce faire suivez les étapes suivantes :

1. Copiez le fichier ~/Project/klipper/out/klipper.bin dans votre carte SD
2. Renommez le en `firmware.bin`
3. Insérez la carte SD dans la SKR3 débranchée puis branchez la. Vous devriez voir une led rouge clignoter.
4. (*optionnel*) Pour vérifier si le firmware a bien été flashé, vous pouvez remettre la carte SD dans votre PC et regarder si le fichier se trouvant dedans s'est bien changé en **FIRMWARE.CUR**.
---

## Utilisation :
Toutes les intéractions peuvent s'effectuer depuis votre interface web (Mainsail / Fluidd).

### 1\. Enrôler une nouvelle carte (Enrollment Mode)
Une fois la carte flashée avec le firmware d'enrôlement :
```bash
PUF_ENROLL MCU_ID=...
```
Klippuf va déclencher tout le système d'enrôlement et extraire la clé publique pour l'enregistrer dans la base de données SQLite de klipper.

### 2\. Authentifier l'imprimante (Reconstruct Mode)
Une fois la carte flashée avec le firmware de reconstruction :
```bash
PUF_AUTH MCU_ID=...
```
Le MCU (prouveur) envoie sa preuve au PC hôte (vérifieur) et le PC hôte calcule la vérification de son côté :
* Si la preuve est la bonne (l'imprimante et sa carte correspondent): l'accès est **autorisé** et l'imprimante peut fonctionner normalement #TODO
* Si la preuve est incorrecte (l'imprimante et sa carte ne correspondent pas) : l'accès est **refusé** et l'imprimante de démarre pas #TODO
---
