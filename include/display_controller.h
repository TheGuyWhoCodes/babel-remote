#ifndef DISPLAY_CONTROLLER_H
#define DISPLAY_CONTROLLER_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "remote_codes.h"

// =============================================================================
// Screen Types / Views
// =============================================================================
enum class ScreenView : uint8_t {
    SPLASH = 0,
    HOME,
    DEVICE_SELECT,
    REMOTE_CONTROL,
    SETTINGS,
    DEVICE_SETUP,
    IR_LEARN,
    BLE_PAIR,
    ABOUT,
    ERROR_SCREEN
};

// =============================================================================
// Menu Item Structure
// =============================================================================
struct MenuItem {
    const char* label;
    uint16_t icon;      // Icon identifier or 0 for none
    void* userData;     // Optional data pointer
};

// =============================================================================
// Display Controller Class
// Handles all TFT screen rendering and UI
// =============================================================================
class DisplayController {
public:
    DisplayController();
    ~DisplayController();

    // Initialize display
    bool begin();

    // Screen management
    void setView(ScreenView view);
    ScreenView getCurrentView() const { return _currentView; }
    void refresh();
    void clear();

    // Status bar (always visible at top)
    void updateStatusBar();
    void setBluetoothStatus(bool connected);
    void setBatteryLevel(uint8_t percent);
    void setWiFiStatus(bool connected);

    // View-specific rendering
    void showSplashScreen();
    void showHomeScreen();
    void showDeviceSelect(const char** devices, uint8_t count, uint8_t selected);
    void showRemoteControl(const char* deviceName, DeviceType type);
    void showSettings();
    void showIRLearnMode(const char* instruction, bool waiting);
    void showBLEPairMode(const char* deviceName, bool paired);
    void showError(const char* title, const char* message);

    // Menu navigation
    void showMenu(const MenuItem* items, uint8_t count, uint8_t selected);
    void highlightMenuItem(uint8_t index);

    // Remote control UI feedback
    void showButtonPress(ButtonAction action);
    void showIRSending();
    void showBLESending();

    // Text rendering
    void drawText(int16_t x, int16_t y, const char* text, uint16_t color = COLOR_TEXT, uint8_t size = 2);
    void drawCenteredText(int16_t y, const char* text, uint16_t color = COLOR_TEXT, uint8_t size = 2);

    // Primitives
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t color);
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t color);

    // Icon drawing
    void drawPowerIcon(int16_t x, int16_t y, uint16_t color);
    void drawVolumeIcon(int16_t x, int16_t y, uint16_t color, bool muted = false);
    void drawArrowIcon(int16_t x, int16_t y, uint16_t color, uint8_t direction); // 0=up, 1=down, 2=left, 3=right
    void drawBluetoothIcon(int16_t x, int16_t y, uint16_t color);
    void drawBatteryIcon(int16_t x, int16_t y, uint8_t percent);
    void drawHomeIcon(int16_t x, int16_t y, uint16_t color);
    void drawBackIcon(int16_t x, int16_t y, uint16_t color);

    // Brightness control
    void setBrightness(uint8_t level);
    uint8_t getBrightness() const { return _brightness; }

    // Sleep/wake
    void sleep();
    void wake();
    bool isSleeping() const { return _sleeping; }

    // Animation support
    void startLoadingAnimation();
    void stopLoadingAnimation();
    void updateLoadingAnimation();

    // Direct access for advanced use
    TFT_eSPI* getTFT() { return _tft; }

private:
    TFT_eSPI* _tft;
    TFT_eSprite* _sprite;   // For double-buffering / smooth updates

    ScreenView _currentView;
    ScreenView _previousView;

    bool _initialized;
    bool _sleeping;
    bool _needsRefresh;
    uint8_t _brightness;

    // Status bar state
    bool _btConnected;
    bool _wifiConnected;
    uint8_t _batteryPercent;

    // Menu state
    uint8_t _menuSelectedIndex;
    uint8_t _menuScrollOffset;

    // Animation state
    bool _loadingActive;
    uint8_t _loadingFrame;
    uint32_t _lastLoadingUpdate;

    // Layout constants
    static const int16_t STATUS_BAR_HEIGHT = 24;
    static const int16_t MENU_ITEM_HEIGHT = 40;
    static const int16_t PADDING = 8;

    // Internal drawing helpers
    void drawStatusBar();
    void drawDPad(int16_t centerX, int16_t centerY, int16_t size);
    void drawVolumeControls(int16_t x, int16_t y);
    void drawMediaControls(int16_t x, int16_t y);
};

// Global instance
extern DisplayController display;

#endif // DISPLAY_CONTROLLER_H
