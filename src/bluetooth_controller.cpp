#include "bluetooth_controller.h"
#include <BLE2902.h>

// Global instance
BluetoothController bleController;

// ---------------------------------------------------------------------------
// HID Report Descriptor — keyboard + consumer control
// ---------------------------------------------------------------------------
static const uint8_t HID_REPORT_DESCRIPTOR[] = {
    // Keyboard (report ID 1)
    0x05, 0x01,       // Usage Page (Generic Desktop)
    0x09, 0x06,       // Usage (Keyboard)
    0xA1, 0x01,       // Collection (Application)
    0x85, 0x01,       //   Report ID (1)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0xE0,       //   Usage Minimum (224)
    0x29, 0xE7,       //   Usage Maximum (231)
    0x15, 0x00,       //   Logical Minimum (0)
    0x25, 0x01,       //   Logical Maximum (1)
    0x75, 0x01,       //   Report Size (1)
    0x95, 0x08,       //   Report Count (8)
    0x81, 0x02,       //   Input (Data, Variable, Absolute) — modifiers
    0x95, 0x01,       //   Report Count (1)
    0x75, 0x08,       //   Report Size (8)
    0x81, 0x01,       //   Input (Constant) — reserved byte
    0x95, 0x06,       //   Report Count (6)
    0x75, 0x08,       //   Report Size (8)
    0x15, 0x00,       //   Logical Minimum (0)
    0x25, 0x65,       //   Logical Maximum (101)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0x00,       //   Usage Minimum (0)
    0x29, 0x65,       //   Usage Maximum (101)
    0x81, 0x00,       //   Input (Data, Array)
    0xC0,             // End Collection

    // Consumer Control (report ID 2)
    0x05, 0x0C,       // Usage Page (Consumer)
    0x09, 0x01,       // Usage (Consumer Control)
    0xA1, 0x01,       // Collection (Application)
    0x85, 0x02,       //   Report ID (2)
    0x15, 0x00,       //   Logical Minimum (0)
    0x26, 0xFF, 0x03, //   Logical Maximum (1023)
    0x19, 0x00,       //   Usage Minimum (0)
    0x2A, 0xFF, 0x03, //   Usage Maximum (1023)
    0x75, 0x10,       //   Report Size (16)
    0x95, 0x01,       //   Report Count (1)
    0x81, 0x00,       //   Input (Data, Array)
    0xC0              // End Collection
};

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
BluetoothController::BluetoothController()
    : _server(nullptr),
      _hid(nullptr),
      _inputKeyboard(nullptr),
      _inputConsumer(nullptr),
      _outputKeyboard(nullptr),
      _advertising(nullptr),
      _babelService(nullptr),
      _txChar(nullptr),
      _rxChar(nullptr),
      _baseCb(nullptr),
      _state(BLEState::DISCONNECTED),
      _batteryLevel(100),
      _initialized(false) {
    memset(&_keyboardReport, 0, sizeof(_keyboardReport));
    memset(&_consumerReport, 0, sizeof(_consumerReport));
}

BluetoothController::~BluetoothController() {
    end();
}

// ---------------------------------------------------------------------------
// Initialisation
// ---------------------------------------------------------------------------
bool BluetoothController::begin() {
    BLEDevice::init(BLE_DEVICE_NAME);
    _server = BLEDevice::createServer();
    _server->setCallbacks(this);

    setupHID();
    setupBabelService();
    setupBattery();

    _advertising = BLEDevice::getAdvertising();
    _advertising->setAppearance(HID_KEYBOARD);
    _advertising->addServiceUUID(_hid->hidService()->getUUID());
    _advertising->addServiceUUID(BABEL_SERVICE_UUID);

    _initialized = true;
    DEBUG_PRINTLN("[BLE] Initialized — HID + Babel GATT service");
    return true;
}

