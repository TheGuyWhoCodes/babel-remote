"""Module manager that registers action modules and routes BLE messages."""

import json
import logging
from typing import Awaitable, Callable

from message_protocol import decode_message, encode_message
from modules.base import BaseModule

log = logging.getLogger(__name__)


class ModuleManager:
    """Discovers, registers, and routes messages to action modules."""

    def __init__(self, send_fn: Callable[[bytes], Awaitable[None]]):
        self._send_fn = send_fn
        self._modules: list[BaseModule] = []
        self._action_map: dict[str, BaseModule] = {}

    def register(self, module: BaseModule) -> None:
        """Register a module and map its handled actions."""
        self._modules.append(module)
        for action in module.handled_actions:
            if action in self._action_map:
                log.warning(
                    "Action '%s' already handled by '%s', overwriting with '%s'",
                    action,
                    self._action_map[action].name,
                    module.name,
                )
            self._action_map[action] = module
        log.info(
            "Registered module '%s' for actions: %s",
            module.name,
            module.handled_actions,
        )

    async def start_all(self) -> None:
        """Start all registered modules."""
        for module in self._modules:
            await module.start()
        log.info("All modules started (%d total)", len(self._modules))

    async def stop_all(self) -> None:
        """Stop all registered modules."""
        for module in self._modules:
            await module.stop()
        log.info("All modules stopped")

    async def handle_message(self, raw: bytes) -> None:
        """Decode an incoming BLE message and route it to the appropriate module."""
        message = decode_message(raw)

        if message.get("type") == "error":
            log.error("Failed to decode message: %s", message)
            return

        action = message.get("data", {}).get("action")
        if not action:
            log.warning("Message has no action field: %s", message)
            return

        module = self._action_map.get(action)
        if not module:
            log.warning("No module registered for action '%s'", action)
            return

        log.info("Routing action '%s' to module '%s'", action, module.name)

        try:
            response = await module.handle(message)
        except Exception:
            log.exception("Module '%s' failed handling action '%s'", module.name, action)
            return

        if response is not None:
            resp_type = response.get("type", "response")
            resp_data = response.get("data", {})
            payload = encode_message(resp_type, resp_data)
            await self._send_fn(payload)
            log.debug("Sent response for action '%s'", action)
