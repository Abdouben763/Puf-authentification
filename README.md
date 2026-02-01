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
