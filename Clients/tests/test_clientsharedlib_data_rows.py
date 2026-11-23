from clientsharedlib.data.rows import Row, RECORDSEPARATOR, FIELDSEPARATOR
import pytest


class PlayRow(Row):
	"""Child of the Row class that implements seriaziation"""

	StringField1: str
	StringField2: str
	StringField3: str
	IntField1: int
	IntField2: int
	IntField3: int


def test_clientsharedlib_data_row_serializationhappypath():
	"""Happy pathway test with all data within acceptable bounds."""

	# Setup
	test_row = PlayRow(
		StringField1="a",  # ty: ignore
		StringField2="b",  # ty: ignore
		StringField3="c",  # ty: ignore
		IntField1=0,  # ty: ignore
		IntField2=1,  # ty: ignore
		IntField3=2,  # ty: ignore
	)
	test_row_serialized_expected = (
		RECORDSEPARATOR  # Bytes start
		+ b"\x01\x00\x00\x00"  # First string piece
		+ b"\x61"  # 'a' = 0x61 (ASCII)
		+ FIELDSEPARATOR
		+ b"\x01\x00\x00\x00"  # Second string piece
		+ b"\x62"  # 'b' = 0x62 (ASCII)
		+ FIELDSEPARATOR
		+ b"\x01\x00\x00\x00"  # Third string piece
		+ b"\x63"  # 'c' = 0x63 (ASCII)
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x00\x00\x00\x00"  # 0
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x01\x00\x00\x00"  # 1
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x02\x00\x00\x00"  # 'c' = 0x63 (ASCII)
		+ FIELDSEPARATOR
		+ RECORDSEPARATOR  # Bytes end
	)

	# Execute
	text_row_serialized_actual = test_row.serialize()

	# Verify
	assert test_row_serialized_expected == text_row_serialized_actual


def test_clientsharedlib_data_row_serializesemptystrings():
	"""Semi-happy pathway with potential empty string pieces and integers within acceptable bounds."""
	# Setup
	test_row = PlayRow(
		StringField1="",  # ty: ignore
		StringField2="b",  # ty: ignore
		StringField3="",  # ty: ignore
		IntField1=0,  # ty: ignore
		IntField2=1,  # ty: ignore
		IntField3=2,  # ty: ignore
	)
	test_row_serialized_expected = (
		RECORDSEPARATOR  # Bytes start
		+ b"\x00\x00\x00\x00"  # First string piece
		+ b""  # ''
		+ FIELDSEPARATOR
		+ b"\x01\x00\x00\x00"  # Second string piece
		+ b"\x62"  # 'b' = 0x62 (ASCII)
		+ FIELDSEPARATOR
		+ b"\x00\x00\x00\x00"  # Third string piece
		+ b""  # ''
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x00\x00\x00\x00"  # 0
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x01\x00\x00\x00"  # 1
		+ FIELDSEPARATOR
		+ b"\x04\x00\x00\x00"  # Length of int
		+ b"\x02\x00\x00\x00"  # 'c' = 0x63 (ASCII)
		+ FIELDSEPARATOR
		+ RECORDSEPARATOR  # Bytes end
	)

	# Execute
	text_row_serialized_actual = test_row.serialize()

	# Verify
	assert test_row_serialized_expected == text_row_serialized_actual


def test_clientsharedlib_data_row_serializationintegeroverflow():
	"""Not-happy pathway with integer outside the maximum of 32 bits."""

	# Setup
	test_row = PlayRow(
		StringField1="a",  # ty: ignore
		StringField2="b",  # ty: ignore
		StringField3="c",  # ty: ignore
		IntField1=2**33,  # ty: ignore
		IntField2=1,  # ty: ignore
		IntField3=2,  # ty: ignore
	)

	# Execute + Verify
	with pytest.raises(OverflowError):
		_ = test_row.serialize()


def test_clientsharedlib_data_row_serializationstringoverflow():
	"""Not-happy pathway with string longer than 255 characters."""

	# Setup
	test_row = PlayRow(
		StringField1="a" * 256,  # ty: ignore
		StringField2="b",  # ty: ignore
		StringField3="c",  # ty: ignore
		IntField1=0,  # ty: ignore
		IntField2=1,  # ty: ignore
		IntField3=2,  # ty: ignore
	)

	# Execute + Verify
	with pytest.raises(ValueError):
		_ = test_row.serialize()
