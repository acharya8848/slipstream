import pytest
from pathlib import Path

from clientsharedlib.ui.classes import CommandStatus
from marketdataclient.mdcommands.send_handler import send_callback
from .fakeclient import FakeClient

CORRECT_MD_DATA = """
TimeStamp,Symbol,BidPrice,BidQty,AskPrice,AskQty
09:30:00.003,SYNTH3,87.37,55,87.49,50
09:30:00.160,SYNTH2,248.48,200,248.53,150
09:30:00.173,SYNTH4,34.18,900,34.19,1100
09:30:00.215,SYNTH1,101.23,175,101.25,150
"""

INCORRECT_MD_DATA = """
Col1,Col2,Col3
R01,R02,R03
R11,R12,R13
R21,R22,R23
R31,R32,R33
R41,R42,R43
"""


def test_marketdataclient_sendhandler_insufficientargs():
	# Setup
	fake_client: FakeClient = FakeClient()
	args: list[str] = ["not-enough"]

	# Execute
	callback_status = send_callback(fake_client, 0, *args)

	# Verify
	assert callback_status == CommandStatus.Failure


def test_marketdataclient_sendhandler_invaliddatapath():
	# Setup
	fake_client: FakeClient = FakeClient()
	args: list[str] = ["non-existent", "localhost:8080"]

	# Execute
	callback_status = send_callback(fake_client, 0, *args)

	# Verify
	assert callback_status == CommandStatus.Failure


def test_marketdataclient_sendhandler_incorrectdata(tmp_path: Path):
	# Setup
	tmp_csv = tmp_path / "tmp.csv"
	tmp_csv.write_text(INCORRECT_MD_DATA)
	fake_client: FakeClient = FakeClient()
	fake_client.moduledir = tmp_csv.parent
	args: list[str] = ["tmp.csv", "localhost:8080"]

	# Execute
	callback_status = send_callback(fake_client, 0, *args)

	# Verify
	assert callback_status == CommandStatus.Failure


def test_marketdataclient_sendhandler_allgood(tmp_path: Path):
	# Setup
	tmp_csv = tmp_path / "tmp.csv"
	tmp_csv.write_text(CORRECT_MD_DATA)
	fake_client: FakeClient = FakeClient()
	fake_client.moduledir = tmp_csv.parent
	args: list[str] = ["tmp.csv", "localhost:8080"]

	# Execute
	callback_status = send_callback(fake_client, 0, *args)

	# Verify
	assert callback_status == CommandStatus.Success
