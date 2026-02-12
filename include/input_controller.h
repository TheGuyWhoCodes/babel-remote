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
    PRESSED,
    RELEASED,
    LONG_PRESS,
    REPEAT
};

// =============================================================================
// Per-button state (tracked by matrix position index 0..19)
// =============================================================================
struct ButtonState {
    bool currentState;
    bool lastState;
    bool isPressed;
    bool longPressTriggered;
    uint32_t lastDebounceTime;
    uint32_t pressStartTime;
    uint32_t lastRepeatTime;
};

// =============================================================================
// Callback type
// =============================================================================
typedef void (*ButtonCallback)(ButtonAction action, ButtonEvent event);

// =============================================================================
// Button matrix layout — maps (row, col) to ButtonAction
//
//              Col0(7)     Col1(8)     Col2(25)    Col3(36)
// Row0(4):     POWER       VOL_UP      CH_UP       MUTE
// Row1(12):    INPUT       VOL_DOWN    CH_DOWN     MENU
// Row2(13):    UP          LEFT        SELECT      RIGHT
// Row3(14):    DOWN        BACK        HOME        PLAY_PAUSE
// Row4(27):    REWIND      FF          ASSISTANT   BASE_STATION
// =============================================================================
static const ButtonAction BUTTON_MAP[MATRIX_ROWS][MATRIX_COLS] = {
    { ButtonAction::POWER,   ButtonAction::VOL_UP,       ButtonAction::CH_UP,      ButtonAction::MUTE         },
    { ButtonAction::INPUT_SOURCE, ButtonAction::VOL_DOWN, ButtonAction::CH_DOWN,    ButtonAction::MENU         },
    { ButtonAction::UP,      ButtonAction::LEFT,         ButtonAction::SELECT,     ButtonAction::RIGHT        },
    { ButtonAction::DOWN,    ButtonAction::BACK,         ButtonAction::HOME,       ButtonAction::PLAY_PAUSE   },
    { ButtonAction::REWIND,  ButtonAction::FAST_FORWARD, ButtonAction::ASSISTANT,  ButtonAction::BASE_STATION },
};

// =============================================================================
// Input Controller Class — 5x4 matrix scanning with debounce / long-press / repeat
// =============================================================================
class InputController {
public:
    InputController();

    bool begin();

    // Call from the input task at INPUT_POLL_INTERVAL
    void update();

    // Query
    bool isButtonPressed(ButtonAction action) const;
    bool isAnyButtonPressed() const;
    ButtonAction getLastPressedButton() const { return _lastPressed; }

    // Events
    void setCallback(ButtonCallback cb) { _callback = cb; }
    bool hasEvent() const { return _eventQueue.count > 0; }
    bool getNextEvent(ButtonAction& action, ButtonEvent& event);
    void clearEvents();

private:
    ButtonState _buttons[NUM_BUTTONS];
    ButtonCallback _callback;
    ButtonAction _lastPressed;
    bool _initialized;

    // Simple ring-buffer event queue
    struct EventQueue {
        static const uint8_t MAX_EVENTS = 16;
        struct Entry {
            ButtonAction action;
            ButtonEvent event;
        } entries[MAX_EVENTS];
        uint8_t head;
        uint8_t tail;
        uint8_t count;
    } _eventQueue;

    // Read a single matrix intersection
    bool readKey(uint8_t row, uint8_t col);

    // Process debounce / long-press / repeat for one key
    void processButton(uint8_t index, bool raw);

    void queueEvent(ButtonAction action, ButtonEvent event);
};

// Global instance
extern InputController inputController;

#endif // INPUT_CONTROLLER_H
