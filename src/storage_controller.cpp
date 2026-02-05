#include "storage_controller.h"

// Global instance
StorageController storage;

StorageController::StorageController()
    : _initialized(false)
{
}

StorageController::~StorageController() {
    end();
}

bool StorageController::begin() {
    if (_initialized) return true;

    // Initialize SPIFFS for larger data storage
    if (!SPIFFS.begin(true)) {
        DEBUG_PRINTLN("SPIFFS mount failed");
        // Continue anyway, NVS will still work
    }

    // Initialize NVS preferences
    if (!_prefs.begin(NVS_NAMESPACE, false)) {
        DEBUG_PRINTLN("NVS initialization failed");
        return false;
    }

    _initialized = true;
    DEBUG_PRINTLN("Storage initialized");
    return true;
}

void StorageController::end() {
    if (_initialized) {
        _prefs.end();
        SPIFFS.end();
        _initialized = false;
    }
}

// Device Profile Management
bool StorageController::saveDevice(uint8_t slot, const DeviceProfile& device) {
    if (!_initialized || slot >= MAX_DEVICES) return false;

    String key = getDeviceKey(slot);
    size_t written = _prefs.putBytes(key.c_str(), &device, sizeof(DeviceProfile));

    DEBUG_PRINTF("Saved device to slot %d: %s\n", slot, device.name);
    return written == sizeof(DeviceProfile);
}

bool StorageController::loadDevice(uint8_t slot, DeviceProfile& device) {
    if (!_initialized || slot >= MAX_DEVICES) return false;

    String key = getDeviceKey(slot);
    size_t read = _prefs.getBytes(key.c_str(), &device, sizeof(DeviceProfile));

    if (read != sizeof(DeviceProfile)) {
        memset(&device, 0, sizeof(DeviceProfile));
        return false;
    }

    return true;
}

bool StorageController::deleteDevice(uint8_t slot) {
    if (!_initialized || slot >= MAX_DEVICES) return false;

    String key = getDeviceKey(slot);
    _prefs.remove(key.c_str());

    // Also delete associated IR codes
    for (uint8_t i = 0; i < MAX_IR_CODES_PER_DEVICE; i++) {
        deleteIRCode(slot, i);
    }

    return true;
}

uint8_t StorageController::getDeviceCount() {
    if (!_initialized) return 0;

    uint8_t count = 0;
    DeviceProfile device;

    for (uint8_t i = 0; i < MAX_DEVICES; i++) {
        if (loadDevice(i, device) && strlen(device.name) > 0) {
            count++;
        }
    }

    return count;
}

bool StorageController::listDevices(char names[][MAX_DEVICE_NAME_LEN], uint8_t& count) {
    if (!_initialized) {
        count = 0;
        return false;
    }

    count = 0;
    DeviceProfile device;

    for (uint8_t i = 0; i < MAX_DEVICES && count < MAX_DEVICES; i++) {
        if (loadDevice(i, device) && strlen(device.name) > 0) {
            strncpy(names[count], device.name, MAX_DEVICE_NAME_LEN - 1);
            names[count][MAX_DEVICE_NAME_LEN - 1] = '\0';
            count++;
        }
    }

    return true;
}

// IR Code Storage
bool StorageController::saveIRCode(uint8_t deviceSlot, uint8_t codeSlot, const IRCode& code) {
    if (!_initialized || deviceSlot >= MAX_DEVICES || codeSlot >= MAX_IR_CODES_PER_DEVICE) {
        return false;
    }

    String key = getIRCodeKey(deviceSlot, codeSlot);
    size_t written = _prefs.putBytes(key.c_str(), &code, sizeof(IRCode));

    return written == sizeof(IRCode);
}

bool StorageController::loadIRCode(uint8_t deviceSlot, uint8_t codeSlot, IRCode& code) {
    if (!_initialized || deviceSlot >= MAX_DEVICES || codeSlot >= MAX_IR_CODES_PER_DEVICE) {
        return false;
    }

    String key = getIRCodeKey(deviceSlot, codeSlot);
    size_t read = _prefs.getBytes(key.c_str(), &code, sizeof(IRCode));

    if (read != sizeof(IRCode)) {
        memset(&code, 0, sizeof(IRCode));
        return false;
    }

    return true;
}

