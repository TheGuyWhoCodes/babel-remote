#include "display_controller.h"

// Global instance
DisplayController display;

DisplayController::DisplayController()
    : _tft(nullptr)
    , _sprite(nullptr)
    , _currentView(ScreenView::SPLASH)
    , _previousView(ScreenView::SPLASH)
    , _initialized(false)
    , _sleeping(false)
    , _needsRefresh(true)
    , _brightness(255)
    , _btConnected(false)
    , _wifiConnected(false)
    , _batteryPercent(100)
    , _menuSelectedIndex(0)
    , _menuScrollOffset(0)
    , _loadingActive(false)
    , _loadingFrame(0)
    , _lastLoadingUpdate(0)
{
}

DisplayController::~DisplayController() {
    if (_sprite) delete _sprite;
    if (_tft) delete _tft;
}

bool DisplayController::begin() {
    if (_initialized) return true;

    _tft = new TFT_eSPI();
    _tft->init();
    _tft->setRotation(SCREEN_ROTATION);
    _tft->fillScreen(COLOR_BACKGROUND);

    // Create sprite for smooth updates (optional, uses more RAM)
    // _sprite = new TFT_eSprite(_tft);
    // _sprite->createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);

    _initialized = true;
    DEBUG_PRINTLN("Display initialized");

    showSplashScreen();
    return true;
}

void DisplayController::setView(ScreenView view) {
    _previousView = _currentView;
    _currentView = view;
    _needsRefresh = true;
    refresh();
}

void DisplayController::refresh() {
    if (!_initialized || _sleeping) return;

    _tft->fillScreen(COLOR_BACKGROUND);
    drawStatusBar();

    switch (_currentView) {
        case ScreenView::SPLASH:
            showSplashScreen();
            break;
        case ScreenView::HOME:
            showHomeScreen();
            break;
        case ScreenView::REMOTE_CONTROL:
            // Caller should use showRemoteControl() with params
            break;
        case ScreenView::SETTINGS:
            showSettings();
            break;
        case ScreenView::IR_LEARN:
            showIRLearnMode("Point remote at sensor", true);
            break;
        case ScreenView::BLE_PAIR:
            showBLEPairMode("Searching...", false);
            break;
        default:
            break;
    }

    _needsRefresh = false;
}

void DisplayController::clear() {
    if (_initialized) {
        _tft->fillScreen(COLOR_BACKGROUND);
    }
}

void DisplayController::drawStatusBar() {
    // Background
    _tft->fillRect(0, 0, SCREEN_WIDTH, STATUS_BAR_HEIGHT, TFT_DARKGREY);

    // Bluetooth icon
    if (_btConnected) {
        drawBluetoothIcon(PADDING, 4, COLOR_HIGHLIGHT);
    } else {
        drawBluetoothIcon(PADDING, 4, TFT_DARKGREY);
    }

    // Battery icon on right
    drawBatteryIcon(SCREEN_WIDTH - 30, 4, _batteryPercent);

    // Time or title in center (optional)
    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("REMOTE", SCREEN_WIDTH / 2, 6);
}

void DisplayController::updateStatusBar() {
    drawStatusBar();
}

void DisplayController::setBluetoothStatus(bool connected) {
    _btConnected = connected;
    if (_initialized && !_sleeping) {
        drawStatusBar();
    }
}

void DisplayController::setBatteryLevel(uint8_t percent) {
    _batteryPercent = percent;
    if (_initialized && !_sleeping) {
        drawStatusBar();
    }
}

void DisplayController::setWiFiStatus(bool connected) {
    _wifiConnected = connected;
}

void DisplayController::showSplashScreen() {
    if (!_initialized) return;

    _tft->fillScreen(COLOR_BACKGROUND);

    // Title
    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(3);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("BABEL", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 30);

    _tft->setTextSize(2);
    _tft->drawString("REMOTE", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 10);

    // Version
    _tft->setTextSize(1);
    _tft->setTextColor(TFT_DARKGREY);
    _tft->drawString("v1.0.0", SCREEN_WIDTH / 2, SCREEN_HEIGHT - 20);
}

