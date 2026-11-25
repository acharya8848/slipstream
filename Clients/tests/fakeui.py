from clientsharedlib.ui import AbstractUI
from clientsharedlib.ui.types import CommandHandler
from clientsharedlib.utils import Utils


@Utils.enforce_protocol(AbstractUI)
class FakeUI:
	@property
	def commands(self) -> dict[str, CommandHandler]:
		return self._commands

	@property
	def run_counter(self) -> int:
		return self._run_counter

	@property
	def exit_counter(self) -> int:
		return self._exit_counter

	def __init__(self):
		self._commands = {}
		self._run_counter = 0
		self._exit_counter = 0

	def register_command(self, commands: list[str], action: CommandHandler) -> None:
		for command in commands:
			self._commands[command] = action

	def clear_response(self, action_id: int) -> None:
		pass

	def update_response(self, action_id: int, new_text: str) -> None:
		pass

	def run(self) -> None:
		self._run_counter = self._run_counter + 1

	def exit(self) -> None:
		self._exit_counter = self._exit_counter + 1
