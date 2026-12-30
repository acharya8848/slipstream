import time
from pathlib import Path
import traceback
from datetime import datetime

from clientsharedlib.ui.classes import CommandStatus
from clientsharedlib.client import AbstractClient
from clientsharedlib.data import Data
from clientsharedlib.data.protocols import Quote, FrameHeader
from clientsharedlib.utils import Utils

from clientsharedlib.data.types import *

SEND_COMMANDS: list[str] = ["send", "s"]


def send_callback(client: AbstractClient, action_id: int, *args) -> CommandStatus:
	client.ui.clear_response(action_id)

	if len(args) < 2:
		client.ui.update_response(action_id, f"[SEND]: At least 2 parameters required;")
		return CommandStatus.Failure

	data_file: str = args[0]
	destination: str = args[1]

	client.ui.update_response(
		action_id,
		f"[SEND]: Send invoked to read '{data_file}' and send the info to '{destination}';",
	)

	try:
		client.connman.connect(destination)
		client.ui.update_response(
			action_id,
			f"[SEND]: Connected to remote '{destination}';",
		)

		data = Data((client.moduledir / data_file).resolve())
		client.ui.update_response(
			action_id,
			f"[SEND]: Data location resolves to '{data.csv_path}';",
		)

		i: int = 0
		timestamp_start = "09:30:00.000"
		while True:
			current_row_raw = data.current()
			i = i + 1
			if current_row_raw is None or i >= 10:
				break

			# Create a new quote and serialize it
			new_quote = Quote.create(current_row_raw)
			new_quote_serialized = new_quote.serialize()
			# Generate a new frame header for the new quote
			new_quote_header = FrameHeader.generate(new_quote)
			new_quote_header.body_len = uint16_t(len(new_quote_serialized))
			new_quote_header.version = uint8_t(1)

			us_till_send = Utils.get_offset_us(
				timestamp_start, current_row_raw["TimeStamp"]
			)
			start = time.monotonic_ns()
			if us_till_send > 1.0:
				time.sleep(us_till_send / 1000000.0)
			stop = time.monotonic_ns()

			# Write frame header first, then the quote data
			client.connman.write(new_quote_header.serialize())
			client.connman.write(new_quote_serialized)

			client.ui.update_response(
				action_id,
				f"{current_row_raw['TimeStamp']} [{(stop - start) / 1000000} ms] => {new_quote.symbol},{new_quote.bid_qty},{new_quote.bid_px},{new_quote.ask_qty},{new_quote.ask_px}",
			)

			data.next()
			timestamp_start = current_row_raw["TimeStamp"]

		# Disconnect from remote
		client.connman.disconnect()

		return CommandStatus.Success
	except Exception as e:
		client.ui.update_response(
			action_id,
			f"[SEND]: Runtime exception;",
		)
		client.ui.update_response(
			action_id,
			f"{e.__repr__()}",
		)
		for traceback_line in traceback.format_exc().splitlines():
			client.ui.update_response(action_id, traceback_line)
		client.connman.disconnect()
		return CommandStatus.Failure
