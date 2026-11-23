from typing import Any
from dataclasses import dataclass, is_dataclass, fields

RECORDSEPARATOR: bytes = b"\x1e"
FIELDSEPARATOR: bytes = b"\x1f"


class Row:
	"""
	Generic row representation that implements serialization.

	Any class that derives from this one will be converted into a dataclass at runtime.
	"""

	# The set of fields to not include when serializing the row
	SKIP: set[str] = {"TimeStamp"}

	def __init_subclass__(cls, **kwargs: Any) -> None:
		"""subclass definition hook"""

		# Initialize the subclass with given arguments
		super().__init_subclass__(**kwargs)

		# Automatically turns every subclass into a dataclass
		dataclass(cls)

	def serialize(self) -> bytes:
		"""Convert the row into a series of bytes. Raises TypeError if we are not an instance of a dataclass"""

		# Make the lsp happy
		if not is_dataclass(self):
			raise TypeError(
				f"Unsupported operation. Child type '{type(self).__name__}' must be a dataclass instance."
			)

		# Loop over all fields, skipping unwanted ones and serialize into bytes
		row_bytes = RECORDSEPARATOR
		for field in fields(self):
			if field.name in Row.SKIP:
				continue

			field_data = getattr(self, field.name)
			if isinstance(field_data, str):
				# Strings longer than 255 characters are not allowed
				if len(field_data) >= 256:
					raise ValueError(
						f"String field '{field.name}' is longer than 255 characters."
					)

				field_data_bytes = field_data.encode("utf-8", errors="replace")
				row_bytes = (
					row_bytes
					+ len(field_data_bytes).to_bytes(4, byteorder="little")
					+ field_data_bytes
					+ FIELDSEPARATOR
				)
			elif isinstance(field_data, int):
				row_bytes = (
					row_bytes
					+ b"\x04\x00\x00\x00"  # Integers are always 4 bytes in length
					+ field_data.to_bytes(4, byteorder="little")
					+ FIELDSEPARATOR
				)
			else:
				raise TypeError(
					f"Field '{field.name}' is of unsupported type '{type(field_data).__name__}'. Only str and int are supported."
				)

		return row_bytes + RECORDSEPARATOR
