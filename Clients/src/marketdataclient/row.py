from clientsharedlib.data.rows import Row
from typing import Any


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
			TimeStamp=data["TimeStamp"],  # ty: ignore
			Symbol=data["Symbol"],  # ty: ignore
			BidPrice=int(str(data["BidPrice"]).replace(".", "")),  # ty: ignore
			BidQty=int(str(data["BidQty"]).replace(".", "")),  # ty: ignore
			AskPrice=int(str(data["AskPrice"]).replace(".", "")),  # ty: ignore
			AskQty=int(str(data["AskQty"]).replace(".", "")),  # ty: ignore
		)