bool StorageController::deleteIRCode(uint8_t deviceSlot, uint8_t codeSlot) {
    if (!_initialized || deviceSlot >= MAX_DEVICES || codeSlot >= MAX_IR_CODES_PER_DEVICE) {
        return false;
    }

    String key = getIRCodeKey(deviceSlot, codeSlot);
    _prefs.remove(key.c_str());

    // Also delete raw data if exists
    String rawKey = getRawIRKey(deviceSlot, codeSlot);
    deleteFile(("/" + rawKey).c_str());

    return true;
}

// Raw IR Code Storage (uses SPIFFS for larger data)
bool StorageController::saveRawIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                       const uint16_t* data, uint16_t length, uint16_t freq) {
    if (!_initialized || data == nullptr || length == 0) return false;

    String filename = "/" + getRawIRKey(deviceSlot, codeSlot);

    // Format: [freq:2bytes][length:2bytes][data:length*2bytes]
    size_t totalSize = 4 + (length * sizeof(uint16_t));
    uint8_t* buffer = new uint8_t[totalSize];

    if (!buffer) return false;

    // Write header
    buffer[0] = freq & 0xFF;
    buffer[1] = (freq >> 8) & 0xFF;
    buffer[2] = length & 0xFF;
    buffer[3] = (length >> 8) & 0xFF;

    // Write data
    memcpy(buffer + 4, data, length * sizeof(uint16_t));

    bool success = writeFile(filename.c_str(), buffer, totalSize);
    delete[] buffer;

    return success;
}

bool StorageController::loadRawIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                       uint16_t* data, uint16_t& length, uint16_t& freq) {
    if (!_initialized || data == nullptr) return false;

    String filename = "/" + getRawIRKey(deviceSlot, codeSlot);

    // First read header to get length
    uint8_t header[4];
    size_t headerSize = 4;
    if (!readFile(filename.c_str(), header, headerSize)) {
        return false;
    }

    freq = header[0] | (header[1] << 8);
    length = header[2] | (header[3] << 8);

    // Now read full file
    size_t totalSize = 4 + (length * sizeof(uint16_t));
    uint8_t* buffer = new uint8_t[totalSize];

    if (!buffer) return false;

    if (!readFile(filename.c_str(), buffer, totalSize)) {
        delete[] buffer;
        return false;
    }

    memcpy(data, buffer + 4, length * sizeof(uint16_t));
    delete[] buffer;

    return true;
}

// Settings
bool StorageController::saveSetting(const char* key, int32_t value) {
    if (!_initialized) return false;
    _prefs.putInt(key, value);
    return true;
}

bool StorageController::saveSetting(const char* key, const char* value) {
    if (!_initialized) return false;
    _prefs.putString(key, value);
    return true;
}

bool StorageController::saveSetting(const char* key, bool value) {
    if (!_initialized) return false;
    _prefs.putBool(key, value);
    return true;
}

int32_t StorageController::loadSettingInt(const char* key, int32_t defaultValue) {
    if (!_initialized) return defaultValue;
    return _prefs.getInt(key, defaultValue);
}

String StorageController::loadSettingString(const char* key, const char* defaultValue) {
    if (!_initialized) return String(defaultValue);
    return _prefs.getString(key, defaultValue);
}

bool StorageController::loadSettingBool(const char* key, bool defaultValue) {
    if (!_initialized) return defaultValue;
    return _prefs.getBool(key, defaultValue);
}

// Active Device
bool StorageController::setActiveDevice(uint8_t slot) {
    return saveSetting("active_dev", (int32_t)slot);
}

uint8_t StorageController::getActiveDevice() {
    return (uint8_t)loadSettingInt("active_dev", 0);
}

// Bluetooth Devices
bool StorageController::saveBTDevice(const char* address, const char* name) {
    if (!_initialized) return false;

    uint8_t count = getBTDeviceCount();
    if (count >= MAX_DEVICES) return false;

    String addrKey = getBTDeviceKey(count) + "_addr";
    String nameKey = getBTDeviceKey(count) + "_name";

    _prefs.putString(addrKey.c_str(), address);
    _prefs.putString(nameKey.c_str(), name);
    _prefs.putUChar("bt_count", count + 1);

    return true;
}

bool StorageController::loadBTDevice(uint8_t index, char* address, char* name) {
    if (!_initialized || index >= getBTDeviceCount()) return false;

    String addrKey = getBTDeviceKey(index) + "_addr";
    String nameKey = getBTDeviceKey(index) + "_name";

    String addr = _prefs.getString(addrKey.c_str(), "");
    String nm = _prefs.getString(nameKey.c_str(), "");

    if (addr.length() == 0) return false;

    strcpy(address, addr.c_str());
    strcpy(name, nm.c_str());

    return true;
}

