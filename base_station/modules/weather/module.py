"""Weather action module using WeatherAPI.com."""

import logging

import aiohttp

from config import WEATHER_API_KEY, WEATHER_ZIP
from modules.base import BaseModule

log = logging.getLogger(__name__)

API_URL = "http://api.weatherapi.com/v1/current.json"


class WeatherModule(BaseModule):
    """Handles weather-related requests from the remote."""

    def __init__(self):
        self._session: aiohttp.ClientSession | None = None

    @property
    def name(self) -> str:
        return "weather"

    @property
    def handled_actions(self) -> list[str]:
        return ["weather_request"]

    async def start(self) -> None:
        self._session = aiohttp.ClientSession()
        log.info("WeatherModule started")

    async def stop(self) -> None:
        if self._session:
            await self._session.close()
        log.info("WeatherModule stopped")

    async def handle(self, message: dict) -> dict | None:
        log.info("Fetching weather for %s", WEATHER_ZIP)

        try:
            async with self._session.get(
                API_URL,
                params={"key": WEATHER_API_KEY, "q": WEATHER_ZIP, "aqi": "no"},
            ) as resp:
                if resp.status != 200:
                    log.error("Weather API returned %d", resp.status)
                    return None

                body = await resp.json()
        except aiohttp.ClientError as e:
            log.error("Weather API request failed: %s", e)
            return None

        location = body.get("location", {})
        current = body.get("current", {})
        condition = current.get("condition", {})

        return {
            "type": "response",
            "data": {
                "action": "weather_result",
                "location": location.get("name"),
                "temp_f": current.get("temp_f"),
                "condition": condition.get("text"),
                "is_day": current.get("is_day"),
            },
        }