void DisplayController::showHomeScreen() {
    if (!_initialized) return;

    int16_t y = STATUS_BAR_HEIGHT + PADDING * 2;

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Select Device", SCREEN_WIDTH / 2, y);

    // Menu options
    y += 40;

    const char* menuItems[] = {
        "Living Room TV",
        "Soundbar",
        "Add Device",
        "Settings"
    };

    for (int i = 0; i < 4; i++) {
        uint16_t bgColor = (i == _menuSelectedIndex) ? COLOR_HIGHLIGHT : TFT_DARKGREY;
        uint16_t textColor = (i == _menuSelectedIndex) ? TFT_BLACK : COLOR_TEXT;

        _tft->fillRoundRect(PADDING, y, SCREEN_WIDTH - PADDING * 2, MENU_ITEM_HEIGHT - 4, 8, bgColor);
        _tft->setTextColor(textColor);
        _tft->setTextDatum(ML_DATUM);
        _tft->drawString(menuItems[i], PADDING * 2, y + MENU_ITEM_HEIGHT / 2 - 2);

        y += MENU_ITEM_HEIGHT;
    }
}

void DisplayController::showDeviceSelect(const char** devices, uint8_t count, uint8_t selected) {
    if (!_initialized) return;

    int16_t y = STATUS_BAR_HEIGHT + PADDING;

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Devices", SCREEN_WIDTH / 2, y);

    y += 30;

    for (uint8_t i = 0; i < count && i < 6; i++) {
        uint16_t bgColor = (i == selected) ? COLOR_HIGHLIGHT : TFT_DARKGREY;
        uint16_t textColor = (i == selected) ? TFT_BLACK : COLOR_TEXT;

        _tft->fillRoundRect(PADDING, y, SCREEN_WIDTH - PADDING * 2, MENU_ITEM_HEIGHT - 4, 8, bgColor);
        _tft->setTextColor(textColor);
        _tft->setTextDatum(ML_DATUM);
        _tft->drawString(devices[i], PADDING * 2, y + MENU_ITEM_HEIGHT / 2 - 2);

        y += MENU_ITEM_HEIGHT;
    }
}

