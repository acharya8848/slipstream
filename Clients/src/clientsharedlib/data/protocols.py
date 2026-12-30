from typing import Any
from dataclasses import dataclass
from threading import Lock

from clientsharedlib.utils import Utils

from .types import *
from .enums import *


def isint(data) -> bool:
	"""Returns true if the data is an instance of any of the numpy integer types"""
	return (
		isinstance(data, uint8_t)
		or isinstance(data, int8_t)
		or isinstance(data, uint16_t)
		or isinstance(data, int16_t)
		or isinstance(data, uint32_t)
		or isinstance(data, int32_t)
		or isinstance(data, uint64_t)
		or isinstance(data, int64_t)
	)


def serialize(
	fields: list[
		str
		| uint8_t
		| int8_t
		| uint16_t
		| int16_t
		| uint32_t
		| int32_t
		| uint64_t
		| int64_t
	],
) -> bytes:
	"""Independent serialization helper"""
	serialized_bytes = b""

	for field in fields:
		if isinstance(field, str):
			serialized_field = field.encode(encoding="utf-8", errors="replace")
			if len(serialized_field) > 16:
				raise ValueError(f"Strings longer than 16 bytes are not supported.")
			else:
				while len(serialized_field) < 16:
					serialized_field += b"\x00"
				serialized_bytes += serialized_field
		elif isint(field):
			# Defer to numpy (defaults to machine endian-ness which is little-endian for me)
			serialized_bytes += field.tobytes()
		else:
			raise ValueError(f"Unsupported type {type(field)}.")

	return serialized_bytes


"""
struct FrameHeader {
	uint16_t body_len;
	MessageType msg_type;
	uint8_t version;
};
"""


@dataclass
class FrameHeader:
	"""Message frame header that preceeds every data packet"""

	body_len: uint16_t
	"""Length in bytes of the following data packet"""

	msg_type: MessageType.ENUM_TYPE
	"""The type of the message"""

	version: uint8_t
	"""Protocol version (1 for the time being)"""

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize([self.body_len, self.msg_type, self.version])

	def generate(
		for_data_packet: Quote
		| Trade
		| HeartBeat
		| SessionControl
		| NewOrder
		| ExecReport,
	) -> FrameHeader:
		"""Create a frame header for the given data packet"""

		# Create a new instance of frame header (default to quote type)
		new_frame_header = FrameHeader(uint16_t(0), MessageType.QUOTE, uint8_t(1))

		# Switch message type according to incoming data packet
		if isinstance(for_data_packet, Trade):
			new_frame_header.msg_type = MessageType.TRADE
		elif isinstance(for_data_packet, HeartBeat):
			new_frame_header.msg_type = MessageType.HEARTBEAT
		elif isinstance(for_data_packet, SessionControl):
			new_frame_header.msg_type = MessageType.SESSIONCONTROL
		elif isinstance(for_data_packet, NewOrder):
			new_frame_header.msg_type = MessageType.NEWORDER
		elif isinstance(for_data_packet, ExecReport):
			new_frame_header.msg_type = MessageType.EXECREPORT

		# Return the new header
		return new_frame_header


"""
struct Quote {
	std::byte symbol[16];
	uint64_t ts_ns;
	int64_t bid_px;
	int64_t ask_px;
	uint32_t bid_qty;
	uint32_t ask_qty;
};
"""


