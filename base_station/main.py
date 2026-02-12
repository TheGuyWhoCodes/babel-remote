"""Entry point for the Babel Remote base station."""

import asyncio
import logging
import signal

from ble_client import BabelBLEClient
from config import RECONNECT_DELAY_S, SCAN_TIMEOUT_S
from module_manager import ModuleManager
from modules.system_status.module import SystemStatusModule
from modules.time_sync.module import TimeSyncModule
from modules.weather.module import WeatherModule

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
)
log = logging.getLogger(__name__)


async def run():
    client = BabelBLEClient()
    manager = ModuleManager(send_fn=client.send)

    # Register action modules
    manager.register(WeatherModule())
    manager.register(TimeSyncModule())
    manager.register(SystemStatusModule())

    # Route incoming BLE messages through the module manager
    client.on_receive = lambda raw: asyncio.create_task(manager.handle_message(raw))

    await manager.start_all()

    try:
        while True:
            address = await client.scan()

            if address is None:
                log.info("Retrying scan in %ss...", SCAN_TIMEOUT_S)
                await asyncio.sleep(SCAN_TIMEOUT_S)
                continue

            if await client.connect(address):
                # Stay alive while connected; reconnect is handled internally
                while client.is_connected:
                    await asyncio.sleep(1)

                log.info("Connection lost, restarting scan...")
            else:
                log.info("Connect failed, retrying in %ss...", RECONNECT_DELAY_S)
                await asyncio.sleep(RECONNECT_DELAY_S)
    finally:
        await manager.stop_all()
        await client.disconnect()


def main():
    loop = asyncio.new_event_loop()

    # Graceful shutdown on Ctrl+C
    try:
        for sig in (signal.SIGINT, signal.SIGTERM):
            loop.add_signal_handler(sig, loop.stop)
    except NotImplementedError:
        # signal handlers not supported on Windows
        pass

    try:
        loop.run_until_complete(run())
    except KeyboardInterrupt:
        log.info("Shutting down...")
    finally:
        loop.close()


if __name__ == "__main__":
    main()
