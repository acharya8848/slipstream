from typing import Any
from attr import dataclass
from pathlib import Path
from clientsharedlib.data import Data
from clientsharedlib.ui import UI
from clientsharedlib.ui.types import Ts
from clientsharedlib.ui.classes import CommandStatus


@dataclass
class Row:
	Timestamp: str
	Symbol: str
	BidPrice: float
	BidQty: float
	AskPrice: float
	AskQty: float

	def construct_from_dict(data: dict[str, Any]) -> Row:
		"""Helper that serializes the given dictionary into the row"""
		return Row(
			data["TimeStamp"],
			data["Symbol"],
			float(data["BidPrice"]),
			float(data["BidQty"]),
			float(data["AskPrice"]),
			float(data["AskQty"]),
		)


class MarketDataClientUI:
	@property
	def ui(self) -> UI:
		return self._ui

	def __init__(self):
		self._ui = UI()
		self._ui.set_title("Market Data Client")
		self.register_commands()

	def echo_handler(self, action_id: int, *args) -> CommandStatus:
		self._ui.clear_response(action_id)
		self._ui.update_response(action_id, " ".join(args))
		return CommandStatus.Success

	def send_handler(self, action_id: int, *args) -> CommandStatus:
		self._ui.clear_response(action_id)

		if len(args) < 2:
			self._ui.update_response(
				action_id, f"[SEND]: At least 2 parameters required;"
			)
			return CommandStatus.Failure

		data_file: str = args[0]
		destination: str = args[1]

		self._ui.update_response(
			action_id,
			f"[SEND]: Send invoked to read '{data_file}' and send the info to '{destination}';",
		)

		try:
			destination_host, destination_port = destination.split(":")

			data = Data((Path(__file__).resolve().parent / data_file).resolve())

			self._ui.update_response(
				action_id,
				f"[SEND]: Data location resolves to '{data.csv_path}';",
			)

			i: int = 0
			while True:
				next_row_raw = data.next()
				i = i + 1
				if next_row_raw is None or i >= 10:
					break

				next_row = Row.construct_from_dict(next_row_raw)

				self._ui.update_response(
					action_id,
					f"{next_row.Timestamp},{next_row.Symbol},{next_row.BidQty},{next_row.BidPrice},{next_row.AskPrice},{next_row.AskQty}",
				)

			return CommandStatus.Success
		except Exception as e:
			self._ui.update_response(
				action_id,
				f"[SEND]: Runtime exception;",
			)
			self._ui.update_response(
				action_id,
				f"{e.__repr__()}",
			)
			return CommandStatus.Failure

	def exit(self) -> CommandStatus:
		self._ui.exit()
		return CommandStatus.Success

	def register_commands(self):
		self._ui.register_command(
			["echo"],
			lambda action_id, *args: self.echo_handler(action_id, *args),
		)
		self._ui.register_command(
			["exit", "quit", "x"], lambda _action_id, *_args: self.exit()
		)
		self._ui.register_command(
			["send", "s"], lambda action_id, *args: self.send_handler(action_id, *args)
		)

	def run(self):
		self._ui.run()


def main():
	market_data_client = MarketDataClientUI()
	market_data_client.run()
