from clientsharedlib.connman import AbstractConnMan
from clientsharedlib.utils import Utils


@Utils.enforce_protocol(AbstractConnMan)
class FakeConnman:
	def __init__(self):
		self.attempted_connections = []
		self.disconnected = True

	def connect(self, remote: str) -> None:
		self.attempted_connections.append(remote)
		self.disconnected = False

	def disconnect(self) -> None:
		self.disconnected = True

	def write(self, data: bytes) -> int:
		return len(data)

	def recv(self) -> bytes:
		return b""
