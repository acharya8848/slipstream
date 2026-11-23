from dataclasses import is_dataclass, fields

RECORDSEPARATOR: bytes = b"\x1e"
FIELDSEPARATOR: bytes = b"\x1f"


class Row:
	# The set of fields to not include when serializing the row
	SKIP: set[str] = {"TimeStamp"}

	def serialize(self) -> bytes:
		"""Convert the row into a series of bytes.
		Raises TypeError if we are not an instance of a dataclass
		"""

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
