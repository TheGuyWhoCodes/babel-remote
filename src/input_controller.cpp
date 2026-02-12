#include "input_controller.h"

// Global instance
InputController inputController;

InputController::InputController()
    : _callback(nullptr),
      _lastPressed(ButtonAction::NONE),
      _initialized(false) {
    memset(_buttons, 0, sizeof(_buttons));
    memset(&_eventQueue, 0, sizeof(_eventQueue));
}

bool InputController::begin() {
    // Configure row pins as outputs, default HIGH (inactive)
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        pinMode(ROW_PINS[r], OUTPUT);
        digitalWrite(ROW_PINS[r], HIGH);
    }

    // Configure column pins as inputs with pullup
    // Note: GPIO 36 is input-only and has no internal pullup — needs external
    for (uint8_t c = 0; c < MATRIX_COLS; c++) {
        if (COL_PINS[c] == 36) {
            pinMode(COL_PINS[c], INPUT);  // external pullup required
        } else {
            pinMode(COL_PINS[c], INPUT_PULLUP);
        }
    }

    _initialized = true;
    DEBUG_PRINTLN("[Input] Button matrix initialized (5x4)");
    return true;
}

// ---------------------------------------------------------------------------
// Read a single matrix intersection
// ---------------------------------------------------------------------------
bool InputController::readKey(uint8_t row, uint8_t col) {
    // Drive the target row LOW
    digitalWrite(ROW_PINS[row], LOW);
    delayMicroseconds(10);  // settling time

    bool pressed = (digitalRead(COL_PINS[col]) == LOW);

    // Release the row
    digitalWrite(ROW_PINS[row], HIGH);
    return pressed;
}

// ---------------------------------------------------------------------------
// Full matrix scan + debounce / long-press / repeat
// ---------------------------------------------------------------------------
void InputController::update() {
    if (!_initialized) return;

    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            uint8_t idx = r * MATRIX_COLS + c;
            bool raw = readKey(r, c);
            processButton(idx, raw);
        }
    }
}

void InputController::processButton(uint8_t index, bool raw) {
    ButtonState& btn = _buttons[index];
    uint32_t now = millis();
    ButtonAction action = BUTTON_MAP[index / MATRIX_COLS][index % MATRIX_COLS];

    // Debounce
    if (raw != btn.lastState) {
        btn.lastDebounceTime = now;
    }
    btn.lastState = raw;

    if ((now - btn.lastDebounceTime) < BUTTON_DEBOUNCE_MS) return;

    bool stablePressed = raw;

    if (stablePressed && !btn.isPressed) {
        // --- Just pressed ---
        btn.isPressed = true;
        btn.pressStartTime = now;
        btn.longPressTriggered = false;
        btn.lastRepeatTime = now;
        _lastPressed = action;
        queueEvent(action, ButtonEvent::PRESSED);
    } else if (!stablePressed && btn.isPressed) {
        // --- Just released ---
        btn.isPressed = false;
        queueEvent(action, ButtonEvent::RELEASED);
    } else if (stablePressed && btn.isPressed) {
        // --- Held ---
        if (!btn.longPressTriggered &&
            (now - btn.pressStartTime) >= BUTTON_LONG_PRESS_MS) {
            btn.longPressTriggered = true;
            queueEvent(action, ButtonEvent::LONG_PRESS);
        }
        if (btn.longPressTriggered &&
            (now - btn.lastRepeatTime) >= BUTTON_REPEAT_MS) {
            btn.lastRepeatTime = now;
            queueEvent(action, ButtonEvent::REPEAT);
        }
    }
}

// ---------------------------------------------------------------------------
// Query helpers
// ---------------------------------------------------------------------------
bool InputController::isButtonPressed(ButtonAction action) const {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (BUTTON_MAP[i / MATRIX_COLS][i % MATRIX_COLS] == action) {
            return _buttons[i].isPressed;
        }
    }
    return false;
}

bool InputController::isAnyButtonPressed() const {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (_buttons[i].isPressed) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Event queue
// ---------------------------------------------------------------------------
void InputController::queueEvent(ButtonAction action, ButtonEvent event) {
    if (_callback) {
        _callback(action, event);
    }

    if (_eventQueue.count < EventQueue::MAX_EVENTS) {
        _eventQueue.entries[_eventQueue.tail] = { action, event };
        _eventQueue.tail = (_eventQueue.tail + 1) % EventQueue::MAX_EVENTS;
        _eventQueue.count++;
    }
}

bool InputController::getNextEvent(ButtonAction& action, ButtonEvent& event) {
    if (_eventQueue.count == 0) return false;

    auto& e = _eventQueue.entries[_eventQueue.head];
    action = e.action;
    event = e.event;
    _eventQueue.head = (_eventQueue.head + 1) % EventQueue::MAX_EVENTS;
    _eventQueue.count--;
    return true;
}

void InputController::clearEvents() {
    _eventQueue.head = 0;
    _eventQueue.tail = 0;
    _eventQueue.count = 0;
}
