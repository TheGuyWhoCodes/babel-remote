"""Time sync module — provides current time to the remote."""

import logging
from datetime import datetime, timezone

from modules.base import BaseModule

log = logging.getLogger(__name__)


class TimeSyncModule(BaseModule):
    """Sends the current date/time to the remote on request."""

    @property
    def name(self) -> str:
        return "time_sync"

    @property
    def handled_actions(self) -> list[str]:
        return ["time_request"]

    async def handle(self, message: dict) -> dict | None:
        now = datetime.now()
        utc_now = datetime.now(timezone.utc)

        log.info("Time sync requested — local: %s", now.isoformat())

        return {
            "type": "response",
            "data": {
                "action": "time_sync",
                "local_iso": now.isoformat(),
                "utc_epoch": int(utc_now.timestamp()),
                "timezone": now.astimezone().tzname(),
                "hour": now.hour,
                "minute": now.minute,
                "year": now.year,
                "month": now.month,
                "day": now.day,
            },
        }
