from clientsharedlib.data import Data
import os
from pathlib import Path


TEST_CSV_DATA = """
Col1,Col2,Col3
R01,R02,R03
R11,R12,R13
R21,R22,R23
R31,R32,R33
R41,R42,R43
"""


def test_clientsharedlib_data(tmp_path: Path):
	"""Test data file read behavior"""
	# Create a temporary csv file
	tmp_csv = tmp_path / "tmp.csv"
	tmp_csv.write_text(TEST_CSV_DATA)

	# Initialize the Data class with the temporary file
	tmp_csv_data = Data(tmp_csv)

	# Verification
	## Simple
	assert tmp_csv_data.csv_path == tmp_csv
	assert tmp_csv_data.row_offset == 0
	## Next Rows
	### First row
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R01"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R02"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R03"
	tmp_csv_data.next()
	### Second row
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R11"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R12"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R13"
	tmp_csv_data.next()
	### Third row
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R21"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R22"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R23"
	tmp_csv_data.next()
	### Fourth row
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R31"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R32"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R33"
	tmp_csv_data.next()
	### Last row
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R41"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R42"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R43"
	tmp_csv_data.next()
	### Past end
	row_dict = tmp_csv_data.current()
	assert row_dict == None
	### Reset offset
	tmp_csv_data.reset()
	assert tmp_csv_data.row_offset == 0
	### First row again
	row_dict = tmp_csv_data.current()
	assert row_dict != None
	assert row_dict.get("Col1", None) != None
	assert row_dict.get("Col1", None) == "R01"
	assert row_dict.get("Col2", None) != None
	assert row_dict.get("Col2", None) == "R02"
	assert row_dict.get("Col3", None) != None
	assert row_dict.get("Col3", None) == "R03"
