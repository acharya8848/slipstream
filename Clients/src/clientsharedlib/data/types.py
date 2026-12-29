from typing import TypeVar, Generic, Literal, Self


class uint[N: int]:
	# Storage for underlying integer
	@property
	def integer(self) -> int:
		return self._integer

	# Number of bits to represent this integer with
	@property
	def bits(self) -> int:
		return self._bits

	def __init__(self, bits: N, integer: int = 0):
		self._integer = integer
		self._bits = bits

	def __add__(self, other: int) -> Self:
		return type(self)(self._bits, (self.integer + other) % (2**self.bits))

	def __sub__(self, other: int) -> Self:
		new_integer = self.integer - other
		# Unsignedness guarnatee
		if new_integer < 0:
			new_integer = (2**self._bits) + new_integer
		return type(self)(self._bits, new_integer)

	def __mul__(self, other: int) -> Self:
		return type(self)(self._bits, (self._integer * other) % (2**self.bits))

	def __eq__(self, other):
		pass

	def __lt__():
		pass

	def __gt__():
		pass


class uint8_t(uint[Literal[8]]):
	"""Type alias for an 8-bit unsigned integer."""
