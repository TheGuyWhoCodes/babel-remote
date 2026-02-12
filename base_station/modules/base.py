"""Base class for all Babel Remote action modules."""

from abc import ABC, abstractmethod


class BaseModule(ABC):
    """Abstract base for action modules.

    Subclasses declare which actions they handle. The ModuleManager routes
    incoming messages to the correct module based on the ``action`` field.
    """

    @property
    @abstractmethod
    def name(self) -> str:
        """Human-readable module name (e.g. ``"weather"``)."""

    @property
    @abstractmethod
    def handled_actions(self) -> list[str]:
        """List of action strings this module responds to."""

    async def start(self) -> None:
        """Called once when the module is started. Override for setup work."""

    async def stop(self) -> None:
        """Called on shutdown. Override for cleanup work."""

    @abstractmethod
    async def handle(self, message: dict) -> dict | None:
        """Process an incoming message and optionally return a response.

        Args:
            message: The full decoded message dict, e.g.
                     ``{"type": "command", "data": {"action": "weather_request"}}``.

        Returns:
            A response dict to send back to the remote, or ``None`` if no
            reply is needed.  The dict should follow the standard message
            format: ``{"type": "response", "data": {...}}``.
        """
