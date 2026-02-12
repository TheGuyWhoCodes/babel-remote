/**
 * Babel Remote — ESP32 eInk Universal Remote Control
 *
 * Hardware: Adafruit ESP32 Feather V2
 *           + Adafruit 3.52" 340x180 Quad-Color eInk (via eInk Feather Friend)
 *           + 5x4 button matrix (20 buttons)
 *           + IR LED on GPIO 26
 *           + BLE HID (Google TV) + custom GATT (base station)
 */

#include <Arduino.h>
#include "config.h"
#include "ir_controller.h"
#include "bluetooth_controller.h"
#include "display_controller.h"
#include "input_controller.h"
#include "storage_controller.h"
#include "remote_codes.h"

// =============================================================================
// Application State
// =============================================================================
enum class AppMode : uint8_t {
    STARTUP,
    HOME,
    REMOTE,
    WEATHER,
    STATUS
};

struct AppState {
    AppMode mode;
    uint8_t activeDeviceSlot;
    DeviceProfile activeDevice;
    bool dirty;  // needs display update
} appState;

// =============================================================================
// FreeRTOS handles
// =============================================================================
TaskHandle_t inputTaskHandle   = NULL;
TaskHandle_t displayTaskHandle = NULL;

SemaphoreHandle_t stateMutex;
QueueHandle_t actionQueue;

struct RemoteAction {
    ButtonAction button;
    ButtonEvent  event;
};

// =============================================================================
// Forward declarations
// =============================================================================
void inputTask(void* param);
void displayTask(void* param);
void handleButtonEvent(ButtonAction action, ButtonEvent event);
void executeAction(const RemoteAction& action);
void switchMode(AppMode newMode);
void loadActiveDevice();
void onBaseMessage(const uint8_t* data, size_t len);

// =============================================================================
// Setup
// =============================================================================
void setup() {
    DEBUG_SERIAL.begin(DEBUG_BAUD);
    DEBUG_PRINTLN("\n\n=== Babel Remote Starting ===");

    stateMutex  = xSemaphoreCreateMutex();
    actionQueue = xQueueCreate(16, sizeof(RemoteAction));

    // Storage
    if (!storage.begin()) {
        DEBUG_PRINTLN("Storage init failed!");
    }

    // Display — show splash immediately
    if (!displayController.begin()) {
        DEBUG_PRINTLN("Display init failed!");
    }
    displayController.showSplash();

    // IR
    if (!irController.begin()) {
        DEBUG_PRINTLN("IR init failed!");
    }

    // BLE
    if (!bleController.begin()) {
        DEBUG_PRINTLN("BLE init failed!");
    }
    bleController.setBaseMessageCallback(onBaseMessage);
    bleController.startAdvertising();

    // Input (button matrix)
    if (!inputController.begin()) {
        DEBUG_PRINTLN("Input init failed!");
    }
    inputController.setCallback(handleButtonEvent);

    // App state
    appState.mode = AppMode::STARTUP;
    appState.activeDeviceSlot = storage.getActiveDevice();
    appState.dirty = true;
    loadActiveDevice();

    // FreeRTOS tasks
    xTaskCreatePinnedToCore(inputTask, "InputTask",
        TASK_STACK_SIZE_SMALL, NULL, TASK_PRIORITY_INPUT, &inputTaskHandle, 1);

    xTaskCreatePinnedToCore(displayTask, "DisplayTask",
        TASK_STACK_SIZE_MEDIUM, NULL, TASK_PRIORITY_DISPLAY, &displayTaskHandle, 1);

    // Let splash show for a moment, then go home
    vTaskDelay(pdMS_TO_TICKS(2000));
    switchMode(AppMode::HOME);

    DEBUG_PRINTLN("=== Babel Remote Ready ===");
}

// =============================================================================
// Main loop (work done in tasks)
// =============================================================================
void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}

// =============================================================================
// Input task — scans button matrix, dispatches actions
// =============================================================================
void inputTask(void* param) {
    TickType_t lastWake = xTaskGetTickCount();
    while (true) {
        inputController.update();

        RemoteAction action;
        while (xQueueReceive(actionQueue, &action, 0) == pdTRUE) {
            executeAction(action);
        }

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(INPUT_POLL_INTERVAL));
    }
}

// =============================================================================
// Display task — redraws only when dirty flag is set
// =============================================================================
void displayTask(void* param) {
    TickType_t lastWake = xTaskGetTickCount();
    while (true) {
        if (xSemaphoreTake(stateMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (appState.dirty) {
                switch (appState.mode) {
                    case AppMode::HOME:
                        displayController.showHome(
                            bleController.isConnected(),
                            bleController.getBatteryLevel());
                        break;
                    case AppMode::REMOTE:
                        displayController.showRemote(
                            appState.activeDevice.name,
                            bleController.isConnected());
                        break;
                    default:
                        break;
                }
                appState.dirty = false;
            }
            xSemaphoreGive(stateMutex);
        }
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(DISPLAY_UPDATE_INTERVAL));
    }
}

// =============================================================================
// Button callback (called from input task context)
// =============================================================================
void handleButtonEvent(ButtonAction action, ButtonEvent event) {
    RemoteAction ra = { action, event };
    xQueueSend(actionQueue, &ra, 0);
}

