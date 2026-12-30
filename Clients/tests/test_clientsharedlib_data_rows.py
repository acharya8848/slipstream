import pytest

from clientsharedlib.data.protocols import (
	Trade,
	Quote,
	HeartBeat,
	SessionControl,
	NewOrder,
	ExecReport,
	FrameHeader,
)
from clientsharedlib.data.enums import (
	Aggressor,
	SessionControlState,
	OrderStatus,
	ExecReportReason,
	MessageType,
)

from clientsharedlib.data.types import *


TEST_TRADE = Trade(
	symbol="ABC",
	ts_ns=uint64_t(1024),
	id=int64_t(-2),
	px=int64_t(-10),
	qty=uint32_t(10),
	aggressor=Aggressor.BUY,
)

TEST_QUOTE = Quote(
	symbol="CBA",
	ts_ns=uint64_t(1024),
	bid_px=int64_t(100),
	ask_px=int64_t(150),
	bid_qty=uint32_t(10),
	ask_qty=uint32_t(15),
)

TEST_HEARTBEAT = HeartBeat(ts_ns=uint64_t(2046))

TEST_SESSIONCONTROL = SessionControl(
	ts_ns=uint64_t(4096), state=SessionControlState.OPEN
)

TEST_NEWORDER = NewOrder(
	symbol="DEF",
	client_order_id=uint64_t(2),
	ts_ns=uint64_t(8192),
	trade_id=int64_t(-2),
	limit_px=int64_t(-5),
	qty=uint32_t(10),
	aggressor=Aggressor.SELL,
	status=OrderStatus.ACCEPTED,
)

TEST_EXECREPORT = ExecReport(
	client_order_id=uint64_t(2),
	ts_ns=uint64_t(16384),
	avg_px=int64_t(-25),
	filled_qty=uint32_t(10),
	status=OrderStatus.REJECTED,
	reason_code=ExecReportReason.NONE,
)


def test_clientsharedlib_quotecreationfromdict():
	"""Test quote synthesization from a raw dictionary"""

	# Setup
	raw_data: dict[str, str] = {
		"Symbol": "SYNTH2",
		"TimeStamp": "09:30:00.160",
		"BidPrice": "248.48",
		"AskPrice": "248.53",
		"BidQty": "200",
		"AskQty": "150",
	}

	# Execute
	generated_quote = Quote.create(raw_data)

	# Validate
	assert generated_quote.symbol == "SYNTH2"
	assert generated_quote.ts_ns > 0
	assert generated_quote.bid_px == 24848
	assert generated_quote.ask_px == 24853
	assert generated_quote.bid_qty == 200
	assert generated_quote.ask_qty == 150


def test_clientsharedlib_tradecreationfromdict():
	"""Test quote synthesization from a raw dictionary"""

	# Setup
	raw_data: dict[str, str] = {
		"Symbol": "SYNTH3",
		"TimeStamp": "09:30:00.190",
		"Price": "248.53",
		"Qty": "147",
		"Aggressor": "B",
	}

	# Execute
	generated_trade = Trade.create(raw_data)

	# Validate
	assert generated_trade.symbol == "SYNTH3"
	assert generated_trade.ts_ns > 0
	assert generated_trade.px == 24853
	assert generated_trade.qty == 147
	assert generated_trade.aggressor == Aggressor.BUY


def test_clientsharedlib_data_row_serializationhappypath():
	"""Happy pathway test with all data within acceptable bounds."""

	# Setup
	test_row = Trade(
		symbol="ABC",
		ts_ns=uint64_t(1024),
		id=int64_t(-2),
		px=int64_t(-10),
		qty=uint32_t(10),
		aggressor=Aggressor.BUY,
	)
	test_row_serialized_expected = (
		b"\x41\x42\x43\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"  # Symbol (padded 16 bytes)
		+ b"\x00\x04\x00\x00\x00\x00\x00\x00"  # Nanosecond timestamp
		+ b"\xfe\xff\xff\xff\xff\xff\xff\xff"  # ID
		+ b"\xf6\xff\xff\xff\xff\xff\xff\xff"  # Price
		+ b"\x0a\x00\x00\x00"  # Quantity
		+ b"\x42"  # Aggressor
	)

	# Execute
	text_row_serialized_actual = test_row.serialize()

	# Verify
	assert test_row_serialized_expected == text_row_serialized_actual


def test_clientsharedlib_data_row_frameheaderconstruction():
	"""Create frame headers for various data packet types."""

	# Setup
	trade_header = FrameHeader.generate(TEST_TRADE)
	quote_header = FrameHeader.generate(TEST_QUOTE)
	heartbeat_header = FrameHeader.generate(TEST_HEARTBEAT)
	sessioncontrol_header = FrameHeader.generate(TEST_SESSIONCONTROL)
	neworder_header = FrameHeader.generate(TEST_NEWORDER)
	execreport_header = FrameHeader.generate(TEST_EXECREPORT)

	# Validate
	assert trade_header.msg_type == MessageType.TRADE
	assert quote_header.msg_type == MessageType.QUOTE
	assert heartbeat_header.msg_type == MessageType.HEARTBEAT
	assert sessioncontrol_header.msg_type == MessageType.SESSIONCONTROL
	assert neworder_header.msg_type == MessageType.NEWORDER
	assert execreport_header.msg_type == MessageType.EXECREPORT
