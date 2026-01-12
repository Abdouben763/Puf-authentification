import numpy as np


class DataPreProcessor:
    def __init__(self, raw_data):
        self.raw_data = raw_data
        self.mask = None
        self.unstable_bits = set()

    def build_mask(self):
        bit_matrix = np.array(
            [[int(b) for b in bits] for bits in self.raw_data.values()]
        )
        mean_bits = np.mean(bit_matrix, axis=0)
        mask = []
        for i, m in enumerate(mean_bits):
            if m == 0.0:
                mask.append("0")
            elif m == 1.0:
                mask.append("1")
            else:
                mask.append("X")
                self.unstable_bits.add(i)

        self.mask = "".join(mask)
        return self.mask

    def apply_mask(self, bitstring):
        return "".join(
            bit
            for i, bit in enumerate(bitstring)
            if i not in self.unstable_bits
        )

    def get_unstable_bits(self):
        return self.unstable_bits
