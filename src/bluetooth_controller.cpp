#include "bluetooth_controller.h"

// Global instance
BluetoothController bleController;

// HID Report Descriptors
// Keyboard + Consumer Control combined descriptor
static const uint8_t HID_REPORT_DESCRIPTOR[] = {
    // Keyboard
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x05, 0x07,        //   Usage Page (Key Codes)
    0x19, 0xE0,        //   Usage Minimum (224)
    0x29, 0xE7,        //   Usage Maximum (231)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x01,        //   Input (Constant)
    0x95, 0x06,        //   Report Count (6)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x65,        //   Logical Maximum (101)
    0x05, 0x07,        //   Usage Page (Key Codes)
    0x19, 0x00,        //   Usage Minimum (0)
    0x29, 0x65,        //   Usage Maximum (101)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection

    // Consumer Control
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x02,        //   Report ID (2)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x1F,  //   Logical Maximum (8191)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x1F,  //   Usage Maximum (8191)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0               // End Collection
};

BluetoothController::BluetoothController()
    : _server(nullptr)
    , _hid(nullptr)
    , _inputKeyboard(nullptr)
    , _inputConsumer(nullptr)
    , _outputKeyboard(nullptr)
    , _advertising(nullptr)
    , _state(BLEState::DISCONNECTED)
    , _batteryLevel(100)
    , _initialized(false)
{
    memset(&_keyboardReport, 0, sizeof(_keyboardReport));
    memset(&_consumerReport, 0, sizeof(_consumerReport));
}

BluetoothController::~BluetoothController() {
    end();
}

bool BluetoothController::begin() {
    if (_initialized) return true;

    DEBUG_PRINTLN("Initializing BLE...");

    // Initialize BLE
    BLEDevice::init(BLE_DEVICE_NAME);

    // Create server
    _server = BLEDevice::createServer();
    _server->setCallbacks(this);

    // Create HID device
    _hid = new BLEHIDDevice(_server);

    // Set manufacturer
    _hid->manufacturer()->setValue(BLE_MANUFACTURER);

    // Set PnP ID (vendor ID, product ID, product version)
    _hid->pnp(0x02, 0x05AC, 0x820A, 0x0210);  // Generic values

    // Set HID info (country, flags)
    _hid->hidInfo(0x00, 0x01);  // Not localized, normally connectable

    // Set report map
    _hid->reportMap((uint8_t*)HID_REPORT_DESCRIPTOR, sizeof(HID_REPORT_DESCRIPTOR));

    // Create input/output characteristics for keyboard
    _inputKeyboard = _hid->inputReport(BLE_HID_REPORT_ID);
    _outputKeyboard = _hid->outputReport(BLE_HID_REPORT_ID);

    // Create input characteristic for consumer control
    _inputConsumer = _hid->inputReport(BLE_CONSUMER_REPORT_ID);

    // Set output callback
    if (_outputKeyboard) {
        _outputKeyboard->setCallbacks(this);
    }

    // Setup battery service
    setupBattery();

    // Start HID service
    _hid->startServices();

    // Setup advertising
    _advertising = _server->getAdvertising();
    _advertising->setAppearance(HID_KEYBOARD);
    _advertising->addServiceUUID(_hid->hidService()->getUUID());
    _advertising->setScanResponse(true);
    _advertising->setMinPreferred(0x06);
    _advertising->setMinPreferred(0x12);

    _initialized = true;
    _state = BLEState::DISCONNECTED;

    DEBUG_PRINTLN("BLE initialized successfully");
    return true;
}

void BluetoothController::end() {
    if (!_initialized) return;

    stopAdvertising();
    disconnect();

    // BLEDevice doesn't have a clean deinit, but we can stop services
    _initialized = false;
    _state = BLEState::DISCONNECTED;
}

void BluetoothController::setupBattery() {
    BLEService* batteryService = _server->createService(BLEUUID((uint16_t)0x180F));

    BLECharacteristic* batteryChar = batteryService->createCharacteristic(
        BLEUUID((uint16_t)0x2A19),
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );

    batteryChar->setValue(&_batteryLevel, 1);
    batteryService->start();
}

bool BluetoothController::startAdvertising() {
    if (!_initialized) return false;

    _advertising->start();
    _state = BLEState::ADVERTISING;
    DEBUG_PRINTLN("BLE advertising started");
    return true;
}

bool BluetoothController::stopAdvertising() {
    if (!_initialized) return false;

    _advertising->stop();
    if (_state == BLEState::ADVERTISING) {
        _state = BLEState::DISCONNECTED;
    }
    DEBUG_PRINTLN("BLE advertising stopped");
    return true;
}

