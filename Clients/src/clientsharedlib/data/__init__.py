from typing import Any
import polars as pl
from pathlib import Path


class Data:
	@property
	def csv_path(self) -> Path:
		"""Full path to the csv file where the data is located"""
		return self._csv_path

	@property
	def raw_data(self) -> pl.DataFrame:
		return self._raw_data

	@property
	def row_offset(self) -> int:
		return self._row_offset

	def __init__(self, csv_path: Path):
		"""
		Args:
			csv_path: Full path to the csv file where the data is located.
		"""
		self._csv_path = csv_path
		self._raw_data = pl.read_csv(csv_path)
		self._row_offset = 0

	def current(self) -> dict[str, Any] | None:
		"""Return the next row as a dictionary"""
		if self._row_offset >= len(self._raw_data):
			return None

		row = self._raw_data.row(self._row_offset, named=True)

		return row

	def next(self) -> None:
		"""Shift pointer to point at the next row of data"""
		self._row_offset = self._row_offset + 1

	def reset(self) -> None:
		"""Reset the reader to the first row"""
		self._row_offset = 0
