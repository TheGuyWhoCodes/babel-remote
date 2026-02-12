"""JSON message encoding/decoding for Babel Remote BLE communication."""

import json

# Message type constants
COMMAND = "command"
RESPONSE = "response"
STATUS = "status"


def encode_message(msg_type: str, data: dict) -> bytes:
    """Encode a message as JSON bytes for BLE transmission."""
    message = {"type": msg_type, "data": data}
    return json.dumps(message, separators=(",", ":")).encode("utf-8")


def decode_message(raw: bytes) -> dict:
    """Decode a JSON message received over BLE.

    Returns the parsed dict, or a dict with type "error" on failure.
    """
    try:
        return json.loads(raw.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError) as e:
        return {"type": "error", "data": {"reason": str(e)}}
