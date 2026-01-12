import hashlib
import random


class MCU:
    def __init__(self, puf_bits):
        self.puf = puf_bits

    def generate_proof(self, challenge):
        data = self.puf + str(challenge)

        proof = hashlib.sha256(data.encode()).hexdigest()
        return proof
