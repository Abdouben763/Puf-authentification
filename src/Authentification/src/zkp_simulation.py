import hashlib
import random
import secrets
from sympy import isprime


"""Simulation d'une authentification zero knowledge proof"""


class ZKPParameters:
    """
    Paramètres publique du protocole
    p = Grand nombre premier

    p = k * q + 1 # Nombre premier de sophie germain

    q = Ordre de sous groupe grand nombre premier qui divise (p - 1)

    g = Generateur du groupe

    """

    def __init__(self, k=124):

        self.q = 76799871165011928993522680505577436888599854889847412215087458686359240791717

        assert isprime(self.q)

        self.p = 9523184024461479195196812382691602174186382006341079114670844877108545858172909

        assert isprime(self.p)

        assert self.p == k * self.q + 1

        assert (self.p - 1) % self.q == 0, f"q = {self.q} ,ne divise pas p-1 = {self.p - 1}"

        while True:

            self.g = pow(2, (self.p - 1) // self.q, self.p)

            if self.g != 1:
                break

        assert pow(self.g, self.q, self.p) == 1


class MCU:
    """
    params :
        Parametres du zkp protocole

    puf :
        La clé secrete du MCU inconnue pour l'host

    public_key :
        La clé publique calculé
            public_key  = g^puf mod p
    """

    def __init__(self, params, name="stm32"):

        self.params = params
        self.name = name
        self.puf = random.randint(1, params.q - 1)
        self.public_key = pow(self.params.g, self.puf, self.params.p)

    def get_public_key(self):
        """Getter pour la clé publique"""
        return self.public_key

    def generate_proof(self):
        """
        Génère une preuve zkp selon le protocole schnnor non interactif
        Étapes :
            1. Générer un nombre aléatoire 'r' dans [1, q-1]
            2. Calculer l'engagement "commit = g^r mod p "
            3. Calculer le challenge :
                - challenge = hash(g, q, public_key, commit) mod q
                - La reduction modulo q garantit que le challenge appartien au méme sous groupe que la clé secrete

            4. Calculer la réponse :
                - response = (r + puf * challenge) mod q

        """
        # TODO : Ajouter un contexte au hash pour eviter les replay attack
        # 1. Générer r aléatoire
        r = secrets.randbelow(self.params.q - 1) + 1

        # 2. Calculer engagement  commit = g^r mod p
        commit = pow(self.params.g, r, self.params.p)

        # 3. Calculer c = hash(g, q , h , u)
        data = f"{self.params.g}{self.params.q}{self.public_key}{commit}".encode()

        challenge = int.from_bytes(hashlib.sha256(data).digest(), "big") % self.params.q

        # 4. calculer réponse  response = r + puf*challenge mod q
        response = (r + self.puf * challenge) % self.params.q

        return (commit, response)


class HOST:
    def __init__(self, params):
        self.params = params
        self.registred_mcus = {}

    def register_mcu(self, mcu_id, public_key):
        """
        Enregistrer un MCU avec son id et sa clé publique
        {
            "mcu_id" : "public_key"

        }
        """
        self.registred_mcus[mcu_id] = public_key

    def verify_proof(self, mcu_id, commit, response):
        """
        Verification de la preuve reçu du MCU:
        Parametres :
        - mcu_id
        - commit : engagemnt envoyé par le MCU
        - Response : réponse du MCU

        ETAPES :
        1. Vérifier que le MCU est enregistré et récuperer sa clé

        2. Calculer le challenge coté hôte :
            - challenge_host = hash(g, q, public_key, commit) mod q
            - Cela reroduit le challenge calculé par le MCU

        3. verifier l'equation de Schnorr :
            - g^response = commit * public_key^challenge_host (mod p)
            return :
            True si la verification réussit
            False sinon

        """
        if mcu_id not in self.registred_mcus:
            return False

        public_key = self.registred_mcus[mcu_id]

        # TODO : Ajouter un contexte au hash pour eviter les replays attack

        data = f"{self.params.g}{self.params.q}{public_key}{commit}".encode()
        c_calculated = int.from_bytes(hashlib.sha256(data).digest(), "big") % self.params.q

        left = pow(self.params.g, response, self.params.p)
        right = (commit * pow(public_key, c_calculated, self.params.p)) % self.params.p

        if left == right:
            print("Authentification réussie")
            return True

        else:
            print("Authentification échouée ")
            return False


if __name__ == "__main__":
    print("Test de l'authentification ZKP")

    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    # Phase enregistrement
    print(70 * "=")
    print("Phase enregistrement")
    host.register_mcu(mcu.name, mcu.get_public_key())
    print(f"MCU enregistré {mcu.name}, {mcu.get_public_key()}")
    # Phase authentification
    print(70 * "=")
    print("Phase authentification")
    commit, response = mcu.generate_proof()
    result = host.verify_proof(mcu.name, commit, response)