void DisplayController::showRemoteControl(const char* deviceName, DeviceType type) {
    if (!_initialized) return;

    // Device name header
    _tft->setTextColor(COLOR_ACCENT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(deviceName, SCREEN_WIDTH / 2, STATUS_BAR_HEIGHT + PADDING);

    int16_t centerX = SCREEN_WIDTH / 2;
    int16_t centerY = SCREEN_HEIGHT / 2;

    // Draw D-pad
    drawDPad(centerX, centerY, 50);

    // Power button (top right)
    drawPowerIcon(SCREEN_WIDTH - 40, STATUS_BAR_HEIGHT + 40, COLOR_ERROR);

    // Volume controls (left side)
    drawVolumeControls(20, centerY);

    // Home and Back buttons (bottom)
    drawHomeIcon(centerX - 40, SCREEN_HEIGHT - 50, COLOR_TEXT);
    drawBackIcon(centerX + 40, SCREEN_HEIGHT - 50, COLOR_TEXT);
}

void DisplayController::showSettings() {
    if (!_initialized) return;

    int16_t y = STATUS_BAR_HEIGHT + PADDING;

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Settings", SCREEN_WIDTH / 2, y);

    y += 40;

    const char* settingsItems[] = {
        "Brightness",
        "IR Learn Mode",
        "Pair Bluetooth",
        "About",
        "Factory Reset"
    };

    for (int i = 0; i < 5; i++) {
        uint16_t bgColor = (i == _menuSelectedIndex) ? COLOR_HIGHLIGHT : TFT_DARKGREY;
        uint16_t textColor = (i == _menuSelectedIndex) ? TFT_BLACK : COLOR_TEXT;

        _tft->fillRoundRect(PADDING, y, SCREEN_WIDTH - PADDING * 2, MENU_ITEM_HEIGHT - 4, 8, bgColor);
        _tft->setTextColor(textColor);
        _tft->setTextDatum(ML_DATUM);
        _tft->drawString(settingsItems[i], PADDING * 2, y + MENU_ITEM_HEIGHT / 2 - 2);

        y += MENU_ITEM_HEIGHT;
    }
}

void DisplayController::showIRLearnMode(const char* instruction, bool waiting) {
    if (!_initialized) return;

    int16_t y = SCREEN_HEIGHT / 2 - 40;

    _tft->setTextColor(COLOR_ACCENT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("IR Learn Mode", SCREEN_WIDTH / 2, STATUS_BAR_HEIGHT + PADDING);

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(1);
    _tft->drawString(instruction, SCREEN_WIDTH / 2, y);

    if (waiting) {
        // Animated waiting indicator
        _tft->fillCircle(SCREEN_WIDTH / 2, y + 50, 20, COLOR_WARNING);
        _tft->setTextColor(TFT_BLACK);
        _tft->drawString("IR", SCREEN_WIDTH / 2, y + 48);
    }

    _tft->setTextColor(TFT_DARKGREY);
    _tft->drawString("Press BACK to cancel", SCREEN_WIDTH / 2, SCREEN_HEIGHT - 30);
}

void DisplayController::showBLEPairMode(const char* deviceName, bool paired) {
    if (!_initialized) return;

    _tft->setTextColor(COLOR_ACCENT);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Bluetooth Pairing", SCREEN_WIDTH / 2, STATUS_BAR_HEIGHT + PADDING);

    int16_t y = SCREEN_HEIGHT / 2 - 20;

    drawBluetoothIcon(SCREEN_WIDTH / 2 - 15, y - 40, paired ? COLOR_HIGHLIGHT : COLOR_ACCENT);

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(1);
    _tft->drawString(deviceName, SCREEN_WIDTH / 2, y + 20);

    if (paired) {
        _tft->setTextColor(COLOR_HIGHLIGHT);
        _tft->drawString("Connected!", SCREEN_WIDTH / 2, y + 50);
    } else {
        _tft->setTextColor(TFT_DARKGREY);
        _tft->drawString("Searching for devices...", SCREEN_WIDTH / 2, y + 50);
    }
}

void DisplayController::showError(const char* title, const char* message) {
    if (!_initialized) return;

    _tft->fillScreen(COLOR_BACKGROUND);

    _tft->setTextColor(COLOR_ERROR);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(title, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 30);

    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextSize(1);
    _tft->drawString(message, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 10);
}

void DisplayController::showMenu(const MenuItem* items, uint8_t count, uint8_t selected) {
    if (!_initialized) return;

    int16_t y = STATUS_BAR_HEIGHT + PADDING;

    for (uint8_t i = 0; i < count && i < 6; i++) {
        uint16_t bgColor = (i == selected) ? COLOR_HIGHLIGHT : TFT_DARKGREY;
        uint16_t textColor = (i == selected) ? TFT_BLACK : COLOR_TEXT;

        _tft->fillRoundRect(PADDING, y, SCREEN_WIDTH - PADDING * 2, MENU_ITEM_HEIGHT - 4, 8, bgColor);
        _tft->setTextColor(textColor);
        _tft->setTextDatum(ML_DATUM);
        _tft->drawString(items[i].label, PADDING * 2, y + MENU_ITEM_HEIGHT / 2 - 2);

        y += MENU_ITEM_HEIGHT;
    }
}

void DisplayController::highlightMenuItem(uint8_t index) {
    _menuSelectedIndex = index;
    // Partial refresh would be more efficient here
    refresh();
}

void DisplayController::showButtonPress(ButtonAction action) {
    // Visual feedback for button press
    // Flash the corresponding area on screen
}

void DisplayController::showIRSending() {
    // Brief flash to indicate IR transmission
    _tft->fillCircle(SCREEN_WIDTH - 20, 10, 5, COLOR_WARNING);
}

void DisplayController::showBLESending() {
    // Brief flash to indicate BLE transmission
    _tft->fillCircle(20, 10, 5, COLOR_ACCENT);
}

void DisplayController::drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t size) {
    if (!_initialized) return;
    _tft->setTextColor(color);
    _tft->setTextSize(size);
    _tft->setTextDatum(TL_DATUM);
    _tft->drawString(text, x, y);
}

void DisplayController::drawCenteredText(int16_t y, const char* text, uint16_t color, uint8_t size) {
    if (!_initialized) return;
    _tft->setTextColor(color);
    _tft->setTextSize(size);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(text, SCREEN_WIDTH / 2, y);
}

void DisplayController::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (_initialized) _tft->drawRect(x, y, w, h, color);
}

