#pragma once

#include <cstddef>
#include <cstdint>

#include "fmt/core.h"

namespace SlipStreamData {
/**
 * Simple enumerator for two states
 */
enum struct Light : bool { Red = true, Green = false };

/**
 * Enumerated type to represent the type of the message
 */
enum struct MessageType : uint8_t { None = 0, Quote = 1, Trade = 2, HeartBeat = 3, SessionControl = 4, NewOrder = 10, ExecReport = 11 };

/**
 * Enumerated type to represent the session control state
 */
enum struct SessionControlState : uint8_t { Open = 0, Halt = 1, Close = 2 };

/**
 * Enumerated type to represent the type of trade to perform
 */
enum struct Aggressor : uint8_t { Buy = 'B', Sell = 'S', Unknown = '?' };

/**
 * Enumerated type to represent the processed status of an order
 */
enum struct OrderStatus : uint8_t { Accepted = 'A', Rejected = 'R' };

/**
 * The reason for the ExecReport being generated
 */
enum struct ExecReportReason : uint8_t { None = 0, Risk = 1, Price = 2, Size = 3, Throttle = 4 };

/**
 * Message frame header that preceeds every data packet
 */
struct FrameHeader {
	/**
	 * Length in bytes of the following data packet
	 */
	uint16_t body_len;

	/**
	 * The type of the message
	 */
	MessageType msg_type;

	/**
	 * Protocol version (1 for the time being)
	 */
	uint8_t version;
};

/**
 * Quote body message
 */
struct Quote {
	/**
	 * Symbol the quote is related to
	 */
	std::byte symbol[16];

	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;

	/**
	 * Bid price
	 */
	int64_t bid_px;

	/**
	 * Ask price
	 */
	int64_t ask_px;
	/**
	 * Bid quantity
	 */
	uint32_t bid_qty;

	/**
	 * Ask quantity
	 */
	uint32_t ask_qty;
};

/**
 * Trade body message
 */
struct Trade {
	/**
	 * Symbol the quote is related to
	 */
	std::byte symbol[16];

	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;

	/**
	 * The ID of the trade
	 */
	int64_t id;

	/**
	 * Trade price
	 */
	int64_t px;

	/**
	 * Trade quantity
	 */
	uint32_t qty;

	/**
	 * Tyep of trade to perform
	 */
	Aggressor aggressor;
};

/**
 * Heartbeat body message
 */
struct HeartBeat {
	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;
};

/**
 * Session control body message
 */
struct SessionControl {
	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;

	/**
	 * New session control state
	 */
	SessionControlState state;
};

/**
 * Order completion details
 */
struct NewOrder {
	/**
	 * Symbol the quote is related to
	 */
	std::byte symbol[16];

	/**
	 * Unique identity for the order
	 */
	uint64_t client_order_id;

	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;

	/**
	 * ID of the incoming trade that generated this NewOrder
	 */
	int64_t trade_id;

	/**
	 * Trade price
	 */
	int64_t limit_px;

	/**
	 * Trade quantity
	 */
	uint32_t qty;

	/**
	 * Tyep of trade to perform
	 */
	Aggressor aggressor;

	/**
	 * Status of the order
	 */
	OrderStatus status;
};

/**
 * <unsure what this one is>
 */
struct ExecReport {
	/**
	 * Unique identity for the order
	 */
	uint64_t client_order_id;

	/**
	 * Unix epoch nanoseconds timestamp
	 */
	uint64_t ts_ns;

	/**
	 * The volume weighted average price
	 */
	int64_t avg_px;

	/**
	 * Quantity of the instrument that was mobilized as part of this trade
	 */
	uint32_t filled_qty;

	/**
	 * Status of the order
	 */
	OrderStatus status;

	/**
	 * The reason for report generation
	 */
	ExecReportReason reason_code;
};

/**
 * Unify all data packet types into a single union
 */
union DataPacket {
	Quote		   quote;
	Trade		   trade;
	HeartBeat	   heartbeat;
	SessionControl sessioncontrol;
	NewOrder	   neworder;
	ExecReport	   execreport;
};

/**
 * Simple wrapper to combine the data packet and its type
 */
struct DataPacketWithType {
	/**
	 * The data
	 */
	DataPacket data;

	/**
	 * Type of the data
	 */
	MessageType data_type;
};

}; // namespace SlipStreamData

// Formatters for enumerators
// Inherit parse from formatter<string_view>

/**
 * Formatter declaration for Light
 */
template <>
struct fmt::formatter<SlipStreamData::Light> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::Light &, format_context &) const;
};

/**
 * Formatter declaration for MessageType
 */
template <>
struct fmt::formatter<SlipStreamData::MessageType> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::MessageType &, format_context &) const;
};

/**
 * Formatter declaration for SessionControlState
 */
template <>
struct fmt::formatter<SlipStreamData::SessionControlState> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::SessionControlState &, format_context &) const;
};

/**
 * Formatter declaration for Aggressor
 */
template <>
struct fmt::formatter<SlipStreamData::Aggressor> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::Aggressor &, format_context &) const;
};

/**
 * Formatter declaration for OrderStatus
 */
template <>
struct fmt::formatter<SlipStreamData::OrderStatus> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::OrderStatus &, format_context &) const;
};

/**
 * Formatter declaration for ExecReportReason
 */
template <>
struct fmt::formatter<SlipStreamData::ExecReportReason> : formatter<string_view> {
	format_context::iterator format(const SlipStreamData::ExecReportReason &, format_context &) const;
};
