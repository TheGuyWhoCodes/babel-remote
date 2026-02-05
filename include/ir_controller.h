#ifndef IR_CONTROLLER_H
#define IR_CONTROLLER_H

#include <Arduino.h>
#include <IRsend.h>
#include <IRrecv.h>
#include <IRutils.h>
#include "config.h"
#include "remote_codes.h"

// =============================================================================
// IR Controller Class
// Handles sending and receiving IR signals
// =============================================================================
class IRController {
public:
    IRController();
    ~IRController();

    // Initialize the IR hardware
    bool begin();

    // Send IR codes using various protocols
    bool sendCode(const IRCode& code);
    bool sendNEC(uint64_t data, uint16_t bits = 32);
    bool sendSamsung(uint64_t data, uint16_t bits = 32);
    bool sendSony(uint64_t data, uint16_t bits = 12);
    bool sendLG(uint64_t data, uint16_t bits = 28);
    bool sendRC5(uint64_t data, uint16_t bits = 12);
    bool sendRC6(uint64_t data, uint16_t bits = 20);
    bool sendPanasonic(uint16_t address, uint32_t data);
    bool sendRaw(const uint16_t* data, uint16_t length, uint16_t frequency = 38000);

    // Quick send methods for common actions
    bool sendPower(IRProtocol protocol, uint64_t code);
    bool sendVolUp(IRProtocol protocol, uint64_t code);
    bool sendVolDown(IRProtocol protocol, uint64_t code);
    bool sendMute(IRProtocol protocol, uint64_t code);

    // IR Learning (receiving)
    bool startLearning();
    bool stopLearning();
    bool isLearning() const { return _learning; }
    bool hasLearnedCode() const { return _learnedCodeReady; }
    IRCode getLearnedCode();
    void clearLearnedCode();

    // Status
    bool isReady() const { return _initialized; }
    uint32_t getLastSendTime() const { return _lastSendTime; }

private:
    IRsend* _sender;
    IRrecv* _receiver;
    decode_results _results;

    bool _initialized;
    bool _learning;
    bool _learnedCodeReady;
    IRCode _learnedCode;
    uint32_t _lastSendTime;

    // Convert decoded protocol to our enum
    IRProtocol decodeTypeToProtocol(decode_type_t type);

    // Send with specific protocol
    bool sendWithProtocol(IRProtocol protocol, uint64_t data, uint16_t bits);
};

// Global instance
extern IRController irController;

#endif // IR_CONTROLLER_H