void BluetoothController::end() {
    if (_initialized) {
        stopAdvertising();
        BLEDevice::deinit(false);
        _initialized = false;
    }
}

// ---------------------------------------------------------------------------
// HID setup
// ---------------------------------------------------------------------------
void BluetoothController::setupHID() {
    _hid = new BLEHIDDevice(_server);

    _inputKeyboard = _hid->inputReport(BLE_HID_REPORT_ID);
    _inputConsumer = _hid->inputReport(BLE_CONSUMER_REPORT_ID);
    _outputKeyboard = _hid->outputReport(BLE_HID_REPORT_ID);
    _outputKeyboard->setCallbacks(this);

    _hid->manufacturer()->setValue(BLE_MANUFACTURER);
    _hid->pnp(0x02, 0x05AC, 0x820A, 0x0210);
    _hid->hidInfo(0x00, 0x01);

    _hid->reportMap(
        const_cast<uint8_t*>(HID_REPORT_DESCRIPTOR),
        sizeof(HID_REPORT_DESCRIPTOR));

    _hid->startServices();
}

// ---------------------------------------------------------------------------
// Custom GATT service for base station communication
// ---------------------------------------------------------------------------
void BluetoothController::setupBabelService() {
    _babelService = _server->createService(BABEL_SERVICE_UUID);

    // TX characteristic: remote → base (notify)
    _txChar = _babelService->createCharacteristic(
        BABEL_TX_CHAR_UUID,
        BLECharacteristic::PROPERTY_NOTIFY);
    _txChar->addDescriptor(new BLE2902());

    // RX characteristic: base → remote (write)
    _rxChar = _babelService->createCharacteristic(
        BABEL_RX_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE);
    _rxChar->setCallbacks(this);

    _babelService->start();
}

void BluetoothController::setupBattery() {
    // Battery service is set up internally by BLEHIDDevice
    _hid->setBatteryLevel(_batteryLevel);
}

// ---------------------------------------------------------------------------
// Advertising
// ---------------------------------------------------------------------------
bool BluetoothController::startAdvertising() {
    if (!_initialized) return false;
    _advertising->start();
    _state = BLEState::ADVERTISING;
    DEBUG_PRINTLN("[BLE] Advertising started");
    return true;
}

bool BluetoothController::stopAdvertising() {
    if (!_initialized) return false;
    _advertising->stop();
    if (_state == BLEState::ADVERTISING) _state = BLEState::DISCONNECTED;
    return true;
}

bool BluetoothController::disconnect() {
    if (!_initialized || _state != BLEState::CONNECTED) return false;
    _server->disconnect(_server->getConnId());
    return true;
}

bool BluetoothController::startPairing() {
    _state = BLEState::PAIRING;
    return startAdvertising();
}

// ---------------------------------------------------------------------------
// BLE callbacks
// ---------------------------------------------------------------------------
void BluetoothController::onConnect(BLEServer* server) {
    _state = BLEState::CONNECTED;
    DEBUG_PRINTLN("[BLE] Device connected");
}

void BluetoothController::onDisconnect(BLEServer* server) {
    _state = BLEState::DISCONNECTED;
    DEBUG_PRINTLN("[BLE] Device disconnected — restarting advertising");
    startAdvertising();
}

void BluetoothController::onWrite(BLECharacteristic* characteristic) {
    // Incoming write on the Babel RX characteristic
    if (characteristic == _rxChar && _baseCb) {
        std::string val = characteristic->getValue();
        _baseCb(reinterpret_cast<const uint8_t*>(val.c_str()), val.length());
    }
}

// ---------------------------------------------------------------------------
// Battery
// ---------------------------------------------------------------------------
void BluetoothController::setBatteryLevel(uint8_t level) {
    _batteryLevel = level;
    if (_hid) _hid->setBatteryLevel(level);
}

