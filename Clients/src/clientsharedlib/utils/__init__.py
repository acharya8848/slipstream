import time


class Utils:
	def get_current_ctr_ns() -> int:
		"""Get the current count of nanoseconds"""

		return time.clock_gettime_ns(time.CLOCK_MONOTONIC_RAW)
