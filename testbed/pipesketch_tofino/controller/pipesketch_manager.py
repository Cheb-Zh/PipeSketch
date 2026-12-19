"""Incremental sliding-window counts and batched queue-bound queries."""
from ddsketch import DDSketchQuantile


class PipeSketchManager:
    def __init__(self, ddsketch_a, bucket_num, sliding_window_size=1):
        if type(sliding_window_size) is not int or sliding_window_size < 1:
            raise ValueError("Window size must be a positive integer")
        self._quantiles = DDSketchQuantile(ddsketch_a, bucket_num)
        self.bucket_num = bucket_num
        self.sliding_window_size = sliding_window_size
        self.sliding_window_index = 0
        self.intervals_collected = 0
        # Unfilled window slots need no arrays.
        self._intervals = [None] * sliding_window_size
        self.bucket_counts_global = [0] * bucket_num
        self.value_count = 0
        self._summary_dirty = True

    def add_snapshot(self, counts):
        """Validate once, subtract expired counts, add the new interval: O(buckets)."""
        counts = list(counts)
        if len(counts) != self.bucket_num or any(type(c) is not int or c < 0 for c in counts):
            raise ValueError("Snapshot must contain one nonnegative integer per bucket")
        expired = self._intervals[self.sliding_window_index]
        if self.sliding_window_size == 1:
            self.bucket_counts_global = counts
            self.value_count = sum(counts)
        else:
            current = self.bucket_counts_global
            if expired is None:
                self.bucket_counts_global = [a + b for a, b in zip(current, counts)]
                self.value_count += sum(counts)
            else:
                self.bucket_counts_global = [a + b - c for a, b, c in zip(current, counts, expired)]
                self.value_count += sum(counts) - sum(expired)
        self._intervals[self.sliding_window_index] = counts
        self.sliding_window_index = (self.sliding_window_index + 1) % self.sliding_window_size
        self.intervals_collected += 1
        self._summary_dirty = True

    def get_quantile_values(self, quantiles, strictly_increasing=False):
        """Batch queries, optionally advancing colliding bounds to higher buckets."""
        if self._summary_dirty:
            self._quantiles.prepare(self.bucket_counts_global, self.value_count)
            self._summary_dirty = False
        return self._quantiles.quantiles(quantiles, strictly_increasing=strictly_increasing)
