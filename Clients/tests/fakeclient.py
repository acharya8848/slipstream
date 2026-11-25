from pathlib import Path
from clientsharedlib.client import AbstractClient
from clientsharedlib.utils import Utils

from .fakeconnman import FakeConnman
from .fakeui import FakeUI


@Utils.enforce_protocol(AbstractClient)
class FakeClient:
	@property
	def ui(self) -> FakeUI:
		return self._ui

	@property
	def connman(self) -> FakeConnman:
		return self._connman

	@property
	def moduledir(self) -> Path:
		return self._moduledir

	@moduledir.setter
	def moduledir(self, value: Path):
		self._moduledir = value

	def __init__(self):
		self._ui = FakeUI()
		self._connman = FakeConnman()
		self._moduledir = Path(".")
