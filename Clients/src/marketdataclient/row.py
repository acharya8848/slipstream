from typing import Any
from attr import dataclass

FIELDSEPARATOR: bytes = b"\0"


@dataclass
class Row:
	TimeStamp: str
	Symbol: str
	BidPrice: int
	BidQty: int
	AskPrice: int
	AskQty: int

	def construct_from_dict(data: dict[str, Any]) -> Row:
		"""Helper that serializes the given dictionary into the row"""
		return Row(
			data["TimeStamp"],
			data["Symbol"],
			int(data["BidPrice"].replace(".", "")),
			int(data["BidQty"].replace(".", "")),
			int(data["AskPrice"].replace(".", "")),
			int(data["AskQty"].replace(".", "")),
		)

	def serialize(self) -> bytes:
		"""Convert the row into a series of bytes (doesn't contain the timestamp)"""
		symbol = self.Symbol.encode("utf-8", errors="replace")
		bidprice = self.BidPrice.to_bytes(4, byteorder="little")
		bidqty = self.BidQty.to_bytes(4, byteorder="little")
		askprice = self.AskPrice.to_bytes(4, byteorder="little")
		askqty = self.AskQty.to_bytes(4, byteorder="little")

		return (
			symbol
			+ FIELDSEPARATOR
			+ bidprice
			+ FIELDSEPARATOR
			+ bidqty
			+ FIELDSEPARATOR
			+ askprice
			+ FIELDSEPARATOR
			+ askqty
			+ FIELDSEPARATOR
		)
