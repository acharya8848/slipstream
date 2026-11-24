from clientsharedlib.client import AbstractClient

from .send_handler import send_callback, SEND_COMMANDS


class MDCommands:
	def register_all_handlers(client: AbstractClient):
		client.ui.register_command(
			SEND_COMMANDS,
			lambda action_id, *args: send_callback(client, action_id, *args),
		)