bool StorageController::deleteBTDevice(const char* address) {
    // Would need to implement shifting remaining devices
    return false;
}

uint8_t StorageController::getBTDeviceCount() {
    if (!_initialized) return 0;
    return _prefs.getUChar("bt_count", 0);
}

// Factory Reset
bool StorageController::factoryReset() {
    if (!_initialized) return false;

    _prefs.clear();
    SPIFFS.format();

    DEBUG_PRINTLN("Factory reset completed");
    return true;
}

// Storage Info
size_t StorageController::getTotalSpace() {
    return SPIFFS.totalBytes();
}

size_t StorageController::getUsedSpace() {
    return SPIFFS.usedBytes();
}

size_t StorageController::getFreeSpace() {
    return getTotalSpace() - getUsedSpace();
}

// Export/Import
bool StorageController::exportConfig(String& json) {
    JsonDocument doc;

    // Export devices
    JsonArray devices = doc["devices"].to<JsonArray>();
    DeviceProfile device;

    for (uint8_t i = 0; i < MAX_DEVICES; i++) {
        if (loadDevice(i, device) && strlen(device.name) > 0) {
            JsonObject d = devices.add<JsonObject>();
            d["slot"] = i;
            d["name"] = device.name;
            d["type"] = (int)device.type;
            d["bluetooth"] = device.useBluetooth;
            if (device.useBluetooth) {
                d["bt_address"] = device.btAddress;
            }
        }
    }

    // Export settings
    doc["active_device"] = getActiveDevice();
    doc["brightness"] = loadSettingInt("brightness", 255);

    serializeJsonPretty(doc, json);
    return true;
}

bool StorageController::importConfig(const String& json) {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, json);
    if (error) {
        DEBUG_PRINTF("JSON parse error: %s\n", error.c_str());
        return false;
    }

    // Import devices
    JsonArray devices = doc["devices"].as<JsonArray>();
    for (JsonObject d : devices) {
        DeviceProfile device;
        memset(&device, 0, sizeof(device));

        uint8_t slot = d["slot"];
        strncpy(device.name, d["name"] | "", MAX_DEVICE_NAME_LEN - 1);
        device.type = (DeviceType)(d["type"] | 0);
        device.useBluetooth = d["bluetooth"] | false;

        if (device.useBluetooth) {
            strncpy(device.btAddress, d["bt_address"] | "", 17);
        }

        saveDevice(slot, device);
    }

    // Import settings
    if (doc.containsKey("active_device")) {
        setActiveDevice(doc["active_device"]);
    }
    if (doc.containsKey("brightness")) {
        saveSetting("brightness", (int32_t)doc["brightness"]);
    }

    return true;
}

// Helper Methods
String StorageController::getDeviceKey(uint8_t slot) {
    char key[16];
    snprintf(key, sizeof(key), "dev_%d", slot);
    return String(key);
}

String StorageController::getIRCodeKey(uint8_t deviceSlot, uint8_t codeSlot) {
    char key[24];
    snprintf(key, sizeof(key), "ir_%d_%d", deviceSlot, codeSlot);
    return String(key);
}

String StorageController::getRawIRKey(uint8_t deviceSlot, uint8_t codeSlot) {
    char key[24];
    snprintf(key, sizeof(key), "raw_%d_%d.bin", deviceSlot, codeSlot);
    return String(key);
}

String StorageController::getBTDeviceKey(uint8_t index) {
    char key[16];
    snprintf(key, sizeof(key), "bt_%d", index);
    return String(key);
}

bool StorageController::writeFile(const char* path, const uint8_t* data, size_t length) {
    File file = SPIFFS.open(path, FILE_WRITE);
    if (!file) {
        DEBUG_PRINTF("Failed to open file for writing: %s\n", path);
        return false;
    }

    size_t written = file.write(data, length);
    file.close();

    return written == length;
}

bool StorageController::readFile(const char* path, uint8_t* data, size_t& length) {
    File file = SPIFFS.open(path, FILE_READ);
    if (!file) {
        DEBUG_PRINTF("Failed to open file for reading: %s\n", path);
        return false;
    }

    size_t available = file.size();
    if (available > length) {
        file.close();
        return false;
    }

    length = file.read(data, available);
    file.close();

    return true;
}

bool StorageController::deleteFile(const char* path) {
    if (!SPIFFS.exists(path)) return true;
    return SPIFFS.remove(path);
}
