from marketdataclient.row import MarketDataClientRow
from pathlib import Path
from clientsharedlib.data import Data
from clientsharedlib.ui import DefaultUI, AbstractUI
from clientsharedlib.ui.types import Ts
from clientsharedlib.ui.classes import CommandStatus


class MarketDataClientUI:
	@property
	def ui(self) -> AbstractUI:
		return self._ui

	def __init__(self, ui: AbstractUI):
		self._ui = ui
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
				current_row_raw = data.current()
				i = i + 1
				if current_row_raw is None or i >= 10:
					break

				current_row = MarketDataClientRow.construct_from_dict(current_row_raw)

				self._ui.update_response(
					action_id,
					f"{current_row.TimeStamp},{current_row.Symbol},{current_row.BidQty},{current_row.BidPrice},{current_row.AskPrice},{current_row.AskQty}",
				)

				data.next()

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
	market_data_client_UI = DefaultUI()
	market_data_client = MarketDataClientUI(ui=market_data_client_UI)
	market_data_client.run()
