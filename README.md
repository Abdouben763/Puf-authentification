# Projet PUF pour Authentification d’une Imprimante 3D Klipper

## Description

Ce projet consiste à concevoir, implémenter et analyser des **PUFs (Physical Unclonable Functions)** pour créer un mécanisme d’**authentification matérielle** pour une imprimante 3D utilisant Klipper.

Le projet inclut :

- Étude de différents types de PUF  
- Implémentation sur **FPGA** et **MCU**  
- Tests de performances et robustesse  
- Intégration d’un protocole d’authentification basé sur PUF dans Klipper

---

## Objectifs

1. **Étude des types de PUF** : unicité, stabilité, fiabilité, influence de la tension/température  
2. **Implémentation matérielle** sur FPGA et MCU  
3. **Analyse et caractérisation** : taux d’erreurs (BER), correction avec ECC ou fuzzy extractor  
4. **Authentification Klipper** : challenge-response pour autoriser ou refuser le contrôle de l’imprimante#

## Technologies utilisées

- **Matériel** : MCU (STM32L152RE, STM32F103RB, SKR3)  
- **Logiciel** : Python, C, SQLite pour stockage challenges/réponses, Make, Cmake

# Structure des fichiers
/mse12025_puf/ 
 * firmware/ # Klippuf : firmware STM32 et bibliothèques (Reed-Solomon, SHA-256, TomsFastMath)
 * klipper_module/ # Klippuf : module Python pour Klipper
 * install.sh # Installation de Klippuf dans Klipper
 * docs/ # Documentation technique et datasheets
   * BIGTREETECH SKR 3 user manual-1.pdf
   * stm32f103c8.pdf
   * stm32l152ze-1.pdf
 * src/ # Code source du projet
   * Analyse/ # Scripts python d'Analyse et traitement des données PUF
     * data/ # Les bases de données sqlite
       * puf_data.db
       * puf_Matheodata.db
     * Database_manager.py
     * __init__.py
     * main.py
     * Pre_Processing.py
     * Puf_analyzer.py
     * Serial_Connection.py
     * Statistics.py
   * Authentification/ # Systéme d'Authentification zero knowledge proof 
     * src/
       * __init__.py
       * zkp_params.py
       * zkp_simulation.py
     * tests/
       * __init__.py
       * zkp_test.py
     * Explication.md
   * FPGA/
   * Sram_puf/ # Implémentation firmware pour les mcus
   * Device_STM32F103/
   * Device_STM32L152/
   * cmake/
   * Core/
   * Drivers/
   * CMakeLists.txt
   * CMakePresets.json
   * Device_STM32L152.ioc
   * Makefile
   * startup_stm32l152xe.s
   * STM32L152XX_FLASH.ld
 * README.md
 * TREE.md
 * tree-md.sh*
 * Updates.md

## Klippuf : Zero Trust Architecture pour Klipper

Klippuf est un module de sécurité avancé basé sur les **PUF** (*Physical Unclonable Functions*) pour l'écosystème Klipper.

### Fonctionnalités principales :
* **Identité Matérielle Unique (PUF)** : Chaque puce de silicium a son idendité numérique unique gravée au moment de la production.
* **Zero-Knowledge Proof asymétrique** : Authentification via le protocole de Schnorr. La clé secrète ne sort pas du microcontrôleur.
* **Correction d'Erreurs Embarquée** : Algorithme Reed-Solomon exécuté directement sur le MCU éliminer le bruit de la SRAM.
* **Gestion Centralisée (SQLite)** : Base de données intégrée à Klipper pour gérer l'enrôlement et l'authentification de multiples MCU.
* **Installation rapide et facile** : Script d'installation s'intégrant au système de build de Klipper (Makefile & Kconfig).

