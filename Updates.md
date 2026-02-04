## 4 Février
 *  Ajout d'un fichier Python "visualizer.py" permettant de générer des graphiques démontrant la faisabilité du projet :
    - classe SMV_histo_Visualizer
    - classe BER_evaluation_Visualizer

 *  Et justifiant le choix technique du Spatial Majority Voting (SVM) :
    - classe Theoretical_SMV_Visualizer

## 16 Janvier 
 *  Implémentation d'authentification Zero knowledge proof, selon le protocole de Schnorr non interactif dans src/authentification/src/zkp_simulation.py
    
    - Création des classes MCU, HOST, et ZKPParametres pour simuler le protocoles
    - Création des fonctions pour génerer les parametres du protocole dans src/authentification/src/zkp_params.py


 * Implémentation des tests du protocoles avec Pytest
    
 * Explication du protocole dans src/authentification/src/Explication

## 12 Janvier : 
 * Ajout de la brache dev 
 * Ajout des classes Pre_processing pour le traitement des données sram brut, statistics pour les differents stats des données brut
 * Mise a jour de la base de données
 

## Décembre 2025
- Application d’un **masque sur la SRAM brute** :  
  - Le masque a été récupéré via Python après plusieurs tests.  
  - Implémentation sur MCU : seuls les **bits stables** sont conservés et stockés dans la **zone no-init**.  
  - Étude des **ECC** en particulier **BCH**
  - Étude des fonctions cryptographiques et les protocoles d'authentification 

---
## Novembre 2025
- Début du travail sur la **SRAM PUF** :  
  - Lecture de la SRAM brute sur deux MCU à l’initialisation, via une fonction appelée au début du **Reset Handler**, avec stockage dans la zone **no-init** déclaré dans le linker script.  
  - Création d’une **base de données** pour plusieurs cold-starts des MCU.  
  - Analyse des **bits instables** pour déterminer le type d’**ECC** à utiliser.  

---

## Octobre 2025
- Recherche bibliographique et étude des implémentations de PUF sur GitHub :  
  - Exploration des différents types de PUF (SRAM, Arbiter, Ring Oscillator, XOR, etc.).  
  - Analyse des méthodes d’implémentation matérielle et logicielle.  

---




