"""Read one Manager resource on an already selected lab connection."""

import http.client
import json
import socket


RESOURCE = "/redfish/v1/Managers/bmc"
MAX_BODY = 64 * 1024


def read_status(connection, headers=None):
    try:
        connection.request("GET", RESOURCE, headers=headers or {})
        response = connection.getresponse()
        if response.status != 200:
            return f"http-{response.status}"
        body = response.read(MAX_BODY + 1)
        if len(body) > MAX_BODY:
            return "oversized"
        if response.length:
            return "transport-error"
        data = json.loads(body)
    except socket.timeout:
        return "timeout"
    except (OSError, http.client.HTTPException):
        return "transport-error"
    except ValueError:
        return "invalid-json"
    finally:
        connection.close()

    if not isinstance(data, dict) or data.get("Id") != "bmc":
        return "wrong-manager"
    status = data.get("Status")
    if not isinstance(status, dict) or status.get("State") is None:
        return "missing-state"
    if status["State"] == "Starting":
        return "starting"
    if status["State"] != "Enabled":
        return "not-enabled"
    return "enabled"
