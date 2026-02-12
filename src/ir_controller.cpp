#include "ir_controller.h"

// Global instance
IRController irController;

IRController::IRController()
    : _sender(nullptr),
      _receiver(nullptr),
      _initialized(false),
      _learning(false),
      _learnedCodeReady(false),
      _lastSendTime(0) {
    memset(&_learnedCode, 0, sizeof(_learnedCode));
}

IRController::~IRController() {
    delete _sender;
    delete _receiver;
}

bool IRController::begin() {
    _sender = new IRsend(IR_SEND_PIN);
    _sender->begin();

    _initialized = true;
    DEBUG_PRINTLN("[IR] Sender initialized on GPIO " + String(IR_SEND_PIN));
    return true;
}

// ---------------------------------------------------------------------------
// Protocol senders
// ---------------------------------------------------------------------------
bool IRController::sendNEC(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendNEC(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendSamsung(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendSAMSUNG(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendSony(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendSony(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendLG(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendLG(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendRC5(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendRC5(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendRC6(uint64_t data, uint16_t bits) {
    if (!_initialized) return false;
    _sender->sendRC6(data, bits);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendPanasonic(uint16_t address, uint32_t data) {
    if (!_initialized) return false;
    _sender->sendPanasonic(address, data);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendRaw(const uint16_t* data, uint16_t length,
                            uint16_t frequency) {
    if (!_initialized) return false;
    _sender->sendRaw(data, length, frequency / 1000);
    _lastSendTime = millis();
    return true;
}

// ---------------------------------------------------------------------------
// High-level send
// ---------------------------------------------------------------------------
bool IRController::sendCode(const IRCode& code) {
    if (code.protocol == IRProtocol::RAW && code.rawData) {
        return sendRaw(code.rawData, code.rawLength, code.frequency);
    }
    return sendWithProtocol(code.protocol, code.code, code.bits);
}

bool IRController::sendWithProtocol(IRProtocol protocol, uint64_t data,
                                     uint16_t bits) {
    switch (protocol) {
        case IRProtocol::NEC:       return sendNEC(data, bits);
        case IRProtocol::SAMSUNG:   return sendSamsung(data, bits);
        case IRProtocol::SONY:      return sendSony(data, bits);
        case IRProtocol::LG:        return sendLG(data, bits);
        case IRProtocol::RC5:       return sendRC5(data, bits);
        case IRProtocol::RC6:       return sendRC6(data, bits);
        default:                    return false;
    }
}

bool IRController::sendPower(IRProtocol protocol, uint64_t code) {
    return sendWithProtocol(protocol, code, 32);
}
bool IRController::sendVolUp(IRProtocol protocol, uint64_t code) {
    return sendWithProtocol(protocol, code, 32);
}
bool IRController::sendVolDown(IRProtocol protocol, uint64_t code) {
    return sendWithProtocol(protocol, code, 32);
}
bool IRController::sendMute(IRProtocol protocol, uint64_t code) {
    return sendWithProtocol(protocol, code, 32);
}

// ---------------------------------------------------------------------------
// IR Learning (stub — no IR_RECV_PIN in this hardware)
// ---------------------------------------------------------------------------
bool IRController::startLearning() {
    _learning = true;
    _learnedCodeReady = false;
    return true;
}

bool IRController::stopLearning() {
    _learning = false;
    return true;
}

IRCode IRController::getLearnedCode() {
    _learnedCodeReady = false;
    return _learnedCode;
}

void IRController::clearLearnedCode() {
    _learnedCodeReady = false;
    memset(&_learnedCode, 0, sizeof(_learnedCode));
}

IRProtocol IRController::decodeTypeToProtocol(decode_type_t type) {
    switch (type) {
        case decode_type_t::NEC:       return IRProtocol::NEC;
        case decode_type_t::SONY:      return IRProtocol::SONY;
        case decode_type_t::RC5:       return IRProtocol::RC5;
        case decode_type_t::RC6:       return IRProtocol::RC6;
        case decode_type_t::SAMSUNG:   return IRProtocol::SAMSUNG;
        case decode_type_t::LG:        return IRProtocol::LG;
        case decode_type_t::PANASONIC: return IRProtocol::PANASONIC;
        case decode_type_t::JVC:       return IRProtocol::JVC;
        case decode_type_t::SHARP:     return IRProtocol::SHARP;
        case decode_type_t::DENON:     return IRProtocol::DENON;
        default:                       return IRProtocol::UNKNOWN;
    }
}
