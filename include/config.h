#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// =============================================================================
// Hardware Configuration
// Adjust these pins based on your wiring
// =============================================================================

// IR Blaster Pin (must be PWM capable)
#if defined(ARDUINO_ADAFRUIT_FEATHER_ESP32S3)
    #define IR_SEND_PIN         11
    #define IR_RECV_PIN         12  // Optional IR receiver for learning
#elif defined(ARDUINO_ADAFRUIT_FEATHER_ESP32_V2)
    #define IR_SEND_PIN         26
    #define IR_RECV_PIN         25
#else
    #define IR_SEND_PIN         26
    #define IR_RECV_PIN         25
#endif

// Button Pins (directly wired buttons, directly connect to GND)
#if defined(ARDUINO_ADAFRUIT_FEATHER_ESP32S3)
    #define BTN_UP              1
    #define BTN_DOWN            2
    #define BTN_LEFT            3
    #define BTN_RIGHT           4
    #define BTN_SELECT          5
    #define BTN_BACK            6
    #define BTN_HOME            8
    #define BTN_POWER           9
    #define BTN_VOL_UP          10
    #define BTN_VOL_DOWN        13
    #define BTN_MUTE            14
#else
    #define BTN_UP              32
    #define BTN_DOWN            33
    #define BTN_LEFT            25
    #define BTN_RIGHT           26
    #define BTN_SELECT          27
    #define BTN_BACK            14
    #define BTN_HOME            12
    #define BTN_POWER           13
    #define BTN_VOL_UP          34
    #define BTN_VOL_DOWN        35
    #define BTN_MUTE            36
#endif

// Button array for easy iteration
static const uint8_t BUTTON_PINS[] = {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,
    BTN_SELECT, BTN_BACK, BTN_HOME, BTN_POWER,
    BTN_VOL_UP, BTN_VOL_DOWN, BTN_MUTE
};
static const uint8_t NUM_BUTTONS = sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);

// Button debounce time in milliseconds
#define BUTTON_DEBOUNCE_MS      50
#define BUTTON_LONG_PRESS_MS    800
#define BUTTON_REPEAT_MS        150

// =============================================================================
// Display Configuration
// =============================================================================
#define SCREEN_WIDTH            240
#define SCREEN_HEIGHT           320
#define SCREEN_ROTATION         0       // 0, 1, 2, or 3

// Colors (RGB565)
#define COLOR_BACKGROUND        0x0000  // Black
#define COLOR_TEXT              0xFFFF  // White
#define COLOR_HIGHLIGHT         0x07E0  // Green
#define COLOR_ACCENT            0x001F  // Blue
#define COLOR_WARNING           0xFBE0  // Orange
#define COLOR_ERROR             0xF800  // Red

// =============================================================================
// Bluetooth Configuration
// =============================================================================
#define BLE_DEVICE_NAME         "Universal Remote"
#define BLE_MANUFACTURER        "BabelRemote"

// Google TV uses Android TV Remote Service protocol
// We implement BLE HID for basic control
#define BLE_HID_REPORT_ID       1
#define BLE_CONSUMER_REPORT_ID  2

// =============================================================================
// Storage Configuration (NVS/SPIFFS)
// =============================================================================
#define NVS_NAMESPACE           "remote"
#define DEVICE_CONFIG_FILE      "/config.json"
#define IR_CODES_FILE           "/ir_codes.json"

// Maximum stored devices and codes
#define MAX_DEVICES             10
#define MAX_IR_CODES_PER_DEVICE 50
#define MAX_DEVICE_NAME_LEN     32

// =============================================================================
// FreeRTOS Task Configuration
// =============================================================================
#define TASK_STACK_SIZE_SMALL   2048
#define TASK_STACK_SIZE_MEDIUM  4096
#define TASK_STACK_SIZE_LARGE   8192

#define TASK_PRIORITY_INPUT     3   // Highest - responsive buttons
#define TASK_PRIORITY_DISPLAY   2
#define TASK_PRIORITY_IR        2
#define TASK_PRIORITY_BLE       1   // Lower - runs in background

// Task update intervals (ms)
#define INPUT_POLL_INTERVAL     10
#define DISPLAY_UPDATE_INTERVAL 50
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
