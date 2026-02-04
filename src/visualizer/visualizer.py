import os
import numpy as np
import matplotlib
matplotlib.use('Agg') 
import matplotlib.pyplot as plt
import scipy.stats as stats
from scipy.special import comb
from sklearn.metrics import roc_curve, auc

class Theoretical_SMV_Visualizer:
    def __init__(self, n_values, ber_values, output_path, num_source_bits):
        self.n_values = n_values
        self.ber_values = ber_values
        self.output_path = output_path
        self.num_source_bits = num_source_bits

    def plot(self):
        current_dir = os.getcwd()

        # --- 1. CONFIGURATION ---
        RAW_BER = self.ber_values 
        N_VALUES = self.n_values 

        # --- 2. CALCUL THÉORIQUE ---
        theoretical_ber = []
        for n in N_VALUES:
            majority = (n // 2) + 1
            prob_error = 0
            for k in range(majority, n + 1):
                prob_error += comb(n, k) * (RAW_BER**k) * ((1-RAW_BER)**(n-k))
            theoretical_ber.append(prob_error)

        # --- 3. SIMULATION PRATIQUE (CORRIGÉE) ---
        num_source_bits = self.num_source_bits

        simulated_ber = []

        for n in N_VALUES:
            # A. On génère la clé source 
            source_key = np.random.randint(0, 2, num_source_bits)
            
            # B. SIMULATION DE L'ENCODAGE : On duplique chaque bit N fois
            encoded_signal = np.repeat(source_key, n)
        
            # C. SIMULATION DU CANAL BRUITÉ (SRAM)
            total_bits = len(encoded_signal)
            noise_mask = np.random.choice([0, 1], size=total_bits, p=[1-RAW_BER, RAW_BER])
            noisy_read = encoded_signal ^ noise_mask
            
            # D. DÉCODAGE (VOTE MAJORITAIRE)
            blocks = noisy_read.reshape(-1, n)
            
            # On fait la somme par ligne
            sums = np.sum(blocks, axis=1)
            
            # Si somme > N/2, on décide que c'est un 1, sinon 0
            voted_key = (sums > (n/2)).astype(int)
            
            # E. COMPARAISON
            errors = np.sum(voted_key != source_key)
            ber = errors / len(voted_key)
            simulated_ber.append(ber)

        # --- 4. GÉNÉRATION DU GRAPHIQUE ---
        fig, ax1 = plt.subplots(figsize=(10, 6))

        color = 'tab:blue'
        ax1.set_xlabel('Facteur de Répétition (N)')
        ax1.set_ylabel('Taux d\'erreur résiduel (BER)', color=color)

        # Théorie
        ax1.semilogy(N_VALUES, theoretical_ber, '--', color='navy', label='Théorie (Binomiale)')
        # Simulation (Doit maintenant suivre la théorie !)
        ax1.semilogy(N_VALUES, simulated_ber, 'o-', color='#1f77b4', label='Simulation (Données Réelles)')

        ax1.tick_params(axis='y', labelcolor=color)
        ax1.grid(True, which="both", ls="-", alpha=0.5)

        # Seuil ECC
        ax1.axhline(y=0.01, color='green', linestyle=':', label='Seuil tolérance ECC (Ex: 1%)')

        ax1.legend(loc='upper right')
        plt.title(f"Optimisation du Vote Majoritaire (BER Initial = {RAW_BER*100}%)")

        # --- SAUVEGARDE ---
        output_filename = "graphique_justification_SMV.png"
        full_path = os.path.join(current_dir, output_filename)
        plt.savefig(full_path, dpi=300)
        print(f"Graphique généré : {full_path}")

class SMV_histo_Visualizer:

    def __init__(self, mu_intra, sigma_intra, mu_inter, sigma_inter, n_samples=10000):
        self.mu_intra = mu_intra
        self.sigma_intra = sigma_intra
        self.mu_inter = mu_inter
        self.sigma_inter = sigma_inter
        self.n_samples = n_samples


    def plot(self):
        # --- 1. PARAMÈTRES ---
        # Intra : la puce avec elle-même (BER)
        mu_intra = self.mu_intra
        sigma_intra = self.sigma_intra

        # Inter : la puce avec une autre (unicité)
        mu_inter = self.mu_inter
        sigma_inter = self.sigma_inter

        N_SAMPLES = self.n_samples

        # --- 2. GÉNÉRATION DES DONNÉES SIMULÉES ---
        intra_dist = np.random.normal(mu_intra, sigma_intra, N_SAMPLES)
        inter_dist = np.random.normal(mu_inter, sigma_inter, N_SAMPLES)

        # Nettoyage (pas de valeurs <0 ou >1)
        intra_dist = np.clip(intra_dist, 0, 1)
        inter_dist = np.clip(inter_dist, 0, 1)

        # --- 3. PRÉPARATION GRAPHIQUE ---
        fig, (ax1) = plt.subplots(1, 1, figsize=(7, 6))

        # --- GRAPHIQUE 1 : HISTOGRAMME INTRA VS INTER ---
        bins = np.linspace(0, 1, 100)

        ax1.hist(intra_dist, bins, alpha=0.6, label='Intra-Chip (Fiabilité)', color='green', density=True)
        ax1.hist(inter_dist, bins, alpha=0.6, label='Inter-Chip (Unicité)', color='red', density=True)

        # Ajout des courbes gaussiennes lissées par dessus
        x = np.linspace(0, 1, 1000)
        p_intra = stats.norm.pdf(x, mu_intra, sigma_intra)
        p_inter = stats.norm.pdf(x, mu_inter, sigma_inter)
        ax1.plot(x, p_intra, 'k--', linewidth=1)
        ax1.plot(x, p_inter, 'k--', linewidth=1)

        ax1.set_title("Distributions des distances de Hamming")
        ax1.set_xlabel("Distance de Hamming normalisée (%)")
        ax1.set_ylabel("Densité de probabilité")
        ax1.legend()
        ax1.grid(True, alpha=0.3)

        # Zone de séparation
        ax1.annotate('Marge de sécurité', xy=(0.32, 1), xytext=(0.32, 5),
                    arrowprops=dict(facecolor='black', shrink=0.05), ha='center')

        # --- SAUVEGARDE ---
        plt.tight_layout()
        plt.savefig("histo_hammingDistance.png", dpi=300)
        print("Graphique généré : histo_hammingDistance.png")

class BER_evaluation_Visualizer:
    def __init__(self, N, ECC_LIMIT):
        self.N = N
        self.ECC_LIMIT = ECC_LIMIT
        

    def plot(self):
        # --- PARAMÈTRES ---
        N = self.N
        ECC_LIMIT = self.ECC_LIMIT

        # On fait varier le BER brut de 0% à 50%
        input_ber_range = np.linspace(0, 0.50, 200)

        # --- CALCUL THÉORIQUE (Loi Binomiale) ---
        output_ber = []
        majority = (N // 2) + 1

        for p in input_ber_range:
            p_fail = 0
            for k in range(majority, N + 1):
                p_fail += comb(N, k) * (p**k) * ((1-p)**(N-k))
            output_ber.append(p_fail)

        # --- GRAPHIQUE ---
        fig, ax = plt.subplots(figsize=(10, 6))

        # Tracer la courbe (Échelle Log pour bien voir la chute)
        ax.semilogy(input_ber_range * 100, output_ber, color='#d62728', linewidth=2, label=f'Sortie Vote Majoritaire (N={N})')

        # --- ZONES ET ANNOTATIONS ---

        # 1. Ton Point de Fonctionnement Actuel
        current_raw_ber = 0.172 # 17.2%
        current_residual = output_ber[np.searchsorted(input_ber_range, current_raw_ber)]
        ax.plot(current_raw_ber*100, current_residual, 'bo', markersize=8, label='Ton système (17.2%)')
        ax.annotate('Nous sommes ici\n(Zone Sûre)', 
                    xy=(current_raw_ber*100, current_residual), 
                    xytext=(current_raw_ber*100 + 5, current_residual * 100),
                    arrowprops=dict(facecolor='black', shrink=0.05))

        # 2. La Ligne de Panne (Limite ECC)
        ax.axhline(ECC_LIMIT, color='green', linestyle='--', label=f'Limite Correction ECC ({ECC_LIMIT*100}%)')

        # 3. Trouver le Point de Rupture 
        limit_index = np.where(np.array(output_ber) > ECC_LIMIT)[0][0]
        break_point_ber = input_ber_range[limit_index]

        ax.axvline(break_point_ber*100, color='gray', linestyle=':', alpha=0.5)
        ax.annotate(f'POINT DE RUPTURE\nBER Brut ≈ {break_point_ber*100:.1f}%', 
                    xy=(break_point_ber*100, ECC_LIMIT), 
                    xytext=(break_point_ber*100 - 15, ECC_LIMIT * 50),
                    color='red', fontweight='bold',
                    arrowprops=dict(facecolor='red', shrink=0.05))

        ax.set_title(f"Analyse de Sensibilité : Jusqu'où la SRAM peut-elle se dégrader ? (N={N})")
        ax.set_xlabel("Bruit Brut de la SRAM (Intra BER en %)")
        ax.set_ylabel("Taux d'erreur Résiduel (Après Vote)")
        ax.set_xlim(0, 40) 
        ax.set_ylim(1e-6, 1) 
        ax.grid(True, which="both", alpha=0.3)
        ax.legend(loc="lower right")

        ax.fill_between(input_ber_range*100, 1e-6, output_ber, where=(input_ber_range <= break_point_ber), color='green', alpha=0.1, label="Zone Fonctionnelle")
        ax.fill_between(input_ber_range*100, 1e-6, output_ber, where=(input_ber_range > break_point_ber), color='red', alpha=0.1, label="Zone de Panne")

        # --- SAUVEGARDE ---
        plt.savefig("courbe_BER_limite.png", dpi=300)
        print(f"Graphique généré : courbe_BER_limite.png")
        print(f"Le système casse théoriquement si le BER dépasse {break_point_ber*100:.2f}%")

if __name__ == "__main__":
    visualizer = Theoretical_SMV_Visualizer(
        n_values=range(1, 22, 2),
        ber_values=0.172,
        output_path="graphique_justification_SMV.png",
        num_source_bits=10000
    )
    visualizer.plot()

    histo_visualizer = SMV_histo_Visualizer(
        mu_intra=0.172,
        sigma_intra=0.015,
        mu_inter=0.48,
        sigma_inter=0.02
    )
    histo_visualizer.plot()

    ber_visualizer = BER_evaluation_Visualizer(
        N=13,
        ECC_LIMIT=0.01
    )
    ber_visualizer.plot()

