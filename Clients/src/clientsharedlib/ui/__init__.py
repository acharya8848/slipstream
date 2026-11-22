from threading import Lock
from enum import Enum
from typing import Callable, TypeVarTuple
from asyncio import sleep
from textual import on, work
from textual.app import App, ComposeResult
from textual.containers import VerticalScroll
from textual.widgets import Footer, Header, Input, Markdown

Ts = TypeVarTuple("Ts")


class Command(Markdown):
	"""Markdown for the user prompt."""


class Response(Markdown):
	"""Markdown for the reply from the LLM."""


class CommandStatus(Enum):
	"""Status of a command"""

	Success = 0
	Failure = 1


CommandContainer = dict[str, Callable[[int, *Ts], CommandStatus]]
CommandHandler = Callable[[int, *Ts], CommandStatus]
CommandResponse = dict[int, Response]


class UI(App):
	"""Simple command and control TUI"""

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
        border: wide $success;
        background: $success 10%;   
        color: $text;             
        padding: 1 1 0 1;
    }
    """

	def set_title(self, title: str):
		"""Set the title for the UI"""
		self.title = title

	def register_command(self, commands: list[str], action: CommandHandler):
		for command in commands:
			self._commands[command] = action

	def clear_response(self, action_id: int):
		if action_id not in self._command_responses:
			return

		relevant_response = self._command_responses[action_id]

		self.call_from_thread(relevant_response.update, "")

	def update_response(self, action_id: int, new_text: str):
		if action_id not in self._command_responses:
			return

		relevant_response = self._command_responses[action_id]

		self.call_from_thread(
			relevant_response.update, f"{relevant_response.source}\n{new_text}"
		)

	def compose(self) -> ComposeResult:
		"""Orchestrate the UI components"""
		yield Header()
		with VerticalScroll(id="chat-view"):
			yield Response("===Interface Initializing===")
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
		with UI.__IDLOCK:
			UI.__ID += 1
			id = UI.__ID

		self._command_responses[id] = response
		self._commands[command](id, *args)
