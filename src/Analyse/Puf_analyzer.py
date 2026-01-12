class PufAnalyzer:
    def __init__(self, puf_data, ref_test=1):
        self.puf_data = puf_data
        self.ref_test = ref_test
        self.mask = ""
        self.unstable_bits = []
