"""Serve one synthetic response per local HTTP server instance."""

import http.client
from http.server import BaseHTTPRequestHandler, HTTPServer
import threading
import unittest

from probe import read_status


NORMAL = b'{"Id":"bmc","Status":{"State":"Enabled"}}'


class ProbeTests(unittest.TestCase):
    def query(self, body=NORMAL, code=200, length=None):
        requests = []
        release = threading.Event()

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_GET(self):
                requests.append((self.command, self.path))
                if body is None:
                    release.wait(3)
                    return
                self.send_response(code)
                self.send_header("Content-Type", "application/json")
                if length is not None:
                    self.send_header("Content-Length", str(length))
                self.end_headers()
                self.wfile.write(body)

        with HTTPServer(("127.0.0.1", 0), Handler) as server:
            server.timeout = 3
            worker = threading.Thread(target=server.handle_request)
            worker.start()
            try:
                client = http.client.HTTPConnection(*server.server_address,
                                                    timeout=0.2 if body is None else 2)
                result = read_status(client)
            finally:
                release.set()
                worker.join()
        self.assertEqual(requests, [("GET", "/redfish/v1/Managers/bmc")])
        return result

    def test_enabled(self):
        self.assertEqual(self.query(), "enabled")

    def test_missing_state(self):
        for body in (b'{"Id":"bmc"}', b'{"Id":"bmc","Status":{}}',
                     b'{"Id":"bmc","Status":{"State":null}}'):
            with self.subTest(body=body):
                self.assertEqual(self.query(body), "missing-state")

    def test_health_ok_while_starting(self):
        body = b'{"Id":"bmc","Status":{"Health":"OK","State":"Starting"}}'
        self.assertEqual(self.query(body), "starting")

    def test_enabled_does_not_imply_good_health(self):
        body = b'{"Id":"bmc","Status":{"Health":"Critical","State":"Enabled"}}'
        self.assertEqual(self.query(body), "enabled")

    def test_oversized(self):
        self.assertEqual(self.query(NORMAL + b" " * 65536), "oversized")

    def test_incomplete_response(self):
        self.assertEqual(self.query(length=len(NORMAL) + 1), "transport-error")

    def test_disabled(self):
        self.assertEqual(self.query(b'{"Id":"bmc","Status":{"State":"Disabled"}}'),
                         "not-enabled")

    def test_wrong_manager(self):
        self.assertEqual(self.query(b'{"Id":"other","Status":{"State":"Enabled"}}'),
                         "wrong-manager")

    def test_invalid_json(self):
        self.assertEqual(self.query(b"{"), "invalid-json")

    def test_http_error_overrides_body(self):
        for code in (302, 401, 503):
            with self.subTest(code=code):
                self.assertEqual(self.query(code=code), f"http-{code}")

    def test_timeout_then_restart(self):
        attempts = [self.query(), self.query(body=None), self.query()]
        self.assertEqual(attempts, ["enabled", "timeout", "enabled"])
