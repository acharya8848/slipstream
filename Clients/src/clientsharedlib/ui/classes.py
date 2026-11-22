from enum import Enum
from textual.widgets import Markdown


class Command(Markdown):
	"""Markdown for the user prompt."""


class Response(Markdown):
	"""Markdown for the reply from the LLM."""


class CommandStatus(Enum):
	"""Status of a command"""

	Success = 0
	Failure = 1


class Info(Markdown):
	"""Info log text"""


class Warning(Markdown):
	"""Warning log text"""


class Error(Markdown):
	"""Eror log text"""
