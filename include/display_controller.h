#ifndef DISPLAY_CONTROLLER_H
#define DISPLAY_CONTROLLER_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"
#include "config.h"

// =============================================================================
// Screen Views
// =============================================================================
enum class ScreenView : uint8_t {
    SPLASH = 0,
    HOME,
    REMOTE,
    WEATHER,
    STATUS,
    MESSAGE
};

// =============================================================================
// Display Controller Class
// Drives the Adafruit 3.52" 340x180 Quad-Color eInk via eInk Feather Friend
// =============================================================================
class DisplayController {
public:
    DisplayController();

    bool begin();

    // High-level screen drawing — each composes a full frame then refreshes
    void showSplash();
    void showHome(bool bleConnected, uint8_t batteryPercent);
    void showRemote(const char* deviceName, bool bleConnected);
    void showWeather(const char* json);
    void showStatus(const char* json);
    void showMessage(const char* title, const char* body);

    ScreenView getCurrentView() const { return _currentView; }

    // Force a full refresh of the current view
    void refresh();

    // Access the underlying display for advanced use
    ThinkInk_352_Quadcolor_AJHE5* getDisplay() { return _epd; }

private:
    ThinkInk_352_Quadcolor_AJHE5* _epd;
    ScreenView _currentView;
    bool _initialized;

    // Layout helpers
    void drawStatusBar(bool bleConnected, uint8_t batteryPercent);
    void drawCentered(int16_t y, const char* text, uint16_t color, uint8_t size);
};

// Global instance
extern DisplayController displayController;

#endif // DISPLAY_CONTROLLER_H
