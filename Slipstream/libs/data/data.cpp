#include "fmt/format.h"

#include "data/data.hpp"

fmt::format_context::iterator fmt::formatter<SlipStreamData::Light>::format(const SlipStreamData::Light &light, format_context &ctx) const {
	string_view name = "Red";
	switch(light) {
		case SlipStreamData::Light::Green: name = "Green"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}

fmt::format_context::iterator fmt::formatter<SlipStreamData::MessageType>::format(const SlipStreamData::MessageType &message_type,
																				  format_context					&ctx) const {
	string_view name = "None";
	switch(message_type) {
		case SlipStreamData::MessageType::ExecReport: name = "ExecReport"; break;
		case SlipStreamData::MessageType::HeartBeat: name = "HeartBeat"; break;
		case SlipStreamData::MessageType::NewOrder: name = "NewOrder"; break;
		case SlipStreamData::MessageType::Quote: name = "Quote"; break;
		case SlipStreamData::MessageType::Trade: name = "Trade"; break;
		case SlipStreamData::MessageType::SessionControl: name = "SessionControl"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}

fmt::format_context::iterator
	fmt::formatter<SlipStreamData::SessionControlState>::format(const SlipStreamData::SessionControlState &session_control_state,
																format_context							  &ctx) const {
	string_view name = "Open";
	switch(session_control_state) {
		case SlipStreamData::SessionControlState::Close: name = "Close"; break;
		case SlipStreamData::SessionControlState::Halt: name = "Halt"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}

fmt::format_context::iterator fmt::formatter<SlipStreamData::Aggressor>::format(const SlipStreamData::Aggressor &aggressor,
																				format_context					&ctx) const {
	string_view name = "Unknown";
	switch(aggressor) {
		case SlipStreamData::Aggressor::Buy: name = "Buy"; break;
		case SlipStreamData::Aggressor::Sell: name = "Sell"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}

fmt::format_context::iterator fmt::formatter<SlipStreamData::OrderStatus>::format(const SlipStreamData::OrderStatus &order_status,
																				  format_context					&ctx) const {
	string_view name = "Rejected";
	switch(order_status) {
		case SlipStreamData::OrderStatus::Accepted: name = "Accepted"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}

fmt::format_context::iterator fmt::formatter<SlipStreamData::ExecReportReason>::format(const SlipStreamData::ExecReportReason &exec_report_reason,
																					   format_context						  &ctx) const {
	string_view name = "None";
	switch(exec_report_reason) {
		case SlipStreamData::ExecReportReason::Price: name = "Price"; break;
		case SlipStreamData::ExecReportReason::Risk: name = "Risk"; break;
		case SlipStreamData::ExecReportReason::Size: name = "Size"; break;
		case SlipStreamData::ExecReportReason::Throttle: name = "Throttle"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}
