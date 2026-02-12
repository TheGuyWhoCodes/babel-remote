#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// =============================================================================
// Hardware Configuration — Adafruit ESP32 Feather V2
// =============================================================================

// IR Blaster Pin
#define IR_SEND_PIN             26

// =============================================================================
// SPI Bus (shared between eInk Feather Friend and ESP32)
// =============================================================================
#define SPI_SCK                 5
#define SPI_MOSI                19
#define SPI_MISO                21

// =============================================================================
// eInk Display — Adafruit 3.52" 340x180 Quad-Color (via eInk Feather Friend)
// Driver: JD79661 — ThinkInk_352_Quadcolor_AJHE5
// =============================================================================
#define EPD_DC                  33
#define EPD_CS                  15
#define SRAM_CS                 32
#define EPD_RESET               -1
#define EPD_BUSY                -1

#define SCREEN_WIDTH            340
#define SCREEN_HEIGHT           180

// =============================================================================
// Button Matrix — 5 rows x 4 cols = 20 buttons (active-low scanning)
// =============================================================================
// Row pins (output, active low)
#define MATRIX_ROWS             5
#define MATRIX_COLS             4
#define NUM_BUTTONS             (MATRIX_ROWS * MATRIX_COLS)

static const uint8_t ROW_PINS[MATRIX_ROWS] = { 4, 12, 13, 14, 27 };
static const uint8_t COL_PINS[MATRIX_COLS]  = { 7,  8, 25, 36 };

// Note: GPIO 36 is input-only (no internal pullup) — needs external pullup.
// Note: GPIO 12 is a boot-strapping pin — avoid pulling high during boot.

// Button debounce / long-press / repeat timing
#define BUTTON_DEBOUNCE_MS      50
#define BUTTON_LONG_PRESS_MS    800
#define BUTTON_REPEAT_MS        150

// =============================================================================
// Bluetooth Configuration
// =============================================================================
#define BLE_DEVICE_NAME         "Babel Remote"
#define BLE_MANUFACTURER        "BabelRemote"

// HID report IDs
#define BLE_HID_REPORT_ID       1
#define BLE_CONSUMER_REPORT_ID  2

// Custom GATT service for base station communication
#define BABEL_SERVICE_UUID      "babel0001-dead-beef-cafe-babababab000"
#define BABEL_TX_CHAR_UUID      "babel0001-dead-beef-cafe-babababab001"
#define BABEL_RX_CHAR_UUID      "babel0001-dead-beef-cafe-babababab002"

// =============================================================================
// Storage Configuration (NVS/SPIFFS)
// =============================================================================
#define NVS_NAMESPACE           "remote"
#define DEVICE_CONFIG_FILE      "/config.json"
#define IR_CODES_FILE           "/ir_codes.json"

#define MAX_DEVICES             10
#define MAX_IR_CODES_PER_DEVICE 50
#define MAX_DEVICE_NAME_LEN     32

// =============================================================================
// FreeRTOS Task Configuration
// =============================================================================
#define TASK_STACK_SIZE_SMALL   2048
#define TASK_STACK_SIZE_MEDIUM  4096
#define TASK_STACK_SIZE_LARGE   8192

#define TASK_PRIORITY_INPUT     3   // Highest — responsive buttons
#define TASK_PRIORITY_DISPLAY   2
#define TASK_PRIORITY_IR        2
#define TASK_PRIORITY_BLE       1

// Task update intervals (ms)
#define INPUT_POLL_INTERVAL     10
#define DISPLAY_UPDATE_INTERVAL 500   // eInk is slow — no fast refresh
#define BLE_UPDATE_INTERVAL     20

// =============================================================================
// Debug Configuration
// =============================================================================
#define DEBUG_SERIAL            Serial
#define DEBUG_BAUD              115200

#ifdef CORE_DEBUG_LEVEL
    #define DEBUG_PRINT(...)    DEBUG_SERIAL.print(__VA_ARGS__)
    #define DEBUG_PRINTLN(...)  DEBUG_SERIAL.println(__VA_ARGS__)
    #define DEBUG_PRINTF(...)   DEBUG_SERIAL.printf(__VA_ARGS__)
#else
    #define DEBUG_PRINT(...)
    #define DEBUG_PRINTLN(...)
    #define DEBUG_PRINTF(...)
#endif

#endif // CONFIG_H
