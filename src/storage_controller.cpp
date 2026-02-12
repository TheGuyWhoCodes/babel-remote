#include "storage_controller.h"

// Global instance
StorageController storage;

StorageController::StorageController() : _initialized(false) {}
StorageController::~StorageController() { end(); }

bool StorageController::begin() {
    if (!SPIFFS.begin(true)) {
        DEBUG_PRINTLN("[Storage] SPIFFS mount failed");
        return false;
    }
    _prefs.begin(NVS_NAMESPACE, false);
    _initialized = true;
    DEBUG_PRINTLN("[Storage] Initialized (NVS + SPIFFS)");
    return true;
}

void StorageController::end() {
    if (_initialized) {
        _prefs.end();
        SPIFFS.end();
        _initialized = false;
    }
}

// ---------------------------------------------------------------------------
// Device profiles
// ---------------------------------------------------------------------------
bool StorageController::saveDevice(uint8_t slot, const DeviceProfile& device) {
    if (!_initialized || slot >= MAX_DEVICES) return false;
    String key = getDeviceKey(slot);
    return _prefs.putBytes(key.c_str(), &device, sizeof(device)) > 0;
}

bool StorageController::loadDevice(uint8_t slot, DeviceProfile& device) {
    if (!_initialized || slot >= MAX_DEVICES) return false;
    String key = getDeviceKey(slot);
    return _prefs.getBytes(key.c_str(), &device, sizeof(device)) == sizeof(device);
}

bool StorageController::deleteDevice(uint8_t slot) {
    if (!_initialized || slot >= MAX_DEVICES) return false;
    return _prefs.remove(getDeviceKey(slot).c_str());
}

uint8_t StorageController::getDeviceCount() {
    uint8_t count = 0;
    DeviceProfile tmp;
    for (uint8_t i = 0; i < MAX_DEVICES; i++) {
        if (loadDevice(i, tmp)) count++;
    }
    return count;
}

bool StorageController::listDevices(char names[][MAX_DEVICE_NAME_LEN],
                                     uint8_t& count) {
    count = 0;
    DeviceProfile tmp;
    for (uint8_t i = 0; i < MAX_DEVICES && count < MAX_DEVICES; i++) {
        if (loadDevice(i, tmp)) {
            strncpy(names[count], tmp.name, MAX_DEVICE_NAME_LEN);
            count++;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// IR codes
// ---------------------------------------------------------------------------
bool StorageController::saveIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                    const IRCode& code) {
    if (!_initialized) return false;
    String key = getIRCodeKey(deviceSlot, codeSlot);
    return _prefs.putBytes(key.c_str(), &code, sizeof(code)) > 0;
}

bool StorageController::loadIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                    IRCode& code) {
    if (!_initialized) return false;
    String key = getIRCodeKey(deviceSlot, codeSlot);
    return _prefs.getBytes(key.c_str(), &code, sizeof(code)) == sizeof(code);
}

bool StorageController::deleteIRCode(uint8_t deviceSlot, uint8_t codeSlot) {
    if (!_initialized) return false;
    return _prefs.remove(getIRCodeKey(deviceSlot, codeSlot).c_str());
}

bool StorageController::saveRawIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                       const uint16_t* data, uint16_t length,
                                       uint16_t freq) {
    if (!_initialized) return false;
    String path = "/" + getRawIRKey(deviceSlot, codeSlot) + ".bin";

    // Pack: [freq 2 bytes][length 2 bytes][data ...]
    size_t totalSize = 4 + length * 2;
    uint8_t* buf = new uint8_t[totalSize];
    memcpy(buf, &freq, 2);
    memcpy(buf + 2, &length, 2);
    memcpy(buf + 4, data, length * 2);

    bool ok = writeFile(path.c_str(), buf, totalSize);
    delete[] buf;
    return ok;
}

