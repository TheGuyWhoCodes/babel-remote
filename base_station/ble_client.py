"""BLE client for connecting to the Babel Remote ESP32 peripheral."""

import asyncio
import logging
from typing import Callable, Optional

from bleak import BleakClient, BleakScanner
from bleak.exc import BleakError

from config import (
    DEVICE_NAME,
    MAX_RECONNECT_ATTEMPTS,
    RECONNECT_DELAY_S,
    RX_CHAR_UUID,
    SCAN_TIMEOUT_S,
    SERVICE_UUID,
    TX_CHAR_UUID,
)

log = logging.getLogger(__name__)


class BabelBLEClient:
    """BLE central client that connects to the Babel Remote peripheral."""

    def __init__(self, on_receive: Optional[Callable[[bytes], None]] = None):
        self._client: Optional[BleakClient] = None
        self._address: Optional[str] = None
        self.on_receive = on_receive
        self._connected = False
        self._reconnect_task: Optional[asyncio.Task] = None
        self._should_reconnect = True

    @property
    def is_connected(self) -> bool:
        return self._connected and self._client is not None and self._client.is_connected

    async def scan(self) -> Optional[str]:
        """Scan for the Babel Remote device. Returns the device address or None."""
        log.info("Scanning for '%s' (timeout=%ss)...", DEVICE_NAME, SCAN_TIMEOUT_S)

        devices = await BleakScanner.discover(
            timeout=SCAN_TIMEOUT_S,
            service_uuids=[SERVICE_UUID],
        )

        for device in devices:
            if device.name and DEVICE_NAME in device.name:
                log.info("Found '%s' at %s", device.name, device.address)
                return device.address

        log.warning("Device '%s' not found", DEVICE_NAME)
        return None

    async def connect(self, address: str) -> bool:
        """Connect to the device and subscribe to TX notifications."""
        self._address = address
        log.info("Connecting to %s...", address)

        try:
            self._client = BleakClient(
                address,
                disconnected_callback=self._on_disconnect,
            )
            await self._client.connect()
            self._connected = True
            log.info("Connected to %s", address)

            await self._client.start_notify(TX_CHAR_UUID, self._notification_handler)
            log.info("Subscribed to TX notifications")
            return True
        except BleakError as e:
            log.error("Connection failed: %s", e)
            self._connected = False
            return False

    async def disconnect(self):
        """Cleanly disconnect from the device."""
        self._should_reconnect = False

        if self._reconnect_task and not self._reconnect_task.done():
            self._reconnect_task.cancel()
            try:
                await self._reconnect_task
            except asyncio.CancelledError:
                pass

        if self._client and self._client.is_connected:
            try:
                await self._client.stop_notify(TX_CHAR_UUID)
            except BleakError:
                pass
            await self._client.disconnect()
            log.info("Disconnected")

        self._connected = False

    async def send(self, data: bytes):
        """Write data to the RX characteristic on the remote."""
        if not self.is_connected:
            log.error("Cannot send: not connected")
            return

        try:
            await self._client.write_gatt_char(RX_CHAR_UUID, data)
            log.debug("Sent %d bytes", len(data))
        except BleakError as e:
            log.error("Send failed: %s", e)

    def _notification_handler(self, _sender, data: bytearray):
        """Handle incoming TX notifications from the remote."""
        log.debug("Received %d bytes", len(data))
        if self.on_receive:
            self.on_receive(bytes(data))

    def _on_disconnect(self, _client):
        """Callback when the device disconnects unexpectedly."""
        self._connected = False
        log.warning("Device disconnected")

        if self._should_reconnect:
            loop = asyncio.get_event_loop()
            self._reconnect_task = loop.create_task(self._reconnect_loop())

    async def _reconnect_loop(self):
        """Attempt to reconnect to the last known address."""
        if not self._address:
            return

        attempt = 0
        while self._should_reconnect:
            attempt += 1
            if MAX_RECONNECT_ATTEMPTS and attempt > MAX_RECONNECT_ATTEMPTS:
                log.error("Max reconnect attempts (%d) reached", MAX_RECONNECT_ATTEMPTS)
                break

            log.info("Reconnect attempt %d in %ss...", attempt, RECONNECT_DELAY_S)
            await asyncio.sleep(RECONNECT_DELAY_S)

            if await self.connect(self._address):
                log.info("Reconnected successfully")
                return

        log.error("Reconnection failed")
