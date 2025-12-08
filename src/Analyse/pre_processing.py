class PufAnalyzer:
    def __init__(self, puf_data, ref_test=1):
        self.puf_data = puf_data
        self.ref_test = ref_test
        self.mask = ""
        self.unstable_bits = []

    def define_mask(self):
        stable = list(self.puf_data[self.ref_test])
        for test_id, bitstring in self.puf_data.items():
            if test_id == self.ref_test:
                continue

            for i, bit in enumerate(bitstring):
                if stable[i] != bit:
                    stable[i] = "X"

        self.mask = "".join(stable)
        return self.mask

    def get_unstable_bits(self):
        self.unstable_bits = [
            i for i, bit in enumerate(self.mask) if bit == "X"
        ]
        return self.unstable_bits

    def apply_mask(self, test_id):
        test_bits = self.puf_data[test_id]
        stable_data = "".join(
            bit
            for i, bit in enumerate(test_bits)
            if i not in self.unstable_bits
        )
        return stable_data
