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

