#ifndef INPUT_CONTROLLER_H
#define INPUT_CONTROLLER_H

#include <Arduino.h>
#include "config.h"
#include "remote_codes.h"

// =============================================================================
// Button Event Types
// =============================================================================
enum class ButtonEvent : uint8_t {
    NONE = 0,
    PRESSED,        // Initial press
    RELEASED,       // Released after short press
    LONG_PRESS,     // Held for BUTTON_LONG_PRESS_MS
    REPEAT,         // Repeating while held (after long press)
    DOUBLE_PRESS    // Two quick presses
};

// =============================================================================
// Button State Structure
// =============================================================================
struct ButtonState {
    uint8_t pin;
    ButtonAction action;
    bool currentState;
    bool lastState;
    bool isPressed;
    bool longPressTriggered;
    uint32_t lastDebounceTime;
    uint32_t pressStartTime;
    uint32_t lastRepeatTime;
    uint8_t pressCount;         // For double-press detection
    uint32_t lastPressTime;     // For double-press timing
};

// =============================================================================
// Callback type for button events
// =============================================================================
typedef void (*ButtonCallback)(ButtonAction action, ButtonEvent event);

// =============================================================================
// Input Controller Class
// Handles all physical button input with debouncing
// =============================================================================
class InputController {
public:
    InputController();
    ~InputController();

    // Initialize input pins
    bool begin();

    // Update loop - call frequently
    void update();

    // Get current button states
    bool isButtonPressed(ButtonAction action) const;
    bool isAnyButtonPressed() const;
    ButtonAction getLastPressedButton() const { return _lastPressed; }

    // Event handling
    void setCallback(ButtonCallback callback);
    bool hasEvent() const { return _eventQueue.count > 0; }
    bool getNextEvent(ButtonAction& action, ButtonEvent& event);
    void clearEvents();

    // Button mapping
    void mapButton(uint8_t pin, ButtonAction action);
    ButtonAction getButtonAction(uint8_t pin) const;

    // Configuration
    void setDebounceTime(uint16_t ms) { _debounceTime = ms; }
    void setLongPressTime(uint16_t ms) { _longPressTime = ms; }
    void setRepeatTime(uint16_t ms) { _repeatTime = ms; }
    void setDoublePressTime(uint16_t ms) { _doublePressTime = ms; }

    // Enable/disable specific buttons
    void enableButton(ButtonAction action, bool enable);
    bool isButtonEnabled(ButtonAction action) const;

    // Sleep mode (disable interrupts/polling)
    void sleep();
    void wake();

    // Get raw button index for a pin
    int8_t getButtonIndex(uint8_t pin) const;

private:
    ButtonState _buttons[NUM_BUTTONS];
    ButtonCallback _callback;
    ButtonAction _lastPressed;
    bool _initialized;
    bool _sleeping;

    // Timing configuration
    uint16_t _debounceTime;
    uint16_t _longPressTime;
    uint16_t _repeatTime;
    uint16_t _doublePressTime;

    // Simple event queue
    struct EventQueue {
        static const uint8_t MAX_EVENTS = 16;
        struct Event {
            ButtonAction action;
            ButtonEvent event;
        } events[MAX_EVENTS];
        uint8_t head;
        uint8_t tail;
        uint8_t count;
    } _eventQueue;

    // Internal methods
    void processButton(uint8_t index);
    void queueEvent(ButtonAction action, ButtonEvent event);
    void initButton(uint8_t index, uint8_t pin, ButtonAction action);
};

// Global instance
extern InputController inputController;

#endif // INPUT_CONTROLLER_H