void DisplayController::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (_initialized) _tft->fillRect(x, y, w, h, color);
}

void DisplayController::drawCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    if (_initialized) _tft->drawCircle(x, y, r, color);
}

void DisplayController::fillCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    if (_initialized) _tft->fillCircle(x, y, r, color);
}

void DisplayController::drawDPad(int16_t centerX, int16_t centerY, int16_t size) {
    // Center button
    _tft->fillCircle(centerX, centerY, size / 3, COLOR_HIGHLIGHT);

    // Direction indicators
    int16_t offset = size;

    // Up
    _tft->fillTriangle(
        centerX, centerY - offset - 15,
        centerX - 15, centerY - offset + 10,
        centerX + 15, centerY - offset + 10,
        COLOR_TEXT
    );

    // Down
    _tft->fillTriangle(
        centerX, centerY + offset + 15,
        centerX - 15, centerY + offset - 10,
        centerX + 15, centerY + offset - 10,
        COLOR_TEXT
    );

    // Left
    _tft->fillTriangle(
        centerX - offset - 15, centerY,
        centerX - offset + 10, centerY - 15,
        centerX - offset + 10, centerY + 15,
        COLOR_TEXT
    );

    // Right
    _tft->fillTriangle(
        centerX + offset + 15, centerY,
        centerX + offset - 10, centerY - 15,
        centerX + offset - 10, centerY + 15,
        COLOR_TEXT
    );
}

void DisplayController::drawVolumeControls(int16_t x, int16_t y) {
    // Volume up
    _tft->fillRoundRect(x, y - 50, 30, 40, 5, TFT_DARKGREY);
    _tft->setTextColor(COLOR_TEXT);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("+", x + 15, y - 30);

    // Volume down
    _tft->fillRoundRect(x, y + 10, 30, 40, 5, TFT_DARKGREY);
    _tft->drawString("-", x + 15, y + 30);
}

void DisplayController::drawMediaControls(int16_t x, int16_t y) {
    // Play/Pause
    _tft->fillTriangle(x, y - 10, x, y + 10, x + 15, y, COLOR_TEXT);
    _tft->fillRect(x + 20, y - 10, 5, 20, COLOR_TEXT);
    _tft->fillRect(x + 28, y - 10, 5, 20, COLOR_TEXT);
}

void DisplayController::drawPowerIcon(int16_t x, int16_t y, uint16_t color) {
    _tft->drawCircle(x, y, 12, color);
    _tft->drawLine(x, y - 15, x, y - 5, color);
}

void DisplayController::drawVolumeIcon(int16_t x, int16_t y, uint16_t color, bool muted) {
    // Speaker shape
    _tft->fillRect(x, y - 5, 8, 10, color);
    _tft->fillTriangle(x + 8, y - 5, x + 8, y + 5, x + 15, y - 10, color);
    _tft->fillTriangle(x + 8, y - 5, x + 8, y + 5, x + 15, y + 10, color);

    if (muted) {
        _tft->drawLine(x - 5, y - 10, x + 20, y + 10, COLOR_ERROR);
    }
}

