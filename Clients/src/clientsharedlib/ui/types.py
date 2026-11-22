from clientsharedlib.ui.classes import CommandStatus, Response
from typing import Callable, TypeVarTuple

Ts = TypeVarTuple("Ts")

CommandContainer = dict[str, Callable[[int, *Ts], CommandStatus]]
CommandHandler = Callable[[int, *Ts], CommandStatus]
CommandResponse = dict[int, Response]
