from clientsharedlib.client import AbstractClient
from clientsharedlib.utils import Utils
from typing import Protocol
from clientsharedlib.connman import AbstractConnMan, DefaultConnMan
from marketdataclient.row import MarketDataClientRow
from pathlib import Path
from clientsharedlib.data import Data
from clientsharedlib.ui import DefaultUI, AbstractUI
from clientsharedlib.ui.types import Ts
from clientsharedlib.ui.classes import CommandStatus

from .mdcommands import MDCommands


@Utils.enforce_protocol(AbstractClient)
class MarketDataClient:
	@property
	def ui(self) -> AbstractUI:
		return self._ui

	@property
	def connman(self) -> AbstractConnMan:
		return self._connman

	@property
	def moduledir(self) -> Path:
		return self._moduledir

	def __init__(self, ui: AbstractUI, connman: AbstractConnMan):
		self._moduledir = Path(__file__).resolve().parent
		self._ui = ui
		self._connman = connman
		MDCommands.register_all_handlers(self)

	def run(self):
		self._ui.run()


def main():
	market_data_client_UI = DefaultUI("Market Data Client")
	market_data_client_connman = DefaultConnMan()
	market_data_client = MarketDataClient(
		ui=market_data_client_UI, connman=market_data_client_connman
	)
	market_data_client.run()
