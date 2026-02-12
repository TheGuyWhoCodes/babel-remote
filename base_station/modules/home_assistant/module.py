"""Home Assistant action module (stub)."""

import logging

from modules.base import BaseModule

log = logging.getLogger(__name__)


class HomeAssistantModule(BaseModule):
    """Handles Home Assistant commands from the remote."""

    @property
    def name(self) -> str:
        return "home_assistant"

    @property
    def handled_actions(self) -> list[str]:
        return ["ha_command"]

    async def start(self) -> None:
        log.info("HomeAssistantModule started")

    async def stop(self) -> None:
        log.info("HomeAssistantModule stopped")

    async def handle(self, message: dict) -> dict | None:
        action = message.get("data", {}).get("action")
        command = message.get("data", {}).get("command", "unknown")
        log.info("Handling action: %s, command: %s", action, command)

        # TODO: Replace with real Home Assistant API call
        return {
            "type": "response",
            "data": {
                "action": "ha_result",
                "status": "ok",
                "command": command,
            },
        }
