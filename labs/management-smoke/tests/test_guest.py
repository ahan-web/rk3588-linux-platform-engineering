"""Test guest controls without QEMU, credentials or a firmware image."""

import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch
import warnings

import qemu_smoke as runner


class GuestTests(unittest.TestCase):
    def test_private_forward_with_event(self):
        guest = Mock()
        guest.stdin = io.StringIO()
        guest.stdout = io.StringIO(
            '{"QMP":{}}\n{"event":"RESET"}\n'
            '{"id":"qmp_capabilities","return":{}}\n'
            '{"id":"human-monitor-command",'
            '"return":"TCP[HOST_FORWARD] 9 127.0.0.1 12345 guest 443 0 0"}\n')
        self.assertEqual(runner.forwarded_port(guest), 12345)

    def test_unexpected_monitor_reply(self):
        guest = Mock()
        guest.stdin = io.StringIO()
        guest.stdout = io.StringIO('{"QMP":{}}\n{"id":"other","return":{}}\n')
        with self.assertRaisesRegex(SystemExit, "QMP"):
            runner.forwarded_port(guest)

    def test_changed_image(self):
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "fixture"
            image.write_bytes(b"synthetic")
            with patch.object(runner, "IMAGE", image), self.assertRaises(SystemExit):
                runner.check_image()

    def test_unavailable_hidden_prompt(self):
        def warn(prompt):
            warnings.warn("no terminal", runner.getpass.GetPassWarning)

        with patch.object(runner, "check_image"), patch.object(runner.getpass, "getpass", warn):
            with self.assertRaises(runner.getpass.GetPassWarning):
                runner.main()

    @patch.object(runner, "check_image")
    @patch.object(runner, "sample", side_effect=SystemExit("guest stopped"))
    @patch.object(runner.subprocess, "Popen")
    def test_failure_still_checks_image(self, launch, sample, check):
        with patch.object(runner.signal, "alarm"), self.assertRaisesRegex(SystemExit, "guest stopped"):
            runner.cold_start({})
        launch.return_value.terminate.assert_called_once()
        launch.return_value.wait.assert_called_once_with(timeout=10)
        check.assert_called_once()

    def test_terminate_timeout(self):
        guest = Mock()
        guest.wait.side_effect = [subprocess.TimeoutExpired("guest", 10), 0]
        runner.stop(guest)
        guest.terminate.assert_called_once()
        guest.kill.assert_called_once()
        guest.wait.assert_called_with(timeout=5)