void DisplayController::drawArrowIcon(int16_t x, int16_t y, uint16_t color, uint8_t direction) {
    switch (direction) {
        case 0: // Up
            _tft->fillTriangle(x, y - 10, x - 8, y + 5, x + 8, y + 5, color);
            break;
        case 1: // Down
            _tft->fillTriangle(x, y + 10, x - 8, y - 5, x + 8, y - 5, color);
            break;
        case 2: // Left
            _tft->fillTriangle(x - 10, y, x + 5, y - 8, x + 5, y + 8, color);
            break;
        case 3: // Right
            _tft->fillTriangle(x + 10, y, x - 5, y - 8, x - 5, y + 8, color);
            break;
    }
}

void DisplayController::drawBluetoothIcon(int16_t x, int16_t y, uint16_t color) {
    _tft->drawLine(x + 8, y, x + 8, y + 16, color);
    _tft->drawLine(x + 8, y, x + 14, y + 5, color);
    _tft->drawLine(x + 14, y + 5, x + 2, y + 11, color);
    _tft->drawLine(x + 2, y + 5, x + 14, y + 11, color);
    _tft->drawLine(x + 14, y + 11, x + 8, y + 16, color);
}

void DisplayController::drawBatteryIcon(int16_t x, int16_t y, uint8_t percent) {
    // Battery outline
    _tft->drawRect(x, y, 24, 12, COLOR_TEXT);
    _tft->fillRect(x + 24, y + 3, 3, 6, COLOR_TEXT);

    // Fill based on percentage
    uint16_t fillColor = COLOR_HIGHLIGHT;
    if (percent < 20) fillColor = COLOR_ERROR;
    else if (percent < 50) fillColor = COLOR_WARNING;

    int16_t fillWidth = (percent * 20) / 100;
    _tft->fillRect(x + 2, y + 2, fillWidth, 8, fillColor);
}

void DisplayController::drawHomeIcon(int16_t x, int16_t y, uint16_t color) {
    // House shape
    _tft->fillTriangle(x, y, x - 15, y + 12, x + 15, y + 12, color);
    _tft->fillRect(x - 10, y + 12, 20, 15, color);
    _tft->fillRect(x - 4, y + 18, 8, 9, COLOR_BACKGROUND); // Door
}

void DisplayController::drawBackIcon(int16_t x, int16_t y, uint16_t color) {
    // Back arrow
    _tft->fillTriangle(x - 10, y, x + 5, y - 10, x + 5, y + 10, color);
    _tft->fillRect(x + 5, y - 5, 10, 10, color);
}

void DisplayController::setBrightness(uint8_t level) {
    _brightness = level;
    // TFT_eSPI doesn't directly support brightness
    // Would need PWM on backlight pin
}

void DisplayController::sleep() {
    if (!_initialized || _sleeping) return;

    _tft->writecommand(0x10);  // Sleep mode command for most displays
    _sleeping = true;
}

void DisplayController::wake() {
    if (!_initialized || !_sleeping) return;

    _tft->writecommand(0x11);  // Wake command
    delay(120);
    _sleeping = false;
    refresh();
}

void DisplayController::startLoadingAnimation() {
    _loadingActive = true;
    _loadingFrame = 0;
    _lastLoadingUpdate = millis();
}

void DisplayController::stopLoadingAnimation() {
    _loadingActive = false;
}

void DisplayController::updateLoadingAnimation() {
    if (!_loadingActive) return;

    uint32_t now = millis();
    if (now - _lastLoadingUpdate < 100) return;

    _lastLoadingUpdate = now;
    _loadingFrame = (_loadingFrame + 1) % 8;

    // Draw spinning indicator
    int16_t cx = SCREEN_WIDTH / 2;
    int16_t cy = SCREEN_HEIGHT / 2;

    for (int i = 0; i < 8; i++) {
        float angle = (i * 45.0 - 90.0) * 3.14159 / 180.0;
        int16_t x = cx + cos(angle) * 20;
        int16_t y = cy + sin(angle) * 20;

        uint16_t color = (i == _loadingFrame) ? COLOR_HIGHLIGHT : TFT_DARKGREY;
        _tft->fillCircle(x, y, 4, color);
    }
}