// =============================================================================
// Execute a remote action
// =============================================================================
void executeAction(const RemoteAction& action) {
    if (action.event != ButtonEvent::PRESSED &&
        action.event != ButtonEvent::REPEAT) {
        return;
    }

    DEBUG_PRINTF("[Action] button=%d event=%d\n",
                 (int)action.button, (int)action.event);

    if (xSemaphoreTake(stateMutex, pdMS_TO_TICKS(50)) == pdTRUE) {

        // --- Global actions (work in any mode) ---
        switch (action.button) {
            case ButtonAction::BASE_STATION: {
                // Send a request to the base station
                const char* msg = "{\"cmd\":\"status\"}";
                bleController.sendToBase(
                    reinterpret_cast<const uint8_t*>(msg), strlen(msg));
                xSemaphoreGive(stateMutex);
                return;
            }
            case ButtonAction::ASSISTANT:
                bleController.sendGoogleAssistant();
                xSemaphoreGive(stateMutex);
                return;
            default:
                break;
        }

        // --- Mode-specific ---
        switch (appState.mode) {
            case AppMode::HOME:
                // Any button press in home → switch to remote mode
                if (action.button == ButtonAction::SELECT ||
                    action.button == ButtonAction::POWER) {
                    switchMode(AppMode::REMOTE);
                }
                break;

            case AppMode::REMOTE: {
                // Back long-press → home
                if (action.button == ButtonAction::BACK &&
                    action.event == ButtonEvent::REPEAT) {
                    switchMode(AppMode::HOME);
                    break;
                }

                bool useBLE = appState.activeDevice.useBluetooth &&
                              bleController.isConnected();

                // BLE HID
                if (useBLE) {
                    switch (action.button) {
                        case ButtonAction::UP:        bleController.sendUp(); break;
                        case ButtonAction::DOWN:      bleController.sendDown(); break;
                        case ButtonAction::LEFT:      bleController.sendLeft(); break;
                        case ButtonAction::RIGHT:     bleController.sendRight(); break;
                        case ButtonAction::SELECT:    bleController.sendSelect(); break;
                        case ButtonAction::BACK:      bleController.sendBack(); break;
                        case ButtonAction::HOME:      bleController.sendHome(); break;
                        case ButtonAction::VOL_UP:    bleController.sendVolumeUp(); break;
                        case ButtonAction::VOL_DOWN:  bleController.sendVolumeDown(); break;
                        case ButtonAction::MUTE:      bleController.sendMute(); break;
                        case ButtonAction::POWER:     bleController.sendPower(); break;
                        case ButtonAction::PLAY_PAUSE:bleController.sendPlayPause(); break;
                        case ButtonAction::REWIND:    bleController.sendRewind(); break;
                        case ButtonAction::FAST_FORWARD: bleController.sendFastForward(); break;
                        default: break;
                    }
                }

                // IR (always send if we have a code — allows dual control)
                if (!appState.activeDevice.useBluetooth) {
                    uint64_t code = 0;
                    switch (action.button) {
                        case ButtonAction::POWER:    code = IRCodes::SAMSUNG_POWER; break;
                        case ButtonAction::VOL_UP:   code = IRCodes::SAMSUNG_VOL_UP; break;
                        case ButtonAction::VOL_DOWN: code = IRCodes::SAMSUNG_VOL_DOWN; break;
                        case ButtonAction::MUTE:     code = IRCodes::SAMSUNG_MUTE; break;
                        case ButtonAction::CH_UP:    code = IRCodes::SAMSUNG_CH_UP; break;
                        case ButtonAction::CH_DOWN:  code = IRCodes::SAMSUNG_CH_DOWN; break;
                        case ButtonAction::INPUT_SOURCE: code = IRCodes::SAMSUNG_INPUT; break;
                        case ButtonAction::UP:       code = IRCodes::SAMSUNG_UP; break;
                        case ButtonAction::DOWN:     code = IRCodes::SAMSUNG_DOWN; break;
                        case ButtonAction::LEFT:     code = IRCodes::SAMSUNG_LEFT; break;
                        case ButtonAction::RIGHT:    code = IRCodes::SAMSUNG_RIGHT; break;
                        case ButtonAction::SELECT:   code = IRCodes::SAMSUNG_SELECT; break;
                        case ButtonAction::BACK:     code = IRCodes::SAMSUNG_BACK; break;
                        case ButtonAction::HOME:     code = IRCodes::SAMSUNG_HOME; break;
                        default: break;
                    }
                    if (code != 0) {
                        irController.sendSamsung(code);
                    }
                }
                break;
            }

            default:
                break;
        }

        xSemaphoreGive(stateMutex);
    }
}

// =============================================================================
// Mode switching
// =============================================================================
void switchMode(AppMode newMode) {
    appState.mode = newMode;
    appState.dirty = true;
    DEBUG_PRINTF("[App] Mode → %d\n", (int)newMode);
}

void loadActiveDevice() {
    if (!storage.loadDevice(appState.activeDeviceSlot, appState.activeDevice)) {
        strcpy(appState.activeDevice.name, "Samsung TV");
        appState.activeDevice.type = DeviceType::TV;
        appState.activeDevice.useBluetooth = false;
    }
    DEBUG_PRINTF("[App] Device: %s (BT=%d)\n",
                 appState.activeDevice.name,
                 appState.activeDevice.useBluetooth);
}

// =============================================================================
// Base station message handler
// =============================================================================
void onBaseMessage(const uint8_t* data, size_t len) {
    // Display whatever the base sends — weather, time, status, etc.
    char buf[256];
    size_t copyLen = (len < sizeof(buf) - 1) ? len : sizeof(buf) - 1;
    memcpy(buf, data, copyLen);
    buf[copyLen] = '\0';

    DEBUG_PRINTF("[Base] Received: %s\n", buf);

    if (xSemaphoreTake(stateMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        displayController.showMessage("Base Station", buf);
        appState.dirty = false;  // we just drew
        xSemaphoreGive(stateMutex);
    }
}