// ---------------------------------------------------------------------------
// Keyboard HID
// ---------------------------------------------------------------------------
bool BluetoothController::pressKey(uint8_t keyCode, uint8_t modifiers) {
    if (_state != BLEState::CONNECTED) return false;
    _keyboardReport.modifiers = modifiers;
    _keyboardReport.keys[0] = keyCode;
    sendKeyboardReport();
    return true;
}

bool BluetoothController::releaseKey() {
    if (_state != BLEState::CONNECTED) return false;
    memset(&_keyboardReport, 0, sizeof(_keyboardReport));
    sendKeyboardReport();
    return true;
}

bool BluetoothController::typeKey(uint8_t keyCode, uint8_t modifiers) {
    if (!pressKey(keyCode, modifiers)) return false;
    delay(20);
    return releaseKey();
}

void BluetoothController::sendKeyboardReport() {
    _inputKeyboard->setValue(
        reinterpret_cast<uint8_t*>(&_keyboardReport),
        sizeof(_keyboardReport));
    _inputKeyboard->notify();
}

// ---------------------------------------------------------------------------
// Consumer HID
// ---------------------------------------------------------------------------
bool BluetoothController::pressConsumer(uint16_t consumerCode) {
    if (_state != BLEState::CONNECTED) return false;
    _consumerReport.code = consumerCode;
    sendConsumerReport();
    return true;
}

bool BluetoothController::releaseConsumer() {
    if (_state != BLEState::CONNECTED) return false;
    _consumerReport.code = 0;
    sendConsumerReport();
    return true;
}

bool BluetoothController::sendConsumer(uint16_t consumerCode) {
    if (!pressConsumer(consumerCode)) return false;
    delay(20);
    return releaseConsumer();
}

void BluetoothController::sendConsumerReport() {
    _inputConsumer->setValue(
        reinterpret_cast<uint8_t*>(&_consumerReport),
        sizeof(_consumerReport));
    _inputConsumer->notify();
}

// ---------------------------------------------------------------------------
// Shortcut methods
// ---------------------------------------------------------------------------
bool BluetoothController::sendUp()        { return typeKey(BLEKeys::KEY_UP); }
bool BluetoothController::sendDown()      { return typeKey(BLEKeys::KEY_DOWN); }
bool BluetoothController::sendLeft()      { return typeKey(BLEKeys::KEY_LEFT); }
bool BluetoothController::sendRight()     { return typeKey(BLEKeys::KEY_RIGHT); }
bool BluetoothController::sendSelect()    { return typeKey(BLEKeys::KEY_ENTER); }
bool BluetoothController::sendBack()      { return typeKey(BLEKeys::KEY_ESCAPE); }
bool BluetoothController::sendHome()      { return typeKey(BLEKeys::KEY_HOME); }

bool BluetoothController::sendPlayPause()   { return sendConsumer(BLEKeys::PLAY_PAUSE); }
bool BluetoothController::sendVolumeUp()    { return sendConsumer(BLEKeys::VOLUME_UP); }
bool BluetoothController::sendVolumeDown()  { return sendConsumer(BLEKeys::VOLUME_DOWN); }
bool BluetoothController::sendMute()        { return sendConsumer(BLEKeys::MUTE); }
bool BluetoothController::sendPower()       { return sendConsumer(BLEKeys::POWER); }
bool BluetoothController::sendRewind()      { return sendConsumer(BLEKeys::REWIND); }
bool BluetoothController::sendFastForward() { return sendConsumer(BLEKeys::FAST_FORWARD); }

bool BluetoothController::sendGoogleAssistant() {
    return typeKey(BLEKeys::KEY_SEARCH);
}

// ---------------------------------------------------------------------------
// Base station comms
// ---------------------------------------------------------------------------
bool BluetoothController::sendToBase(const uint8_t* data, size_t len) {
    if (_state != BLEState::CONNECTED || !_txChar) return false;
    _txChar->setValue(const_cast<uint8_t*>(data), len);
    _txChar->notify();
    return true;
}
