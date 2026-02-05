#include "ir_controller.h"

// Global instance
IRController irController;

IRController::IRController()
    : _sender(nullptr)
    , _receiver(nullptr)
    , _initialized(false)
    , _learning(false)
    , _learnedCodeReady(false)
    , _lastSendTime(0)
{
    memset(&_learnedCode, 0, sizeof(_learnedCode));
}

IRController::~IRController() {
    if (_sender) delete _sender;
    if (_receiver) delete _receiver;
}

bool IRController::begin() {
    if (_initialized) return true;

    // Initialize IR sender
    _sender = new IRsend(IR_SEND_PIN);
    _sender->begin();

    // Initialize IR receiver (optional, for learning mode)
    #ifdef IR_RECV_PIN
    _receiver = new IRrecv(IR_RECV_PIN);
    #endif

    _initialized = true;
    DEBUG_PRINTLN("IR Controller initialized");
    return true;
}

bool IRController::sendCode(const IRCode& code) {
    if (!_initialized) return false;

    if (code.protocol == IRProtocol::RAW && code.rawData != nullptr) {
        return sendRaw(code.rawData, code.rawLength, code.frequency);
    }

    return sendWithProtocol(code.protocol, code.code, code.bits);
}

bool IRController::sendWithProtocol(IRProtocol protocol, uint64_t data, uint16_t bits) {
    if (!_initialized) return false;

    bool success = false;

    switch (protocol) {
        case IRProtocol::NEC:
            _sender->sendNEC(data, bits);
            success = true;
            break;
        case IRProtocol::SONY:
            // Sony requires multiple sends for reliability
            for (int i = 0; i < 3; i++) {
                _sender->sendSony(data, bits);
                delay(45);
            }
            success = true;
            break;
        case IRProtocol::RC5:
            _sender->sendRC5(data, bits);
            success = true;
            break;
        case IRProtocol::RC6:
            _sender->sendRC6(data, bits);
            success = true;
            break;
        case IRProtocol::SAMSUNG:
            _sender->sendSAMSUNG(data, bits);
            success = true;
            break;
        case IRProtocol::LG:
            _sender->sendLG(data, bits);
            success = true;
            break;
        case IRProtocol::PANASONIC:
            _sender->sendPanasonic64(data, bits);
            success = true;
            break;
        case IRProtocol::JVC:
            _sender->sendJVC(data, bits);
            success = true;
            break;
        case IRProtocol::SHARP:
            _sender->sendSharpRaw(data, bits);
            success = true;
            break;
        case IRProtocol::DENON:
            _sender->sendDenon(data, bits);
            success = true;
            break;
        default:
            DEBUG_PRINTF("Unknown protocol: %d\n", (int)protocol);
            return false;
    }

    if (success) {
        _lastSendTime = millis();
        DEBUG_PRINTF("IR sent: protocol=%d, data=0x%llX, bits=%d\n",
                     (int)protocol, data, bits);
    }

    return success;
}

bool IRController::sendNEC(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::NEC, data, bits);
}

bool IRController::sendSamsung(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::SAMSUNG, data, bits);
}

bool IRController::sendSony(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::SONY, data, bits);
}

bool IRController::sendLG(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::LG, data, bits);
}

bool IRController::sendRC5(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::RC5, data, bits);
}

bool IRController::sendRC6(uint64_t data, uint16_t bits) {
    return sendWithProtocol(IRProtocol::RC6, data, bits);
}

bool IRController::sendPanasonic(uint16_t address, uint32_t data) {
    if (!_initialized) return false;
    _sender->sendPanasonic(address, data);
    _lastSendTime = millis();
    return true;
}

bool IRController::sendRaw(const uint16_t* data, uint16_t length, uint16_t frequency) {
    if (!_initialized || data == nullptr || length == 0) return false;

    _sender->sendRaw(data, length, frequency / 1000);  // Library expects kHz
    _lastSendTime = millis();
    DEBUG_PRINTF("IR raw sent: length=%d, freq=%dHz\n", length, frequency);
    return true;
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

bool IRController::startLearning() {
    if (!_initialized || _receiver == nullptr) return false;

    _learning = true;
    _learnedCodeReady = false;
    memset(&_learnedCode, 0, sizeof(_learnedCode));

    _receiver->enableIRIn();
    DEBUG_PRINTLN("IR Learning mode started");
    return true;
}

bool IRController::stopLearning() {
    if (!_learning) return false;

    _learning = false;
    if (_receiver) {
        _receiver->disableIRIn();
    }
    DEBUG_PRINTLN("IR Learning mode stopped");
    return true;
}

IRCode IRController::getLearnedCode() {
    _learnedCodeReady = false;
    return _learnedCode;
}

void IRController::clearLearnedCode() {
    memset(&_learnedCode, 0, sizeof(_learnedCode));
    _learnedCodeReady = false;
}

IRProtocol IRController::decodeTypeToProtocol(decode_type_t type) {
    switch (type) {
        case decode_type_t::NEC:        return IRProtocol::NEC;
        case decode_type_t::SONY:       return IRProtocol::SONY;
        case decode_type_t::RC5:        return IRProtocol::RC5;
        case decode_type_t::RC6:        return IRProtocol::RC6;
        case decode_type_t::SAMSUNG:    return IRProtocol::SAMSUNG;
        case decode_type_t::LG:         return IRProtocol::LG;
        case decode_type_t::PANASONIC:  return IRProtocol::PANASONIC;
        case decode_type_t::JVC:        return IRProtocol::JVC;
        case decode_type_t::SHARP:      return IRProtocol::SHARP;
        case decode_type_t::DENON:      return IRProtocol::DENON;
        default:                        return IRProtocol::UNKNOWN;
    }
}
