/**
 * Babel Remote - Universal Remote Control
 *
 * An all-in-one remote supporting:
 * - IR control for TVs, soundbars, and other devices
 * - Bluetooth HID for Google TV / Android TV
 * - TFT display for UI
 * - Physical button input
 *
 * Built for ESP32 (Adafruit Feather series recommended)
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
    SETTINGS,
    IR_LEARN,
    BLE_PAIR
};

struct AppState {
    AppMode mode;
    uint8_t activeDeviceSlot;
    DeviceProfile activeDevice;
    uint8_t menuSelection;
    bool dirty;  // Needs display update
} appState;

// =============================================================================
// FreeRTOS Task Handles
// =============================================================================
TaskHandle_t inputTaskHandle = NULL;
TaskHandle_t displayTaskHandle = NULL;
TaskHandle_t bleTaskHandle = NULL;

// Synchronization
SemaphoreHandle_t stateMutex;
QueueHandle_t actionQueue;

// =============================================================================
// Action Queue Structure
// =============================================================================
struct RemoteAction {
    ButtonAction button;
    ButtonEvent event;
    bool useIR;
    bool useBLE;
};

// =============================================================================
// Forward Declarations
// =============================================================================
void inputTask(void* param);
void displayTask(void* param);
void bleTask(void* param);
void handleButtonEvent(ButtonAction action, ButtonEvent event);
void executeAction(const RemoteAction& action);
void switchMode(AppMode newMode);
void loadActiveDevice();
void handleHomeAction(const RemoteAction& action);
void handleRemoteAction(const RemoteAction& action);
void handleSettingsAction(const RemoteAction& action);
void handleIRLearnAction(const RemoteAction& action);
void handleBLEPairAction(const RemoteAction& action);

// =============================================================================
// Setup
// =============================================================================
void setup() {
    // Initialize serial for debugging
    DEBUG_SERIAL.begin(DEBUG_BAUD);
    DEBUG_PRINTLN("\n\n=== Babel Remote Starting ===");

    // Create synchronization primitives
    stateMutex = xSemaphoreCreateMutex();
    actionQueue = xQueueCreate(16, sizeof(RemoteAction));

    // Initialize storage first (needed for loading saved configs)
    if (!storage.begin()) {
        DEBUG_PRINTLN("Storage init failed!");
    }

    // Initialize display
    if (!display.begin()) {
        DEBUG_PRINTLN("Display init failed!");
    }

    // Show splash screen while initializing other components
    display.showSplashScreen();

    // Initialize IR controller
    if (!irController.begin()) {
        DEBUG_PRINTLN("IR init failed!");
    }

    // Initialize Bluetooth controller
    if (!bleController.begin()) {
        DEBUG_PRINTLN("BLE init failed!");
    }

    // Initialize input controller
    if (!inputController.begin()) {
        DEBUG_PRINTLN("Input init failed!");
    }

    // Set up button callback
    inputController.setCallback(handleButtonEvent);

    // Initialize application state
    appState.mode = AppMode::STARTUP;
    appState.activeDeviceSlot = storage.getActiveDevice();
    appState.menuSelection = 0;
    appState.dirty = true;

    // Load active device profile
    loadActiveDevice();

    // Start Bluetooth advertising
    bleController.startAdvertising();

    // Create FreeRTOS tasks
    xTaskCreatePinnedToCore(
        inputTask,
        "InputTask",
        TASK_STACK_SIZE_SMALL,
        NULL,
        TASK_PRIORITY_INPUT,
        &inputTaskHandle,
        1  // Core 1
    );

    xTaskCreatePinnedToCore(
        displayTask,
        "DisplayTask",
        TASK_STACK_SIZE_MEDIUM,
        NULL,
        TASK_PRIORITY_DISPLAY,
        &displayTaskHandle,
        1  // Core 1
    );

    xTaskCreatePinnedToCore(
        bleTask,
        "BLETask",
        TASK_STACK_SIZE_LARGE,
        NULL,
        TASK_PRIORITY_BLE,
        &bleTaskHandle,
        0  // Core 0 (BLE runs better on core 0)
    );

    // Brief delay for splash screen
    vTaskDelay(pdMS_TO_TICKS(1500));

    // Switch to home mode
    switchMode(AppMode::HOME);

    DEBUG_PRINTLN("=== Babel Remote Ready ===");
}

// =============================================================================
// Main Loop (not used with FreeRTOS tasks, but kept for compatibility)
// =============================================================================
void loop() {
    // All work is done in FreeRTOS tasks
    vTaskDelay(pdMS_TO_TICKS(1000));
}

// =============================================================================
// Input Task - Handles button polling and event processing
// =============================================================================
void inputTask(void* param) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        // Poll buttons
        inputController.update();

        // Process any queued actions
        RemoteAction action;
        while (xQueueReceive(actionQueue, &action, 0) == pdTRUE) {
            executeAction(action);
        }

        // Run at fixed interval
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(INPUT_POLL_INTERVAL));
    }
}

// =============================================================================
// Display Task - Handles screen updates
// =============================================================================
void displayTask(void* param) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        if (xSemaphoreTake(stateMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            if (appState.dirty) {
                // Update display based on current mode
                switch (appState.mode) {
                    case AppMode::HOME:
                        display.setView(ScreenView::HOME);
                        break;

                    case AppMode::REMOTE:
                        display.showRemoteControl(
                            appState.activeDevice.name,
                            appState.activeDevice.type
                        );
                        break;

                    case AppMode::SETTINGS:
                        display.setView(ScreenView::SETTINGS);
                        break;

                    case AppMode::IR_LEARN:
                        display.setView(ScreenView::IR_LEARN);
                        break;

                    case AppMode::BLE_PAIR:
                        display.setView(ScreenView::BLE_PAIR);
                        break;

                    default:
                        break;
                }

                appState.dirty = false;
            }

            // Update status bar
            display.setBluetoothStatus(bleController.isConnected());

            xSemaphoreGive(stateMutex);
        }

        // Update loading animation if active
        display.updateLoadingAnimation();

        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(DISPLAY_UPDATE_INTERVAL));
    }
}

// =============================================================================
// BLE Task - Handles Bluetooth communication
// =============================================================================
void bleTask(void* param) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        // BLE events are handled by callbacks
        // This task can be used for periodic status updates

        // Update battery level (example - would read from ADC)
        // bleController.setBatteryLevel(readBatteryLevel());

        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(BLE_UPDATE_INTERVAL));
    }
}

// =============================================================================
// Button Event Handler (called from ISR context via callback)
// =============================================================================
void handleButtonEvent(ButtonAction action, ButtonEvent event) {
    // Queue action for processing in task context
    RemoteAction remoteAction;
    remoteAction.button = action;
    remoteAction.event = event;
    remoteAction.useIR = !appState.activeDevice.useBluetooth;
    remoteAction.useBLE = appState.activeDevice.useBluetooth;

    xQueueSendFromISR(actionQueue, &remoteAction, NULL);
}

// =============================================================================
// Execute Remote Action
// =============================================================================
void executeAction(const RemoteAction& action) {
    // Only act on press events for navigation, both press and repeat for volume
    if (action.event != ButtonEvent::PRESSED &&
        action.event != ButtonEvent::REPEAT) {
        return;
    }

    // Handle mode-specific actions
    if (xSemaphoreTake(stateMutex, pdMS_TO_TICKS(50)) == pdTRUE) {

        switch (appState.mode) {
            case AppMode::HOME:
                handleHomeAction(action);
                break;

            case AppMode::REMOTE:
                handleRemoteAction(action);
                break;

            case AppMode::SETTINGS:
                handleSettingsAction(action);
                break;

            case AppMode::IR_LEARN:
                handleIRLearnAction(action);
                break;

            case AppMode::BLE_PAIR:
                handleBLEPairAction(action);
                break;

            default:
                break;
        }

        xSemaphoreGive(stateMutex);
    }
}

// =============================================================================
// Mode-Specific Action Handlers
// =============================================================================
void handleHomeAction(const RemoteAction& action) {
    switch (action.button) {
        case ButtonAction::UP:
            if (appState.menuSelection > 0) {
                appState.menuSelection--;
                appState.dirty = true;
            }
            break;

        case ButtonAction::DOWN:
            if (appState.menuSelection < 3) {
                appState.menuSelection++;
                appState.dirty = true;
            }
            break;

        case ButtonAction::SELECT:
            // Handle menu selection
            switch (appState.menuSelection) {
                case 0: // First device
                case 1: // Second device
                    appState.activeDeviceSlot = appState.menuSelection;
                    loadActiveDevice();
                    switchMode(AppMode::REMOTE);
                    break;
                case 2: // Add device
                    // TODO: Device setup wizard
                    break;
                case 3: // Settings
                    switchMode(AppMode::SETTINGS);
                    break;
            }
            break;

        default:
            break;
    }
}

void handleRemoteAction(const RemoteAction& action) {
    bool sent = false;

    // Send to device via appropriate method
    if (action.useBLE && bleController.isConnected()) {
        switch (action.button) {
            case ButtonAction::UP:
                sent = bleController.sendUp();
                break;
            case ButtonAction::DOWN:
                sent = bleController.sendDown();
                break;
            case ButtonAction::LEFT:
                sent = bleController.sendLeft();
                break;
            case ButtonAction::RIGHT:
                sent = bleController.sendRight();
                break;
            case ButtonAction::SELECT:
                sent = bleController.sendSelect();
                break;
            case ButtonAction::BACK:
                sent = bleController.sendBack();
                break;
            case ButtonAction::HOME:
                sent = bleController.sendHome();
                break;
            case ButtonAction::VOL_UP:
                sent = bleController.sendVolumeUp();
                break;
            case ButtonAction::VOL_DOWN:
                sent = bleController.sendVolumeDown();
                break;
            case ButtonAction::MUTE:
                sent = bleController.sendMute();
                break;
            case ButtonAction::POWER:
                sent = bleController.sendPower();
                break;
            default:
                break;
        }

        if (sent) {
            display.showBLESending();
        }
    }

    if (action.useIR) {
        // Get IR code for this button from device profile
        // Using Samsung codes as example - would load from storage
        uint64_t code = 0;

        switch (action.button) {
            case ButtonAction::POWER:
                code = IRCodes::SAMSUNG_POWER;
                break;
            case ButtonAction::VOL_UP:
                code = IRCodes::SAMSUNG_VOL_UP;
                break;
            case ButtonAction::VOL_DOWN:
                code = IRCodes::SAMSUNG_VOL_DOWN;
                break;
            case ButtonAction::MUTE:
                code = IRCodes::SAMSUNG_MUTE;
                break;
            case ButtonAction::UP:
                code = IRCodes::SAMSUNG_UP;
                break;
            case ButtonAction::DOWN:
                code = IRCodes::SAMSUNG_DOWN;
                break;
            case ButtonAction::LEFT:
                code = IRCodes::SAMSUNG_LEFT;
                break;
            case ButtonAction::RIGHT:
                code = IRCodes::SAMSUNG_RIGHT;
                break;
            case ButtonAction::SELECT:
                code = IRCodes::SAMSUNG_SELECT;
                break;
            case ButtonAction::BACK:
                code = IRCodes::SAMSUNG_BACK;
                break;
            case ButtonAction::HOME:
                code = IRCodes::SAMSUNG_HOME;
                break;
            default:
                break;
        }

        if (code != 0) {
            sent = irController.sendSamsung(code);
            if (sent) {
                display.showIRSending();
            }
        }
    }

    // Handle back button for navigation
    if (action.button == ButtonAction::BACK && action.event == ButtonEvent::LONG_PRESS) {
        switchMode(AppMode::HOME);
    }
}

void handleSettingsAction(const RemoteAction& action) {
    switch (action.button) {
        case ButtonAction::UP:
            if (appState.menuSelection > 0) {
                appState.menuSelection--;
                appState.dirty = true;
            }
            break;

        case ButtonAction::DOWN:
            if (appState.menuSelection < 4) {
                appState.menuSelection++;
                appState.dirty = true;
            }
            break;

        case ButtonAction::SELECT:
            switch (appState.menuSelection) {
                case 0: // Brightness
                    // TODO: Brightness adjustment
                    break;
                case 1: // IR Learn
                    switchMode(AppMode::IR_LEARN);
                    break;
                case 2: // BLE Pair
                    switchMode(AppMode::BLE_PAIR);
                    break;
                case 3: // About
                    // TODO: About screen
                    break;
                case 4: // Factory Reset
                    // TODO: Confirmation dialog
                    break;
            }
            break;

        case ButtonAction::BACK:
            switchMode(AppMode::HOME);
            break;

        default:
            break;
    }
}

void handleIRLearnAction(const RemoteAction& action) {
    if (action.button == ButtonAction::BACK) {
        irController.stopLearning();
        switchMode(AppMode::SETTINGS);
    }
}

void handleBLEPairAction(const RemoteAction& action) {
    if (action.button == ButtonAction::BACK) {
        bleController.stopAdvertising();
        switchMode(AppMode::SETTINGS);
    }
}

// =============================================================================
// Utility Functions
// =============================================================================
void switchMode(AppMode newMode) {
    appState.mode = newMode;
    appState.menuSelection = 0;
    appState.dirty = true;

    DEBUG_PRINTF("Mode changed to: %d\n", (int)newMode);

    // Mode-specific initialization
    switch (newMode) {
        case AppMode::IR_LEARN:
            irController.startLearning();
            display.startLoadingAnimation();
            break;

        case AppMode::BLE_PAIR:
            bleController.startPairing();
            display.startLoadingAnimation();
            break;

        default:
            display.stopLoadingAnimation();
            break;
    }
}

void loadActiveDevice() {
    if (!storage.loadDevice(appState.activeDeviceSlot, appState.activeDevice)) {
        // No device saved, use defaults
        strcpy(appState.activeDevice.name, "Default TV");
        appState.activeDevice.type = DeviceType::TV;
        appState.activeDevice.useBluetooth = false;
    }

    DEBUG_PRINTF("Loaded device: %s (BT: %d)\n",
                 appState.activeDevice.name,
                 appState.activeDevice.useBluetooth);
}
