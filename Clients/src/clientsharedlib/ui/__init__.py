from clientsharedlib.utils import Utils
from typing import Protocol, runtime_checkable
from clientsharedlib.ui.classes import Command, Response, Info, CommandStatus
from clientsharedlib.ui.types import CommandContainer, CommandResponse, CommandHandler
from threading import Lock
from textual import on, work
from textual.app import App, ComposeResult
from textual.containers import VerticalScroll
from textual.widgets import Footer, Header, Input, Markdown


@runtime_checkable
class AbstractUI(Protocol):
	"""Implementation contract for the UI"""

	def register_command(self, commands: list[str], action: CommandHandler) -> None: ...
	def clear_response(self, action_id: int) -> None: ...
	def update_response(self, action_id: int, new_text: str) -> None: ...
	def run(self) -> None: ...
	def exit(self) -> None: ...


@Utils.enforce_protocol(AbstractUI)
class DefaultUI(App):
	"""Simple default command and control TUI"""

	__ID: int = 0
	__IDLOCK: Lock = Lock()

	_commands: CommandContainer = dict()
	_command_responses: CommandResponse = dict()

	AUTO_FOCUS = "Input"

	CSS = """
    Command {
        background: $primary 10%;
        color: $text;
        margin-left: 8;
        padding: 1 1 0 1;
    }

    Response {
        border: wide $primary;
        background: $primary 10%;   
        color: $text;
        padding: 1 1 0 1;
    }

    Info {
        border: wide $primary;
        background: $primary 10%;
        color: $text;
        padding: 1 1 0 1;
    }

    Warning {
        border: wide $warning;
        background: $warning 10%;
        color: $text;
        padding: 1 1 0 1;
    }

    Error {
        border: wide $error;
        background: $error 10%;
        color: $text;
        padding: 1 1 0 1;
    }
    """

	def __init__(self, title: str, *args, **kwargs):
		super().__init__(*args, **kwargs)
		self.title = title

		# Register the exit command by default
		self._commands = {"exit": (lambda _, *__: self.exit_command())}
		self._commands["quit"] = lambda _, *__: self.exit_command()

	def exit_command(self) -> CommandStatus:
		self.exit()
		return CommandStatus.Success

	def register_command(self, commands: list[str], action: CommandHandler):
		for command in commands:
			self._commands[command] = action

	def clear_response(self, action_id: int):
		if action_id not in self._command_responses:
			return

		relevant_response = self._command_responses[action_id]

		self.call_from_thread(relevant_response.update, "")

	def update_response(self, action_id: int, new_text: str):
		relevant_response = self._command_responses.get(action_id)

		if relevant_response is None:
			return

		current_text_lines = relevant_response.source.splitlines()
		if len(current_text_lines) >= 50:
			current_text_lines = current_text_lines[1 : len(current_text_lines)]
		current_text_lines.append(new_text)

		self.call_from_thread(relevant_response.update, "  \n".join(current_text_lines))

	def compose(self) -> ComposeResult:
		"""Orchestrate the UI components"""
		yield Header()
		with VerticalScroll(id="chat-view"):
			yield Info("===Interface Initializing===")
		yield Input(placeholder="Type your commands here!")
		yield Footer()

	def on_mount(self) -> None:
		"""On mount hook"""
		self.query_one("#chat-view").anchor()

	@on(Input.Submitted)
	async def on_input(self, event: Input.Submitted) -> None:
		"""When the user hits return."""
		chat_view = self.query_one("#chat-view")
		event.input.clear()
		await chat_view.mount(Command(event.value))
		await chat_view.mount(response := Response("..."))
		args = event.value.split(" ")
		self.execute(args[0], args[1 : len(args)], response)

	@work(thread=True)
	async def execute(self, command: str, args: list[str], response: Response) -> None:
		"""Execute commands in a different thread"""
		if command not in self._commands:
			self.call_from_thread(response.update, f"Unkown command: '{command}'!")
			return

		id: int
		with DefaultUI.__IDLOCK:
			DefaultUI.__ID += 1
			id = DefaultUI.__ID

		self._command_responses[id] = response
		self._commands[command](id, *args)
