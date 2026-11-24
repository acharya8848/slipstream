from typing import Any
from datetime import datetime

import numpy as np

from clientsharedlib.data.rows import Row


class MarketDataClientRow(Row):
	TimeStamp: str
	Symbol: str
	BidPrice: int
	BidQty: int
	AskPrice: int
	AskQty: int

	def get_offset_ms(self, start_time: datetime) -> float:
		"""Compute offset of stored timestamp against the given start time.

		Params:
			start_time: Datetime object (Ex: datetime.strptime("09:30:00.000", "%H:%M:%S.%f"))
		"""
		timestamp_datetime = np.datetime64(
			datetime.strptime(self.TimeStamp, "%H:%M:%S.%f")
		)
		timestamp_starttime = np.datetime64(start_time)

		return float(
			(timestamp_datetime - timestamp_starttime) / (np.timedelta64(1, "ms"))
		)

	def construct_from_dict(data: dict[str, Any]) -> MarketDataClientRow:
		"""Helper that serializes the given dictionary into the row"""
		return MarketDataClientRow(
			TimeStamp=data["TimeStamp"],  # ty: ignore
			Symbol=data["Symbol"],  # ty: ignore
			BidPrice=int(str(data["BidPrice"]).replace(".", "")),  # ty: ignore
			BidQty=int(str(data["BidQty"]).replace(".", "")),  # ty: ignore
			AskPrice=int(str(data["AskPrice"]).replace(".", "")),  # ty: ignore
			AskQty=int(str(data["AskQty"]).replace(".", "")),  # ty: ignore
		)
