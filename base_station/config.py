"""BLE configuration constants for Babel Remote base station."""

# Custom BLE service and characteristic UUIDs (must match ESP32 side)
SERVICE_UUID = "babel0001-dead-beef-cafe-babababab000"
TX_CHAR_UUID = "babel0001-dead-beef-cafe-babababab001"  # Remote -> Base (notify)
RX_CHAR_UUID = "babel0001-dead-beef-cafe-babababab002"  # Base -> Remote (write)

# Device discovery
DEVICE_NAME = "Babel Remote"

# Scan settings
SCAN_TIMEOUT_S = 10.0

# Connection retry settings
RECONNECT_DELAY_S = 3.0
MAX_RECONNECT_ATTEMPTS = 0  # 0 = unlimited

# Weather API (weatherapi.com)
WEATHER_API_KEY = "e092759a23194262b4f35301260802"
WEATHER_ZIP = "80301"
