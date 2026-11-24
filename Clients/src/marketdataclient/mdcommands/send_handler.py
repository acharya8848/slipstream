from pathlib import Path
import traceback

from clientsharedlib.ui.classes import CommandStatus
from clientsharedlib.client import AbstractClient
from clientsharedlib.data import Data
from marketdataclient.row import MarketDataClientRow

SEND_COMMANDS: list[str] = ["send"]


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
		while True:
			current_row_raw = data.current()
			i = i + 1
			if current_row_raw is None or i >= 10:
				break

			current_row = MarketDataClientRow.construct_from_dict(current_row_raw)

			client.ui.update_response(
				action_id,
				f"{current_row.TimeStamp},{current_row.Symbol},{current_row.BidQty},{current_row.BidPrice},{current_row.AskPrice},{current_row.AskQty}",
			)

			data.next()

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
		return CommandStatus.Failure
