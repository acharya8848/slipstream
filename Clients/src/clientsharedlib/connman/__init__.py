from clientsharedlib.utils import Utils
from socket import socket, AF_INET, SOCK_STREAM
from typing import Protocol, runtime_checkable


@runtime_checkable
class AbstractConnMan(Protocol):
	"""Implementation contract for the connection manager"""

	def connect(self, remote: str) -> None: ...
	def disconnect(self) -> None: ...
	def write(self, data: bytes) -> int: ...
	def recv(self) -> bytes: ...


@Utils.enforce_protocol(AbstractConnMan)
class DefaultConnMan:
	"""Default connection manager implementation."""

	@property
	def connection_socket(self) -> socket | None:
		return self._connection_socket

	def __init__(self):
		self._connection_socket = None

	def connect(self, remote: str):
		"""Establish a connection to the given server. Will throw exceptions if the format doesn't match '<ipv4/hostname>:<integer port>'."""

		if self._connection_socket is not None:
			remote_ip, remote_port = self._connection_socket.getpeername()
			raise ValueError(
				f"Instance already connected to '{remote_ip}:{remote_port}'."
			)

		hostname, port_str = remote.split(":")

		port = int(port_str, base=10)

		if port > 65535:
			raise ValueError(
				f"Invalid port '{port}'. Valid ports must be in range 1 through 65535."
			)

		self._connection_socket = socket(
			family=AF_INET,  # IPv4
			type=SOCK_STREAM,  # TCP socket
			proto=0,  # Automatic
		)
		self._connection_socket.connect((hostname, port))

	def disconnect(self):
		if self._connection_socket is None:
			return

		self._connection_socket.close()
		self._connection_socket = None

	def write(self, data: bytes) -> int:
		if self._connection_socket is None:
			raise ValueError(f"Not connected to a remote.")

		return self._connection_socket.send(data)

	def recv(self) -> bytes:
		if self._connection_socket is None:
			raise ValueError(f"Not connected to a remote.")

		# TODO: Needed by the order entry client, will do later
		return b""
