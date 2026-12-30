import time
from functools import wraps
from typing import TypeVar
from threading import Lock
import numpy as np
from datetime import datetime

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

	def convert_to_today_ns(time_of_day: str) -> int:
		"""
		Return the unix epoc ns for the given timestamp

		Params:
			time_of_day: The time of day to convert to unix epoch ns
		"""

		now = datetime.now()
		given = datetime.strptime(time_of_day, "%H:%M:%S.%f")

		return int(
			datetime(
				now.year,
				now.month,
				now.day,
				given.hour,
				given.minute,
				given.second,
				given.microsecond,
			).timestamp()
			* 10**9
		)

	def get_offset_us(from_point: str, to_point: str) -> float:
		"""
		Compute offset of stored timestamp against the given start time.

		Params:
			from_point: Datetime string (Ex: 09:30:00.000)
			to_point:   Datetime string (Ex: 09:30:00.003)
		"""
		to_timestamp = datetime.strptime(to_point, "%H:%M:%S.%f")
		from_timestamp = datetime.strptime(from_point, "%H:%M:%S.%f")

		return float((to_timestamp - from_timestamp).microseconds)
