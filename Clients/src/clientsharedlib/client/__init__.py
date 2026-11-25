from typing import Protocol, runtime_checkable
from pathlib import Path
from clientsharedlib.connman import AbstractConnMan
from clientsharedlib.ui import AbstractUI


@runtime_checkable
class AbstractClient(Protocol):
	"""Implementation contract for a client"""

	@property
	def ui(self) -> AbstractUI: ...
	@property
	def connman(self) -> AbstractConnMan: ...
	@property
	def moduledir(self) -> Path: ...
