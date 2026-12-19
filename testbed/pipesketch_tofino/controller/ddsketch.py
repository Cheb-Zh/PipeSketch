import math
from bisect import bisect_right
from itertools import accumulate


class DDSketchTofinoTheor:
    """
        Compute the lookup tables for computing the bucket index under DDSketch.


        Attributes
        ----------
        A: int
            The factor derived from accurancy alpha. It is the integer closed to log_{(1+alpha)/(1-alpha)} 2
        N: int
            Bit width of the values for quantial estimation.
        e: int
            Error bound for bucket index computation.
    """
    def __init__(self, A, N, e=1):
        if not isinstance(A, int) or A <= 0 or not isinstance(N, int) or N < 2:
            raise ValueError("A must be positive and N must be at least 2")
        if e != 1:
            raise ValueError("The included P4 supports one residual threshold (e=1)")
        self._factor_a = A
        self._N = N
        self._error_bound = e
        self._max_val = 2**N - 1
        self._f = max(0, math.ceil(- math.log2(2**(self._error_bound/self._factor_a) - 1)))
        self._max_error = self.compute_max_error()

    def get_fractional_bit_size(self):
        return self._f

    
    def compute_bucket_number(self):
        """
            Compute the required number of buckets
        """
        # the extra one bucket has the highest index and is used to store the number of value 0
        bucket_num = math.ceil(self._factor_a * math.log2(self._max_val)) + 2 
        return bucket_num

    def compute_max_error(self):
        """
            Compute the maximum error for the required fractional-bit size
        """
        return math.ceil(self._factor_a * math.log2(1 + 2**(-self._f) - 2**(-(self._N - 1))))

    def create_index_lookup_table(self):
        """
            Create the lookup table to compute index offset and shift for all m. Each entry
            contains the value for index offset (math.ceil(self._factor_a * math.log2(m))) and the threshold set.
            The lookup table is indexed by the the mantissa in fixed-point format
        """
        factor = 2**self._f
        lookup_table = []
        for i in range(factor):
            m = 1 + i/factor
            index_offset = math.ceil(self._factor_a * math.log2(m))
            threshold_set = self.math_m_threshold_set(m)
            entry = {
                "offset": index_offset,
                "threshold_set": threshold_set
            }
            lookup_table.append(entry)
        return lookup_table

    def math_m_threshold_set(self, m):
        """
            Compute the threshold set for a given m. Each threshold has a scaling factor
            2 ** (-(self._N-1)) to align the MSB position of the mantissa obtained in 
            the data plane.
        """
        index_offset = math.ceil(self._factor_a * math.log2(m))
        min_unit = 2 ** (-(self._N-1))
        max_threshold = (2**(-self._f) - 2**(-(self._N - 1))) / min_unit # nomarlized to the minimum unit
        val_for_invalid_threshold = 2**(self._N-1) - 1
        
        exit_loop = False
        threshold_set = [0] * self._max_error
        for i in range(self._max_error):
            thr = math.floor((2**((index_offset + i)/self._factor_a) - m) / min_unit) + 1
            if thr > max_threshold:
                exit_loop = True
                for j in range(i, self._max_error, 1):
                    threshold_set[j] = val_for_invalid_threshold
            else:
                threshold_set[i] = thr
            if exit_loop:
                break
        return threshold_set

class BucketRangeExhausted(ValueError):
    """The sketch has no higher bucket representative for the next queue bound."""


class DDSketchQuantile:
    """Reusable batch quantile engine; the final bucket stores zero values.

    One C-level cumulative pass per changed summary, then C-level binary searches
    for all ranks. Representatives are precomputed once, not exponentiated in the
    feedback loop. Counts are validated at the manager's snapshot boundary.
    """

    def __init__(self, A, bucket_num):
        if not isinstance(A, int) or A <= 0 or not isinstance(bucket_num, int) or bucket_num < 2:
            raise ValueError("A must be positive and bucket_num must include a zero bucket")
        gamma = 2 ** (1 / A)
        self._values = tuple(round(2 * gamma**index / (gamma + 1)) for index in range(bucket_num - 1))
        self._cumulative = []
        self._total = 0
        self._zeros = 0

    def prepare(self, bucket_counts, total):
        # Including the final zero bucket does not affect positive searches:
        # after subtracting zeros, every rank is below the positive total.
        self._cumulative = list(accumulate(bucket_counts))
        self._zeros = bucket_counts[-1]
        self._total = total

    def quantiles(self, quantiles, strictly_increasing=False):
        """Query ranks in order; optionally separate queue bounds above bound 0.

        For queue bounds, a collision advances to the first higher rounded bucket
        representative, including empty buckets. Binary search skips any run of
        bucket representatives that round to the same integer.
        """
        quantiles = [float(q) for q in quantiles]
        if any(not math.isfinite(q) or not 0 <= q <= 1 for q in quantiles):
            raise ValueError("Quantiles must be finite and in [0, 1]")
        if not self._total:
            raise ValueError("No samples collected")
        last_rank = self._total - 1
        zeros, cumulative, values = self._zeros, self._cumulative, self._values
        result = []
        previous = 0  # Queue 0 has fixed bound zero.
        for q in quantiles:
            rank = q * last_rank
            value = 0 if rank < zeros else values[bisect_right(cumulative, rank - zeros)]
            if strictly_increasing and value <= previous:
                index = bisect_right(values, previous)
                if index == len(values):
                    raise BucketRangeExhausted(
                        f"No higher DDSketch bucket for queue {len(result) + 1} after bound {previous}")
                value = values[index]
            result.append(value)
            previous = value
        return result
