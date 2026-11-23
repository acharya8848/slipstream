from clientsharedlib.data.rows import Row
from typing import Any
from attr import dataclass


@dataclass
class MarketDataClientRow(Row):
	TimeStamp: str
	Symbol: str
	BidPrice: int
	BidQty: int
	AskPrice: int
	AskQty: int

	def construct_from_dict(data: dict[str, Any]) -> MarketDataClientRow:
		"""Helper that serializes the given dictionary into the row"""
		return MarketDataClientRow(
			data["TimeStamp"],
			data["Symbol"],
			int(data["BidPrice"].replace(".", "")),
			int(data["BidQty"].replace(".", "")),
			int(data["AskPrice"].replace(".", "")),
			int(data["AskQty"].replace(".", "")),
		)
