import time
from functools import wraps
from typing import TypeVar

T = TypeVar("T")


class Utils:
	def get_current_ctr_ns() -> int:
		"""Get the current count of nanoseconds"""

		return time.clock_gettime_ns(time.CLOCK_MONOTONIC_RAW)

	def enforce_protocol(protocol: type):
		"""A simple decorator that ensures a class conforms to a protocol during instantiation."""

		def decorator(cls: type[T]) -> type[T]:
			orig_init = cls.__init__

			@wraps(orig_init)
			def new_init(self, *args, **kwargs):
				orig_init(self, *args, **kwargs)
				if not isinstance(self, protocol):
					raise TypeError(
						f"{cls.__name__} failed to conform to {protocol.__name__} at instantiation"
					)

			cls.__init__ = new_init  # ty: ignore
			return cls

		return decorator