bool BluetoothController::disconnect() {
    if (!_initialized || _state != BLEState::CONNECTED) return false;

    // Disconnect all connected clients
    _server->disconnect(_server->getConnId());
    _state = BLEState::DISCONNECTED;
    return true;
}

String BluetoothController::getConnectedDeviceName() const {
    // BLE doesn't easily provide peer device name
    // This would require GAP queries
    return "Connected Device";
}

bool BluetoothController::startPairing() {
    if (!_initialized) return false;

    _state = BLEState::PAIRING;
    return startAdvertising();
}

void BluetoothController::setPairingPin(uint32_t pin) {
    // ESP32 BLE security
    esp_ble_auth_req_t auth_req = ESP_LE_AUTH_REQ_SC_MITM_BOND;
    esp_ble_io_cap_t iocap = ESP_IO_CAP_OUT;
    uint8_t key_size = 16;
    uint8_t init_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
    uint8_t rsp_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;

    esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE, &auth_req, sizeof(auth_req));
    esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE, &iocap, sizeof(iocap));
    esp_ble_gap_set_security_param(ESP_BLE_SM_MAX_KEY_SIZE, &key_size, sizeof(key_size));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_INIT_KEY, &init_key, sizeof(init_key));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_RSP_KEY, &rsp_key, sizeof(rsp_key));

    uint32_t passkey = pin;
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &passkey, sizeof(passkey));
}

void BluetoothController::setBatteryLevel(uint8_t level) {
    _batteryLevel = level;
    // Update battery characteristic if connected
}

// Keyboard HID methods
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
    delay(10);
    return releaseKey();
}

void BluetoothController::sendKeyboardReport() {
    if (_inputKeyboard) {
        _inputKeyboard->setValue((uint8_t*)&_keyboardReport, sizeof(_keyboardReport));
        _inputKeyboard->notify();
    }
}

// Consumer Control methods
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
    delay(10);
    return releaseConsumer();
}

void BluetoothController::sendConsumerReport() {
    if (_inputConsumer) {
        _inputConsumer->setValue((uint8_t*)&_consumerReport, sizeof(_consumerReport));
        _inputConsumer->notify();
    }
}

// Navigation shortcuts
bool BluetoothController::sendUp() {
    return typeKey(BLEKeys::KEY_UP);
}

bool BluetoothController::sendDown() {
    return typeKey(BLEKeys::KEY_DOWN);
}

bool BluetoothController::sendLeft() {
    return typeKey(BLEKeys::KEY_LEFT);
}

bool BluetoothController::sendRight() {
    return typeKey(BLEKeys::KEY_RIGHT);
}

bool BluetoothController::sendSelect() {
    return typeKey(BLEKeys::KEY_ENTER);
}

bool BluetoothController::sendBack() {
    return typeKey(BLEKeys::KEY_ESCAPE);
}

bool BluetoothController::sendHome() {
    return typeKey(BLEKeys::KEY_HOME);
}

// Media shortcuts
bool BluetoothController::sendPlayPause() {
    return sendConsumer(BLEKeys::PLAY_PAUSE);
}

bool BluetoothController::sendVolumeUp() {
    return sendConsumer(BLEKeys::VOLUME_UP);
}

bool BluetoothController::sendVolumeDown() {
    return sendConsumer(BLEKeys::VOLUME_DOWN);
}

bool BluetoothController::sendMute() {
    return sendConsumer(BLEKeys::MUTE);
}

bool BluetoothController::sendPower() {
    return sendConsumer(BLEKeys::POWER);
}

bool BluetoothController::sendGoogleAssistant() {
    // Trigger voice search / Google Assistant
    // This varies by device - some use search key, some use specific shortcuts
    return typeKey(BLEKeys::KEY_SEARCH);
}

// BLE Callbacks
void BluetoothController::onConnect(BLEServer* server) {
    _state = BLEState::CONNECTED;
    DEBUG_PRINTLN("BLE client connected");
}

void BluetoothController::onDisconnect(BLEServer* server) {
    _state = BLEState::DISCONNECTED;
    DEBUG_PRINTLN("BLE client disconnected");

    // Restart advertising
    delay(500);
    startAdvertising();
}

void BluetoothController::onWrite(BLECharacteristic* characteristic) {
    // Handle LED state from host (caps lock, num lock, etc.)
    // Currently ignored for remote control use
}
