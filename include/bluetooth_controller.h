#ifndef BLUETOOTH_CONTROLLER_H
#define BLUETOOTH_CONTROLLER_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEHIDDevice.h>
#include <HIDTypes.h>
#include "config.h"
#include "remote_codes.h"

// =============================================================================
// BLE HID Key Codes (Consumer Control)
// These map to standard USB HID consumer control codes
// =============================================================================
namespace BLEKeys {
    // Media Control
    constexpr uint16_t PLAY_PAUSE       = 0x00CD;
    constexpr uint16_t STOP             = 0x00B7;
    constexpr uint16_t NEXT_TRACK       = 0x00B5;
    constexpr uint16_t PREV_TRACK       = 0x00B6;
    constexpr uint16_t FAST_FORWARD     = 0x00B3;
    constexpr uint16_t REWIND           = 0x00B4;

    // Volume Control
    constexpr uint16_t VOLUME_UP        = 0x00E9;
    constexpr uint16_t VOLUME_DOWN      = 0x00EA;
    constexpr uint16_t MUTE             = 0x00E2;

    // Power
    constexpr uint16_t POWER            = 0x0030;
    constexpr uint16_t SLEEP            = 0x0032;

    // Navigation (using keyboard codes)
    constexpr uint8_t KEY_UP            = 0x52;
    constexpr uint8_t KEY_DOWN          = 0x51;
    constexpr uint8_t KEY_LEFT          = 0x50;
    constexpr uint8_t KEY_RIGHT         = 0x4F;
    constexpr uint8_t KEY_ENTER         = 0x28;
    constexpr uint8_t KEY_ESCAPE        = 0x29;  // Back
    constexpr uint8_t KEY_HOME          = 0x4A;  // Home (Page Up on some devices)

    // Google TV specific (via keyboard)
    constexpr uint8_t KEY_SEARCH        = 0x74;  // F5 - triggers Google Assistant on some devices
}

// =============================================================================
// Connection State
// =============================================================================
enum class BLEState : uint8_t {
    DISCONNECTED = 0,
    ADVERTISING,
    CONNECTING,
    CONNECTED,
    PAIRING,
    ERROR
};

// =============================================================================
// Bluetooth Controller Class
// Implements BLE HID for Google TV / Android TV control
// =============================================================================
class BluetoothController : public BLEServerCallbacks, public BLECharacteristicCallbacks {
public:
    BluetoothController();
    ~BluetoothController();

    // Initialize BLE
    bool begin();
    void end();

    // Connection management
    bool startAdvertising();
    bool stopAdvertising();
    bool disconnect();
    bool isConnected() const { return _state == BLEState::CONNECTED; }
    BLEState getState() const { return _state; }
    String getConnectedDeviceName() const;

    // Pairing
    bool startPairing();
    bool isPairing() const { return _state == BLEState::PAIRING; }
    void setPairingPin(uint32_t pin);

    // Key press methods (keyboard HID)
    bool pressKey(uint8_t keyCode, uint8_t modifiers = 0);
    bool releaseKey();
    bool typeKey(uint8_t keyCode, uint8_t modifiers = 0);

    // Consumer control methods (media/volume)
    bool pressConsumer(uint16_t consumerCode);
    bool releaseConsumer();
    bool sendConsumer(uint16_t consumerCode);

    // Navigation shortcuts
    bool sendUp();
    bool sendDown();
    bool sendLeft();
    bool sendRight();
    bool sendSelect();
    bool sendBack();
    bool sendHome();

    // Media shortcuts
    bool sendPlayPause();
    bool sendVolumeUp();
    bool sendVolumeDown();
    bool sendMute();
    bool sendPower();

    // Google TV specific
    bool sendGoogleAssistant();

    // BLE Callbacks
    void onConnect(BLEServer* server) override;
    void onDisconnect(BLEServer* server) override;
    void onWrite(BLECharacteristic* characteristic) override;

    // Status
    uint8_t getBatteryLevel() const { return _batteryLevel; }
    void setBatteryLevel(uint8_t level);

private:
    BLEServer* _server;
    BLEHIDDevice* _hid;
    BLECharacteristic* _inputKeyboard;
    BLECharacteristic* _inputConsumer;
    BLECharacteristic* _outputKeyboard;
    BLEAdvertising* _advertising;

    BLEState _state;
    uint8_t _batteryLevel;
    bool _initialized;

    // HID Report structures
    struct KeyboardReport {
        uint8_t modifiers;
        uint8_t reserved;
        uint8_t keys[6];
    } _keyboardReport;

    struct ConsumerReport {
        uint16_t code;
    } _consumerReport;

    // Setup HID descriptors
    void setupHID();
    void setupBattery();

    // Send reports
    void sendKeyboardReport();
    void sendConsumerReport();
};

// Global instance
extern BluetoothController bleController;

#endif // BLUETOOTH_CONTROLLER_H
