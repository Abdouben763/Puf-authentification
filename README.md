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
|-- docs/ # Documentation technique et datasheets
|   |-- BIGTREETECH SKR 3 user manual-1.pdf
|   |-- stm32f103c8.pdf
|   |-- stm32l152ze-1.pdf
|-- src/ # code source du projet 
|   |-- Analyse/ Scripts python d'Analyse et traitement des données PUF
|   |   |-- data/ # Les bases de données sqlite
|   |   |   |-- puf_data.db
|   |   |   |-- puf_Matheodata.db
|   |   |-- Database_manager.py
|   |   |-- __init__.py
|   |   |-- main.py 
|   |   |-- Pre_Processing.py
|   |   |-- Puf_analyzer.py
|   |   |-- Serial_Connection.py
|   |   |-- Statistics.py
|   |-- Authentification/ # Systéme d'Authentification zero knowledge proof 
|   |   |-- src/
|   |   |   |-- __init__.py
|   |   |   |-- zkp_params.py
|   |   |   --- zkp_simulation.py
|   |   |-- tests/
|   |   |   |-- __init__.py
|   |   |   |-- zkp_test.py
|   |   |-- Explication.md
|   |-- FPGA/
|   |-- Sram_puf/ # Implémentation firmware pour les mcus
|       |-- Device_STM32F103/
|       |-- Device_STM32L152/
|           |-- cmake/
|           |-- Core/
|           |-- Drivers/
|           |-- CMakeLists.txt
|           |-- CMakePresets.json
|           |-- Device_STM32L152.ioc
|           |-- Makefile
|           |-- startup_stm32l152xe.s
|           |-- STM32L152XX_FLASH.ld
|-- README.md
|-- tree-md.sh
|-- Updates.md


## Contributeurs

- **Abderrahmane Benchikh**
- **Mathéo Vasseur**
- **Rehab Essaid** 

## Encadrants
-- **Damien Hardy**
-- **Jordane Lorandel**
