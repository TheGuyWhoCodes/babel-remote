"""System status module — reports base station health."""

import logging

import psutil

from modules.base import BaseModule

log = logging.getLogger(__name__)


def _cpu_temp_c() -> float | None:
    """Read CPU temperature on Linux/RPi. Returns None if unavailable."""
    temps = psutil.sensors_temperatures()
    if not temps:
        return None
    # RPi reports under "cpu_thermal"; other Linux under "coretemp"
    for key in ("cpu_thermal", "coretemp"):
        if key in temps and temps[key]:
            return temps[key][0].current
    # Fall back to first available sensor
    first = next(iter(temps.values()), [])
    return first[0].current if first else None


class SystemStatusModule(BaseModule):
    """Reports base station system health on request."""

    @property
    def name(self) -> str:
        return "system_status"

    @property
    def handled_actions(self) -> list[str]:
        return ["system_status"]

    async def handle(self, message: dict) -> dict | None:
        cpu_temp = _cpu_temp_c()
        cpu_pct = psutil.cpu_percent(interval=0)
        mem = psutil.virtual_memory()
        disk = psutil.disk_usage("/")
        uptime_s = int(psutil.boot_time())

        log.info(
            "System status — CPU: %.0f%%, Mem: %.0f%%, Temp: %s",
            cpu_pct,
            mem.percent,
            f"{cpu_temp:.1f}C" if cpu_temp is not None else "N/A",
        )

        return {
            "type": "response",
            "data": {
                "action": "system_status_result",
                "cpu_percent": cpu_pct,
                "cpu_temp_c": cpu_temp,
                "memory_percent": mem.percent,
                "disk_percent": disk.percent,
                "boot_epoch": uptime_s,
            },
        }