---
### Prérequis :
1. Un système hôte (Raspberry Pi, PC Linux) exécutant **Klipper** dans un dossier ~/Projects/.
*Pour installer Klipper, se référer au [dépôt Klipper](https://github.com/Klipper3d/klipper) et à la [documentation Klipper](https://www.klipper3d.org/fr/)* 
2. Une board SKR3 (Klippuf a été développé et testé sur le STM32H723).
3. Une carte SD (idéalement 8 ou 16 Go) d'une seule partition formattée en fat32.
4. Une interface web et API pour klipper (Mainsail, Moonraker ont été utilisés pour tester klippuf). *Pour installer et mettre en place une interface web, se référer à [KIAUH](https://github.com/dw-0/kiauh) (Klipper Install And Update Helper)*
--- 

### Installation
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

### Compilation et flash :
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

### Utilisation :
Toutes les intéractions peuvent s'effectuer depuis votre interface web (Mainsail / Fluidd).

#### 1\. Enrôler une nouvelle carte (Enrollment Mode)
Une fois la carte flashée avec le firmware d'enrôlement :
```bash
PUF_ENROLL MCU_ID=...
```
Klippuf va déclencher tout le système d'enrôlement et extraire la clé publique pour l'enregistrer dans la base de données SQLite de klipper.

#### 2\. Authentifier l'imprimante (Reconstruct Mode)
Une fois la carte flashée avec le firmware de reconstruction :
```bash
PUF_AUTH MCU_ID=...
```
Le MCU (prouveur) envoie sa preuve au PC hôte (vérifieur) et le PC hôte calcule la vérification de son côté :
* Si la preuve est la bonne (l'imprimante et sa carte correspondent): l'accès est **autorisé** et l'imprimante peut fonctionner normalement #TODO
* Si la preuve est incorrecte (l'imprimante et sa carte ne correspondent pas) : l'accès est **refusé** et l'imprimante de démarre pas #TODO

---

## Sources

Voici la liste des sources que nous avons utilisées pour mener à bien notre projet : 

### Théorie des PUF et Fuzzy Extractors
* **Fuzzy Extractors: How to Generate Strong Keys from Biometrics and Other Noisy Data**
    [Lire le papier](https://arxiv.org/pdf/cs/0602007)  
    *Papier décrivant comment transformer une donnée bruitée (SRAM) en une clé cryptographique stable.*

* **Physically Unclonable Functions: Constructions, Properties and Applications**
    [Lire la thèse](http://ndl.ethernet.edu.et/bitstream/123456789/36780/1/15.pdf)  
    *Thèse de référence validant la construction "Code-Offset" utilisée dans notre architecture.*

* **Helper Data Algorithms for PUF-Based Key Generation**
    [Lire l'analyse](https://lirias.kuleuven.be/retrieve/334181)  
    *Vue d'ensemble et analyse comparative des algorithmes de données auxiliaires.*

### Implémentation et Optimisation
* **Low-overhead implementation of a soft decision helper data algorithm for SRAM PUFs**
    [Lire le papier](https://pdfs.semanticscholar.org/e32c/fa715392d9aaadc5b53e5b3fba88ca4a8b7f.pdf)  
    *Étude sur l'optimisation des algorithmes PUF pour des environnements contraints.*

* **Efficient Helper Data Key Extractor on FPGAs**
    [Lire le chapitre](https://link.springer.com/chapter/10.1007/978-3-540-85053-3_12)  
    *Ressource utile pour l'optimisation matérielle des extracteurs de clés.*

* **Software-Based PUF (Reference Implementation)**
    [Voir le dépôt GitHub](https://github.com/Tribler/software-based-PUF)  
    *Implémentation de référence d'une SRAM PUF logicielle (Open Source), démontrant la faisabilité sur des microcontrôleurs COTS.*

### Protocole Cryptographique
* **ZKDocs: Zero Knowledge Protocols (Schnorr)** [Documentation ZKP](https://www.zkdocs.com/docs/zkdocs/zero-knowledge-protocols/schnorr/)  
    *Référence technique pour l'implémentation du protocole d'identification asymétrique.*

## Contributeurs

- **Abderrahmane Benchikh**
- **Mathéo Vasseur**
- **Rehab Essaid** 

## Encadrants
-- **Damien Hardy**
-- **Jordane Lorandel**