bool StorageController::loadRawIRCode(uint8_t deviceSlot, uint8_t codeSlot,
                                       uint16_t* data, uint16_t& length,
                                       uint16_t& freq) {
    if (!_initialized) return false;
    String path = "/" + getRawIRKey(deviceSlot, codeSlot) + ".bin";

    uint8_t buf[1024];
    size_t sz = sizeof(buf);
    if (!readFile(path.c_str(), buf, sz) || sz < 4) return false;

    memcpy(&freq, buf, 2);
    memcpy(&length, buf + 2, 2);
    memcpy(data, buf + 4, length * 2);
    return true;
}

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
bool StorageController::saveSetting(const char* key, int32_t value) {
    return _prefs.putInt(key, value) > 0;
}
bool StorageController::saveSetting(const char* key, const char* value) {
    return _prefs.putString(key, value) > 0;
}
bool StorageController::saveSetting(const char* key, bool value) {
    return _prefs.putBool(key, value);
}

int32_t StorageController::loadSettingInt(const char* key, int32_t defaultValue) {
    return _prefs.getInt(key, defaultValue);
}
String StorageController::loadSettingString(const char* key, const char* defaultValue) {
    return _prefs.getString(key, defaultValue);
}
bool StorageController::loadSettingBool(const char* key, bool defaultValue) {
    return _prefs.getBool(key, defaultValue);
}

bool StorageController::setActiveDevice(uint8_t slot) {
    return _prefs.putUChar("active_dev", slot) > 0;
}

uint8_t StorageController::getActiveDevice() {
    return _prefs.getUChar("active_dev", 0);
}

// ---------------------------------------------------------------------------
// BT paired devices
// ---------------------------------------------------------------------------
bool StorageController::saveBTDevice(const char* address, const char* name) {
    uint8_t count = getBTDeviceCount();
    String key = getBTDeviceKey(count);
    _prefs.putString((key + "_a").c_str(), address);
    _prefs.putString((key + "_n").c_str(), name);
    _prefs.putUChar("bt_count", count + 1);
    return true;
}

bool StorageController::loadBTDevice(uint8_t index, char* address, char* name) {
    if (index >= getBTDeviceCount()) return false;
    String key = getBTDeviceKey(index);
    String a = _prefs.getString((key + "_a").c_str(), "");
    String n = _prefs.getString((key + "_n").c_str(), "");
    if (a.isEmpty()) return false;
    strcpy(address, a.c_str());
    strcpy(name, n.c_str());
    return true;
}

bool StorageController::deleteBTDevice(const char* address) {
    // Simple — not implementing compaction
    return false;
}

uint8_t StorageController::getBTDeviceCount() {
    return _prefs.getUChar("bt_count", 0);
}

// ---------------------------------------------------------------------------
// Factory reset
// ---------------------------------------------------------------------------
bool StorageController::factoryReset() {
    _prefs.clear();
    SPIFFS.format();
    DEBUG_PRINTLN("[Storage] Factory reset complete");
    return true;
}

// ---------------------------------------------------------------------------
// Storage info
// ---------------------------------------------------------------------------
size_t StorageController::getTotalSpace() { return SPIFFS.totalBytes(); }
size_t StorageController::getUsedSpace()  { return SPIFFS.usedBytes(); }
size_t StorageController::getFreeSpace()  { return getTotalSpace() - getUsedSpace(); }

// ---------------------------------------------------------------------------
// Export / Import (stub)
// ---------------------------------------------------------------------------
bool StorageController::exportConfig(String& json) {
    json = "{}";
    return true;
}
bool StorageController::importConfig(const String& json) {
    return false;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
String StorageController::getDeviceKey(uint8_t slot) {
    return "dev" + String(slot);
}
String StorageController::getIRCodeKey(uint8_t deviceSlot, uint8_t codeSlot) {
    return "ir" + String(deviceSlot) + "_" + String(codeSlot);
}
String StorageController::getRawIRKey(uint8_t deviceSlot, uint8_t codeSlot) {
    return "raw" + String(deviceSlot) + "_" + String(codeSlot);
}
String StorageController::getBTDeviceKey(uint8_t index) {
    return "bt" + String(index);
}

bool StorageController::writeFile(const char* path, const uint8_t* data,
                                   size_t length) {
    File f = SPIFFS.open(path, FILE_WRITE);
    if (!f) return false;
    size_t written = f.write(data, length);
    f.close();
    return written == length;
}

bool StorageController::readFile(const char* path, uint8_t* data,
                                  size_t& length) {
    File f = SPIFFS.open(path, FILE_READ);
    if (!f) return false;
    length = f.read(data, length);
    f.close();
    return length > 0;
}

bool StorageController::deleteFile(const char* path) {
    return SPIFFS.remove(path);
}
