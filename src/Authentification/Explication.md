# Zero-Knowledge Proof avec le protocole Schnorr (non interactif)

## Notations

### Groupe \(G\)
Un **groupe mathématique fini et cyclique**.  
- Dans Schnorr, \(G\) est souvent l’ensemble des entiers non nuls modulo \(p\).  

### Ordre du groupe \(q\)
L’**ordre** du groupe est le nombre total d’éléments q = |G|
Il satifait : g^q mod p = e # élément neutre


## Protocole Schnorr non interactif (Fiat-Shamir)

Le but : **prouver la connaissance d’une clé secrète x sans la révéler**.  

### Étapes côté MCU (prover) :

1. **Génération d’un engagement**  
   - Choisir un nombre aléatoire `r ∈ [1, q-1]`  
   - Calculer l’engagement : `commit = g^r mod p `

2. **Calcul du challenge (Fiat-Shamir)**  
- Calculer un hash des valeurs publiques et de l’engagement :  
`challenge = hash(g, q, y , commit)` avec y : clé publique

3. **Calcul de la réponse**  
- Combiner le secret `x` et le challenge pour obtenir :  
`response =(r + x * challenge) mod q `

4. **Envoi de la preuve**  
- Le MCU envoie `(commit, response)` au vérificateur.

## Étapes côté Host (verificateur) :

1. **Récupérer la clé publique** `y = g^x mod p` du MCU.

2. **Recalculer le challenge** : 
`challenge_host = hash(g, q , y, commit) mod p `

3. **Vérifier l’équation Schnorr** :  
`g^response = commit * y^challenge_host mod p`

- Si l’égalité est vraie, la preuve est valide et le MCU est authentifié **sans révéler sa clé secrète**.

```mermaid
sequenceDiagram
    autonumber
    participant K as Klipper (Host)<br/>Possède Clé Publique (Y)
    participant S as MCU <br/>Possède PUF (SRAM)

    Note over K, S: Phase 1 : Challenge (Anti-Replay)
    
    K->>K: Génère un nombre aléatoire<br/>(Nonce)
    K->>S: Envoie le Nonce
    
    Note over S: Le Nonce garantit que la<br/>preuve sera unique à cet instant T.

    rect rgb(255, 245, 235)
    Note over K, S: Phase 2 : Calcul de la Preuve (ZKP)
    
    S->>S: ⚙️ PUF + Helper Data → Récupère x (Clé Privée)
    S->>S: Génère aléatoire r
    S->>S: Calcule Engagement : R = G * r
    
    Note right of S: C'est ici qu'on lie le Nonce au calcul<br/>pour empêcher le Rejeu
    S->>S: Calcule c = Hash(q || G || Y || R || Nonce)
    
    S->>S: Calcule Réponse : s = r + c * x
    
    S->>K: Envoie la Preuve (R, s)
    
    S->>S: Efface x et r de la RAM
    Note right of S: La clé x n'existe plus en clair.
    end

    rect rgb(240, 255, 240)
    Note over K, S: Phase 3 : Vérification (Zero Knowledge)
    
    Note left of K: Klipper n'a jamais vu x.<br/>Il utilise Y (Public).
    K->>K: Recalcule c' = Hash(q || G || Y || R || Nonce)
    
    K->>K: Vérifie l'équation :<br/>G * s == R + (Y * c')
    
    alt Si Égalité
        K->>K: ✅ AUTHENTIFICATION RÉUSSIE
    else Si Différence
        K->>K: ❌ REJET (Attaque détectée)
    end
    end

