#include "input_controller.h"

// Global instance
InputController inputController;

InputController::InputController()
    : _callback(nullptr)
    , _lastPressed(ButtonAction::NONE)
    , _initialized(false)
    , _sleeping(false)
    , _debounceTime(BUTTON_DEBOUNCE_MS)
    , _longPressTime(BUTTON_LONG_PRESS_MS)
    , _repeatTime(BUTTON_REPEAT_MS)
    , _doublePressTime(300)
{
    memset(_buttons, 0, sizeof(_buttons));
    memset(&_eventQueue, 0, sizeof(_eventQueue));
}

InputController::~InputController() {
}

bool InputController::begin() {
    if (_initialized) return true;

    // Initialize all button pins with default mappings
    initButton(0, BTN_UP, ButtonAction::UP);
    initButton(1, BTN_DOWN, ButtonAction::DOWN);
    initButton(2, BTN_LEFT, ButtonAction::LEFT);
    initButton(3, BTN_RIGHT, ButtonAction::RIGHT);
    initButton(4, BTN_SELECT, ButtonAction::SELECT);
    initButton(5, BTN_BACK, ButtonAction::BACK);
    initButton(6, BTN_HOME, ButtonAction::HOME);
    initButton(7, BTN_POWER, ButtonAction::POWER);
    initButton(8, BTN_VOL_UP, ButtonAction::VOL_UP);
    initButton(9, BTN_VOL_DOWN, ButtonAction::VOL_DOWN);
    initButton(10, BTN_MUTE, ButtonAction::MUTE);

    _initialized = true;
    DEBUG_PRINTLN("Input Controller initialized");
    return true;
}

void InputController::initButton(uint8_t index, uint8_t pin, ButtonAction action) {
    if (index >= NUM_BUTTONS) return;

    _buttons[index].pin = pin;
    _buttons[index].action = action;
    _buttons[index].currentState = HIGH;
    _buttons[index].lastState = HIGH;
    _buttons[index].isPressed = false;
    _buttons[index].longPressTriggered = false;
    _buttons[index].lastDebounceTime = 0;
    _buttons[index].pressStartTime = 0;
    _buttons[index].lastRepeatTime = 0;
    _buttons[index].pressCount = 0;
    _buttons[index].lastPressTime = 0;

    pinMode(pin, INPUT_PULLUP);
}

void InputController::update() {
    if (!_initialized || _sleeping) return;

    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        processButton(i);
    }
}

void InputController::processButton(uint8_t index) {
    ButtonState& btn = _buttons[index];
    uint32_t now = millis();

    // Read current state (LOW = pressed with pullup)
    bool reading = digitalRead(btn.pin);

    // Debounce
    if (reading != btn.lastState) {
        btn.lastDebounceTime = now;
    }

    if ((now - btn.lastDebounceTime) > _debounceTime) {
        // State has been stable long enough
        if (reading != btn.currentState) {
            btn.currentState = reading;

            if (btn.currentState == LOW) {
                // Button pressed
                btn.isPressed = true;
                btn.pressStartTime = now;
                btn.longPressTriggered = false;
                _lastPressed = btn.action;

                // Check for double press
                if ((now - btn.lastPressTime) < _doublePressTime && btn.pressCount == 1) {
                    queueEvent(btn.action, ButtonEvent::DOUBLE_PRESS);
                    btn.pressCount = 0;
                    if (_callback) _callback(btn.action, ButtonEvent::DOUBLE_PRESS);
                } else {
                    btn.pressCount = 1;
                    queueEvent(btn.action, ButtonEvent::PRESSED);
                    if (_callback) _callback(btn.action, ButtonEvent::PRESSED);
                }

                btn.lastPressTime = now;

            } else {
                // Button released
                btn.isPressed = false;

                if (!btn.longPressTriggered) {
                    queueEvent(btn.action, ButtonEvent::RELEASED);
                    if (_callback) _callback(btn.action, ButtonEvent::RELEASED);
                }
            }
        }
    }

    // Check for long press and repeat while held
    if (btn.isPressed) {
        // Long press detection
        if (!btn.longPressTriggered && (now - btn.pressStartTime) >= _longPressTime) {
            btn.longPressTriggered = true;
            btn.lastRepeatTime = now;
            queueEvent(btn.action, ButtonEvent::LONG_PRESS);
            if (_callback) _callback(btn.action, ButtonEvent::LONG_PRESS);
        }

        // Repeat while held (after long press)
        if (btn.longPressTriggered && (now - btn.lastRepeatTime) >= _repeatTime) {
            btn.lastRepeatTime = now;
            queueEvent(btn.action, ButtonEvent::REPEAT);
            if (_callback) _callback(btn.action, ButtonEvent::REPEAT);
        }
    }

    // Reset double-press counter after timeout
    if (btn.pressCount > 0 && (now - btn.lastPressTime) > _doublePressTime) {
        btn.pressCount = 0;
    }

    btn.lastState = reading;
}

bool InputController::isButtonPressed(ButtonAction action) const {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (_buttons[i].action == action) {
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

void InputController::setCallback(ButtonCallback callback) {
    _callback = callback;
}

bool InputController::getNextEvent(ButtonAction& action, ButtonEvent& event) {
    if (_eventQueue.count == 0) return false;

    action = _eventQueue.events[_eventQueue.head].action;
    event = _eventQueue.events[_eventQueue.head].event;

    _eventQueue.head = (_eventQueue.head + 1) % EventQueue::MAX_EVENTS;
    _eventQueue.count--;

    return true;
}

void InputController::clearEvents() {
    _eventQueue.head = 0;
    _eventQueue.tail = 0;
    _eventQueue.count = 0;
}

void InputController::queueEvent(ButtonAction action, ButtonEvent event) {
    if (_eventQueue.count >= EventQueue::MAX_EVENTS) {
        // Queue full, drop oldest event
        _eventQueue.head = (_eventQueue.head + 1) % EventQueue::MAX_EVENTS;
        _eventQueue.count--;
    }

    _eventQueue.events[_eventQueue.tail].action = action;
    _eventQueue.events[_eventQueue.tail].event = event;
    _eventQueue.tail = (_eventQueue.tail + 1) % EventQueue::MAX_EVENTS;
    _eventQueue.count++;
}

void InputController::mapButton(uint8_t pin, ButtonAction action) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (_buttons[i].pin == pin) {
            _buttons[i].action = action;
            return;
        }
    }
}

ButtonAction InputController::getButtonAction(uint8_t pin) const {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (_buttons[i].pin == pin) {
            return _buttons[i].action;
        }
    }
    return ButtonAction::NONE;
}

void InputController::enableButton(ButtonAction action, bool enable) {
    // Could add enable flag to ButtonState if needed
}

bool InputController::isButtonEnabled(ButtonAction action) const {
    return true;
}

int8_t InputController::getButtonIndex(uint8_t pin) const {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (_buttons[i].pin == pin) {
            return i;
        }
    }
    return -1;
}

void InputController::sleep() {
    _sleeping = true;
    clearEvents();
}

void InputController::wake() {
    _sleeping = false;
    // Re-read all button states to avoid phantom presses
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        _buttons[i].currentState = digitalRead(_buttons[i].pin);
        _buttons[i].lastState = _buttons[i].currentState;
        _buttons[i].isPressed = false;
    }
}
