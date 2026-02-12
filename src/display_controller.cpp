#include "display_controller.h"
#include <Adafruit_GFX.h>

// Global instance
DisplayController displayController;

DisplayController::DisplayController()
    : _epd(nullptr),
      _currentView(ScreenView::SPLASH),
      _initialized(false) {}

bool DisplayController::begin() {
    _epd = new ThinkInk_352_Quadcolor_AJHE5(
        EPD_DC, EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY);

    _epd->begin();
    _epd->setRotation(0);
    _epd->setTextWrap(false);

    _initialized = true;
    DEBUG_PRINTLN("[Display] eInk initialized (340x180 quad-color)");
    return true;
}

// ---------------------------------------------------------------------------
// Layout helpers
// ---------------------------------------------------------------------------
void DisplayController::drawCentered(int16_t y, const char* text,
                                      uint16_t color, uint8_t size) {
    _epd->setTextSize(size);
    _epd->setTextColor(color);
    int16_t x1, y1;
    uint16_t w, h;
    _epd->getTextBounds(text, 0, y, &x1, &y1, &w, &h);
    _epd->setCursor((SCREEN_WIDTH - w) / 2, y);
    _epd->print(text);
}

void DisplayController::drawStatusBar(bool bleConnected, uint8_t batteryPercent) {
    // Background bar
    _epd->fillRect(0, 0, SCREEN_WIDTH, 18, EPD_BLACK);

    // BLE indicator
    _epd->setTextSize(1);
    _epd->setTextColor(EPD_WHITE);
    _epd->setCursor(4, 5);
    _epd->print(bleConnected ? "BLE:OK" : "BLE:--");

    // Battery
    char buf[8];
    snprintf(buf, sizeof(buf), "%u%%", batteryPercent);
    int16_t x1, y1;
    uint16_t w, h;
    _epd->getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
    _epd->setCursor(SCREEN_WIDTH - w - 4, 5);
    _epd->print(buf);

    // Title
    _epd->setCursor(SCREEN_WIDTH / 2 - 30, 5);
    _epd->print("Babel Remote");
}

// ---------------------------------------------------------------------------
// High-level screen methods
// ---------------------------------------------------------------------------
void DisplayController::showSplash() {
    if (!_initialized) return;
    _currentView = ScreenView::SPLASH;

    _epd->clearBuffer();
    drawCentered(60, "Babel", EPD_BLACK, 4);
    drawCentered(110, "Remote", EPD_RED, 3);
    drawCentered(150, "v1.0", EPD_BLACK, 1);
    _epd->display();
}

void DisplayController::showHome(bool bleConnected, uint8_t batteryPercent) {
    if (!_initialized) return;
    _currentView = ScreenView::HOME;

    _epd->clearBuffer();
    drawStatusBar(bleConnected, batteryPercent);

    drawCentered(50, "Babel Remote", EPD_BLACK, 3);
    drawCentered(90, "Ready", EPD_BLACK, 2);
    drawCentered(120, "Press a button", EPD_BLACK, 1);
    drawCentered(140, "to begin", EPD_BLACK, 1);
    _epd->display();
}

void DisplayController::showRemote(const char* deviceName, bool bleConnected) {
    if (!_initialized) return;
    _currentView = ScreenView::REMOTE;

    _epd->clearBuffer();
    drawStatusBar(bleConnected, 100);

    drawCentered(40, deviceName, EPD_BLACK, 2);

    // Simple d-pad representation
    int16_t cx = SCREEN_WIDTH / 2;
    int16_t cy = 100;
    _epd->fillTriangle(cx, cy - 30, cx - 10, cy - 15, cx + 10, cy - 15, EPD_BLACK);  // up
    _epd->fillTriangle(cx, cy + 30, cx - 10, cy + 15, cx + 10, cy + 15, EPD_BLACK);  // down
    _epd->fillTriangle(cx - 30, cy, cx - 15, cy - 10, cx - 15, cy + 10, EPD_BLACK);  // left
    _epd->fillTriangle(cx + 30, cy, cx + 15, cy - 10, cx + 15, cy + 10, EPD_BLACK);  // right
    _epd->fillCircle(cx, cy, 8, EPD_RED);  // select

    drawCentered(160, "VOL+/-  CH+/-  MUTE", EPD_BLACK, 1);
    _epd->display();
}

void DisplayController::showWeather(const char* json) {
    if (!_initialized) return;
    _currentView = ScreenView::WEATHER;

    _epd->clearBuffer();
    drawStatusBar(true, 100);

    drawCentered(40, "Weather", EPD_BLACK, 2);
    // Display raw JSON for now — will parse later
    _epd->setTextSize(1);
    _epd->setTextColor(EPD_BLACK);
    _epd->setCursor(4, 70);
    _epd->setTextWrap(true);
    _epd->print(json);
    _epd->setTextWrap(false);
    _epd->display();
}

void DisplayController::showStatus(const char* json) {
    if (!_initialized) return;
    _currentView = ScreenView::STATUS;

    _epd->clearBuffer();
    drawStatusBar(true, 100);

    drawCentered(40, "Status", EPD_BLACK, 2);
    _epd->setTextSize(1);
    _epd->setTextColor(EPD_BLACK);
    _epd->setCursor(4, 70);
    _epd->setTextWrap(true);
    _epd->print(json);
    _epd->setTextWrap(false);
    _epd->display();
}

void DisplayController::showMessage(const char* title, const char* body) {
    if (!_initialized) return;
    _currentView = ScreenView::MESSAGE;

    _epd->clearBuffer();

    drawCentered(30, title, EPD_RED, 2);

    _epd->setTextSize(1);
    _epd->setTextColor(EPD_BLACK);
    _epd->setCursor(10, 70);
    _epd->setTextWrap(true);
    _epd->print(body);
    _epd->setTextWrap(false);
    _epd->display();
}

void DisplayController::refresh() {
    if (!_initialized) return;
    _epd->display();
}