@dataclass
class Quote:
	"""Quote body message"""

	symbol: str
	"""Symbol the quote is related to"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""

	bid_px: int64_t
	"""Bid price"""

	ask_px: int64_t
	"""Ask price"""

	bid_qty: uint32_t
	"""Bid quantity"""

	ask_qty: uint32_t
	"""Ask quantity"""

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize(
			[
				self.symbol,
				self.ts_ns,
				self.bid_px,
				self.ask_px,
				self.bid_qty,
				self.ask_qty,
			]
		)

	def create(raw_data: dict[str, Any]) -> Quote:
		"""Create a new instance using the dictionary"""
		return Quote(
			raw_data["Symbol"],
			uint64_t(Utils.convert_to_today_ns(raw_data["TimeStamp"])),
			int64_t(int(str(raw_data["BidPrice"]).replace(".", ""))),
			int64_t(int(str(raw_data["AskPrice"]).replace(".", ""))),
			uint32_t(int(str(raw_data["BidQty"]).replace(".", ""))),
			uint32_t(int(str(raw_data["AskQty"]).replace(".", ""))),
		)


"""
struct Trade {
	std::byte symbol[16];
	uint64_t ts_ns;
	int64_t id;
	int64_t px;
	uint32_t qty;
	Aggressor aggressor;
};
"""

TRADE_ID_COUNTER: int = 0
TRADE_ID_COUNTER_LOCK: Lock = Lock()


@dataclass
class Trade:
	"""Trade body message"""

	symbol: str
	"""Symbol the quote is related to"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""

	id: int64_t
	"""The ID of the trade"""

	px: int64_t
	"""Trade price"""

	qty: uint32_t
	"""Trade quantity"""

	aggressor: Aggressor.ENUM_TYPE
	"""Tyep of trade to perform"""

	def get_new_trade_id() -> int:
		"""Generate a new trade ID"""

		global TRADE_ID_COUNTER, TRADE_ID_COUNTER_LOCK
		with TRADE_ID_COUNTER_LOCK:
			TRADE_ID_COUNTER = TRADE_ID_COUNTER + 1
			return TRADE_ID_COUNTER

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize(
			[self.symbol, self.ts_ns, self.id, self.px, self.qty, self.aggressor]
		)

	def create(raw_data: dict[str, Any]) -> Trade:
		"""Create a new instance using the dictionary"""
		# TimeStamp,Symbol,Price,Qty,Aggressor
		return Trade(
			raw_data["Symbol"],
			uint64_t(Utils.convert_to_today_ns(raw_data["TimeStamp"])),
			int64_t(Trade.get_new_trade_id()),
			int64_t(int(str(raw_data["Price"]).replace(".", ""))),
			uint32_t(int(str(raw_data["Qty"]).replace(".", ""))),
			Aggressor.ENUM_TYPE(
				int(
					str(raw_data["Aggressor"]).encode(
						encoding="utf-8", errors="replace"
					)[0]
				)
			),
		)


"""
struct HeartBeat {
	uint64_t ts_ns;
};
"""


@dataclass
class HeartBeat:
	"""Heartbeat body message"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize([self.ts_ns])


"""
struct SessionControl {
	uint64_t ts_ns;
	SessionControlState state;
};
"""


@dataclass
class SessionControl:
	"""Session control body message"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""
	state: SessionControlState.ENUM_TYPE
	"""New session control state"""

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize([self.ts_ns, self.state])


"""
struct NewOrder {
	std::byte symbol[16];
	uint64_t client_order_id;
	uint64_t ts_ns;
	int64_t trade_id;
	int64_t limit_px;
	uint32_t qty;
	Aggressor aggressor;
	OrderStatus status;
};
"""


@dataclass
class NewOrder:
	"""Order completion details"""

	symbol: str
	"""Symbol the quote is related to"""

	client_order_id: uint64_t
	"""Unique identity for the order"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""

	trade_id: int64_t
	"""ID of the incoming trade that generated this NewOrder"""

	limit_px: int64_t
	"""Trade price"""

	qty: uint32_t
	"""Trade quantity"""

	aggressor: Aggressor.ENUM_TYPE
	"""Tyep of trade to perform"""

	status: OrderStatus.ENUM_TYPE
	"""Status of the order"""

	def serialize(self):
		"""Serialize into bytes"""
		return serialize(
			[
				self.symbol,
				self.client_order_id,
				self.ts_ns,
				self.trade_id,
				self.limit_px,
				self.qty,
				self.aggressor,
				self.status,
			]
		)


"""
struct ExecReport {
	uint64_t client_order_id;
	uint64_t ts_ns;
	int64_t avg_px;
	uint32_t filled_qty;
	OrderStatus status;
	ExecReportReason reason_code;
};
"""


@dataclass
class ExecReport:
	"""<unsure what this one is>"""

	client_order_id: uint64_t
	"""Unique identity for the order"""

	ts_ns: uint64_t
	"""Unix epoch nanoseconds timestamp"""

	avg_px: int64_t
	"""The volume weighted average price"""

	filled_qty: uint32_t
	"""Quantity of the instrument that was mobilized as part of this trade"""

	status: OrderStatus.ENUM_TYPE
	"""Status of the order"""

	reason_code: ExecReportReason.ENUM_TYPE
	"""The reason for report generation"""

	def serialize(self) -> bytes:
		"""Serialize into bytes"""
		return serialize(
			[
				self.client_order_id,
				self.ts_ns,
				self.avg_px,
				self.filled_qty,
				self.status,
				self.reason_code,
			]
		)
