"""rng.py — the game's random numbers (MoX/src/random.c)."""


class Rng:
    def __init__(self, seed):
        self.seed = seed & 0xFFFFFFFF

    def random(self, n):
        """Random(): 1..n"""
        seed = self.seed
        result = 0
        for _ in range(9):
            bit = (seed ^ (seed >> 1) ^ (seed >> 2) ^ (seed >> 4) ^ (seed >> 6) ^ (seed >> 31)) & 1
            result = (result << 1) | bit
            seed = (seed >> 1) | (bit << 31)
        self.seed = seed or 12478
        return result % n + 1

    def weighted_choice(self, weights):
        """Get_Weighted_Choice()"""
        weights = list(weights)
        while sum(weights) >= 512:
            weights = [weight >> 1 for weight in weights]
        if sum(weights) == 0:
            return 0
        remainder = self.random(sum(weights)) - weights[0]
        choice = 0
        while remainder > 0 and choice < len(weights) - 1:
            choice += 1
            remainder -= weights[choice]
        return choice
