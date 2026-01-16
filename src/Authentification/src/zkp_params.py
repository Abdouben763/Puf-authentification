import secrets
from sympy import isprime

""" Fonction pour généré les parametres du protocole ZKP
p : nombre premier du sophie germain p = k * q + 1
q : nombre premier qui divise (p - 1)

"""


def generate_prime_number(nb_bits):

    while True:
        q = secrets.randbits(nb_bits)

        q |= 1 << (nb_bits - 1)

        q |= 1

        if isprime(q):
            print("prime number found")
            return q


def generate_p_with_q(q, max_attempts=10000):

    k = 2
    attempts = 0
    while attempts < max_attempts:
        p = k * q + 1
        if isprime(p):
            print("p prime found ")
            return p, k
        k += 2
        attempts += 1

    raise ValueError("p not found")
