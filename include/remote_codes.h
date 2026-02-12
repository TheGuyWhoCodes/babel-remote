#ifndef REMOTE_CODES_H
#define REMOTE_CODES_H

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include "config.h"

// =============================================================================
// IR Protocol Types
// =============================================================================
enum class IRProtocol : uint8_t {
    UNKNOWN = 0,
    NEC,
    SONY,
    RC5,
    RC6,
    SAMSUNG,
    LG,
    PANASONIC,
    JVC,
    SHARP,
    DENON,
    RAW         // Raw timing data
};

// =============================================================================
// IR Code Structure
// =============================================================================
struct IRCode {
    char name[24];              // Human readable name
    IRProtocol protocol;        // Protocol type
    uint64_t code;              // Encoded command
    uint16_t bits;              // Number of bits
    uint16_t address;           // Device address (for protocols that use it)

    // For RAW codes
    uint16_t* rawData;          // Pointer to raw timing data
    uint16_t rawLength;         // Length of raw data
    uint16_t frequency;         // Carrier frequency (typically 38kHz)
};

// =============================================================================
// Device Type
// =============================================================================
enum class DeviceType : uint8_t {
    TV = 0,
    SOUNDBAR,
    RECEIVER,
    STREAMING_BOX,
    CABLE_BOX,
    DVD_PLAYER,
    AC_UNIT,
    FAN,
    LIGHTS,
    PROJECTOR,
    CUSTOM
};

// =============================================================================
// Device Profile
// =============================================================================
struct DeviceProfile {
    char name[MAX_DEVICE_NAME_LEN];
    DeviceType type;
    bool useBluetooth;          // For Google TV / Android TV devices
    char btAddress[18];         // Bluetooth MAC address "XX:XX:XX:XX:XX:XX"

    // Common IR codes indices into the code storage
    int16_t powerCode;
    int16_t volUpCode;
    int16_t volDownCode;
    int16_t muteCode;
    int16_t inputCode;
    int16_t upCode;
    int16_t downCode;
    int16_t leftCode;
    int16_t rightCode;
    int16_t selectCode;
    int16_t backCode;
    int16_t homeCode;
    int16_t menuCode;
};

// =============================================================================
// Common IR Code Database (built-in codes)
// These are well-known manufacturer codes that can be used as defaults
// =============================================================================
namespace IRCodes {

    // Samsung TV
    constexpr uint64_t SAMSUNG_POWER     = 0xE0E040BF;
    constexpr uint64_t SAMSUNG_VOL_UP    = 0xE0E0E01F;
    constexpr uint64_t SAMSUNG_VOL_DOWN  = 0xE0E0D02F;
    constexpr uint64_t SAMSUNG_MUTE      = 0xE0E0F00F;
    constexpr uint64_t SAMSUNG_CH_UP     = 0xE0E048B7;
    constexpr uint64_t SAMSUNG_CH_DOWN   = 0xE0E008F7;
    constexpr uint64_t SAMSUNG_INPUT     = 0xE0E0807F;
    constexpr uint64_t SAMSUNG_UP        = 0xE0E006F9;
    constexpr uint64_t SAMSUNG_DOWN      = 0xE0E08679;
    constexpr uint64_t SAMSUNG_LEFT      = 0xE0E0A659;
    constexpr uint64_t SAMSUNG_RIGHT     = 0xE0E046B9;
    constexpr uint64_t SAMSUNG_SELECT    = 0xE0E016E9;
    constexpr uint64_t SAMSUNG_BACK      = 0xE0E01AE5;
    constexpr uint64_t SAMSUNG_HOME      = 0xE0E09E61;

    // LG TV
    constexpr uint64_t LG_POWER          = 0x20DF10EF;
    constexpr uint64_t LG_VOL_UP         = 0x20DF40BF;
    constexpr uint64_t LG_VOL_DOWN       = 0x20DFC03F;
    constexpr uint64_t LG_MUTE           = 0x20DF906F;
    constexpr uint64_t LG_CH_UP          = 0x20DF00FF;
    constexpr uint64_t LG_CH_DOWN        = 0x20DF807F;
    constexpr uint64_t LG_INPUT          = 0x20DFD02F;
    constexpr uint64_t LG_UP             = 0x20DF02FD;
    constexpr uint64_t LG_DOWN           = 0x20DF827D;
    constexpr uint64_t LG_LEFT           = 0x20DFE01F;
    constexpr uint64_t LG_RIGHT          = 0x20DF609F;
    constexpr uint64_t LG_SELECT         = 0x20DF22DD;
    constexpr uint64_t LG_BACK           = 0x20DF14EB;
    constexpr uint64_t LG_HOME           = 0x20DF3EC1;

    // Sony TV (12-bit commands)
    constexpr uint64_t SONY_POWER        = 0xA90;
    constexpr uint64_t SONY_VOL_UP       = 0x490;
    constexpr uint64_t SONY_VOL_DOWN     = 0xC90;
    constexpr uint64_t SONY_MUTE         = 0x290;
    constexpr uint64_t SONY_CH_UP        = 0x090;
    constexpr uint64_t SONY_CH_DOWN      = 0x890;
    constexpr uint64_t SONY_INPUT        = 0xA50;
    constexpr uint64_t SONY_UP           = 0x2F0;
    constexpr uint64_t SONY_DOWN         = 0xAF0;
    constexpr uint64_t SONY_LEFT         = 0x2D0;
    constexpr uint64_t SONY_RIGHT        = 0xCD0;
    constexpr uint64_t SONY_SELECT       = 0xA70;

    // Vizio TV
    constexpr uint64_t VIZIO_POWER       = 0x20DF10EF;
    constexpr uint64_t VIZIO_VOL_UP      = 0x20DF40BF;
    constexpr uint64_t VIZIO_VOL_DOWN    = 0x20DFC03F;
    constexpr uint64_t VIZIO_MUTE        = 0x20DF906F;

    // Common soundbar codes (varies by brand)
    constexpr uint64_t GENERIC_SOUNDBAR_POWER    = 0x00FF00FF;
    constexpr uint64_t GENERIC_SOUNDBAR_VOL_UP   = 0x00FF807F;
    constexpr uint64_t GENERIC_SOUNDBAR_VOL_DOWN = 0x00FF40BF;
    constexpr uint64_t GENERIC_SOUNDBAR_MUTE     = 0x00FFC03F;

} // namespace IRCodes

// =============================================================================
// Button Action Types
// =============================================================================
enum class ButtonAction : uint8_t {
    NONE = 0,
    POWER,
    VOL_UP,
    VOL_DOWN,
    MUTE,
    CH_UP,
    CH_DOWN,
    UP,
    DOWN,
    LEFT,
    RIGHT,
    SELECT,
    BACK,
    HOME,
    MENU,
    INPUT_SOURCE,
    PLAY_PAUSE,
    STOP,
    REWIND,
    FAST_FORWARD,
    ASSISTANT,
    BASE_STATION,
    NUM_0,
    NUM_1,
    NUM_2,
    NUM_3,
    NUM_4,
    NUM_5,
    NUM_6,
    NUM_7,
    NUM_8,
    NUM_9,
    CUSTOM
};

#endif // REMOTE_CODES_H
