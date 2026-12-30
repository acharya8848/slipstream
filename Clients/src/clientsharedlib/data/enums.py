from .types import *

# Mirrors the server;
# If changing, change both ends otherwise it will end in flames;


class MessageType:
	"""Enumerated type for message types (uint8_t)"""

	ENUM_TYPE = uint8_t

	NONE: uint8_t = uint8_t(0)
	QUOTE: uint8_t = uint8_t(1)
	TRADE: uint8_t = uint8_t(2)
	HEARTBEAT: uint8_t = uint8_t(3)
	SESSIONCONTROL: uint8_t = uint8_t(4)
	NEWORDER: uint8_t = uint8_t(10)
	EXECREPORT: uint8_t = uint8_t(11)


class SessionControlState:
	"""Enumerated type to represent the session control state"""

	ENUM_TYPE = uint8_t

	OPEN: uint8_t = uint8_t(0)
	HALT: uint8_t = uint8_t(1)
	CLOSE: uint8_t = uint8_t(2)


class Aggressor:
	"""Enumerated type to represent the type of trade to perform"""

	ENUM_TYPE = uint8_t

	BUY: uint8_t = uint8_t(66)  # 'B'
	SELL: uint8_t = uint8_t(83)  # 'S'
	UNKNOWN: uint8_t = uint8_t(63)  # '?'


class OrderStatus:
	"""Enumerated type to represent the processed status of an order"""

	ENUM_TYPE = uint8_t

	ACCEPTED: uint8_t = uint8_t(65)  # 'A'
	REJECTED: uint8_t = uint8_t(82)  # 'R'


class ExecReportReason:
	"""The reason for the ExecReport being generated"""

	ENUM_TYPE = uint8_t

	NONE: uint8_t = uint8_t(0)
	RISK: uint8_t = uint8_t(1)
	PRICE: uint8_t = uint8_t(2)
	SIZE: uint8_t = uint8_t(3)
	THROTTLE: uint8_t = uint8_t(4)
