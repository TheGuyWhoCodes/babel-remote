#ifndef STORAGE_CONTROLLER_H
#define STORAGE_CONTROLLER_H

#include <Arduino.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include "config.h"
#include "remote_codes.h"

// =============================================================================
// Storage Controller Class
// Handles persistent storage using NVS and SPIFFS
// =============================================================================
class StorageController {
public:
    StorageController();
    ~StorageController();

    // Initialize storage
    bool begin();
    void end();

    // Device profile management
    bool saveDevice(uint8_t slot, const DeviceProfile& device);
    bool loadDevice(uint8_t slot, DeviceProfile& device);
    bool deleteDevice(uint8_t slot);
    uint8_t getDeviceCount();
    bool listDevices(char names[][MAX_DEVICE_NAME_LEN], uint8_t& count);

    // IR code storage
    bool saveIRCode(uint8_t deviceSlot, uint8_t codeSlot, const IRCode& code);
    bool loadIRCode(uint8_t deviceSlot, uint8_t codeSlot, IRCode& code);
    bool deleteIRCode(uint8_t deviceSlot, uint8_t codeSlot);

    // Raw IR code storage (for learned codes)
    bool saveRawIRCode(uint8_t deviceSlot, uint8_t codeSlot, const uint16_t* data, uint16_t length, uint16_t freq);
    bool loadRawIRCode(uint8_t deviceSlot, uint8_t codeSlot, uint16_t* data, uint16_t& length, uint16_t& freq);

    // Settings
    bool saveSetting(const char* key, int32_t value);
    bool saveSetting(const char* key, const char* value);
    bool saveSetting(const char* key, bool value);
    int32_t loadSettingInt(const char* key, int32_t defaultValue = 0);
    String loadSettingString(const char* key, const char* defaultValue = "");
    bool loadSettingBool(const char* key, bool defaultValue = false);

    // Active device tracking
    bool setActiveDevice(uint8_t slot);
    uint8_t getActiveDevice();

    // Paired Bluetooth devices
    bool saveBTDevice(const char* address, const char* name);
    bool loadBTDevice(uint8_t index, char* address, char* name);
    bool deleteBTDevice(const char* address);
    uint8_t getBTDeviceCount();

    // Factory reset
    bool factoryReset();

    // Storage info
    size_t getTotalSpace();
    size_t getUsedSpace();
    size_t getFreeSpace();

    // Export/Import (JSON format)
    bool exportConfig(String& json);
    bool importConfig(const String& json);

private:
    Preferences _prefs;
    bool _initialized;

    // Helper methods
    String getDeviceKey(uint8_t slot);
    String getIRCodeKey(uint8_t deviceSlot, uint8_t codeSlot);
    String getRawIRKey(uint8_t deviceSlot, uint8_t codeSlot);
    String getBTDeviceKey(uint8_t index);

    bool writeFile(const char* path, const uint8_t* data, size_t length);
    bool readFile(const char* path, uint8_t* data, size_t& length);
    bool deleteFile(const char* path);
};

// Global instance
extern StorageController storage;

#endif // STORAGE_CONTROLLER_H
