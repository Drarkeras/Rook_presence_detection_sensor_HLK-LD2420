#include "RadarLD2420.h"

RadarLD2420& RadarLD2420::instance() {
    static RadarLD2420 inst;
    return inst;
}

RadarLD2420::RadarLD2420() : _serialRadar(2) {
    memset(&_currentFrame, 0, sizeof(RadarFrame));
}

void RadarLD2420::begin() {
    _serialRadar.begin(RADAR_UART_BAUDRATE, SERIAL_8N1, PIN_RADAR_RX, PIN_RADAR_TX);
    pinMode(PIN_RADAR_OT2, INPUT_PULLDOWN);
    Serial.println("[RADAR] UART2 inicializada en GPIO16 (RX) y GPIO17 (TX) @ 115200");
}

void RadarLD2420::update() {
    while (_serialRadar.available() > 0) {
        char c = (char)_serialRadar.read();

        if (c == '\r') {
            continue;
        }

        if (c == '\n') {
            _rxBuffer[_rxIndex] = '\0';
            if (_rxIndex > 0) {
                processLine(_rxBuffer);
            }
            _rxIndex = 0;
        } else {
            if (_rxIndex < sizeof(_rxBuffer) - 1) {
                _rxBuffer[_rxIndex++] = c;
            } else {
                // Desborde de buffer, descartar
                _rxIndex = 0;
            }
        }
    }
}

void RadarLD2420::processLine(const char* line) {
    // El firmware en modo ASCII del HLK-LD2420 envía líneas como:
    if (strcmp(line, "ON") == 0) {
        _currentFrame.isPresenceOn = true;
        _currentFrame.timestamp = millis();
        _currentFrame.isValid = true;
        _newFrameAvailable = true;
    } 
    else if (strcmp(line, "OFF") == 0) {
        _currentFrame.isPresenceOn = false;
        _currentFrame.distanceCm = 0;
        _currentFrame.gate = 0;
        _currentFrame.timestamp = millis();
        _currentFrame.isValid = true;
        _newFrameAvailable = true;
    } 
    else if (strncmp(line, "Range ", 6) == 0) {
        int dist = atoi(line + 6);
        if (dist >= 0) {
            _currentFrame.distanceCm = (uint16_t)dist;
            _currentFrame.gate = distanceToGate(_currentFrame.distanceCm);
            _currentFrame.timestamp = millis();
            _currentFrame.isValid = true;
            _newFrameAvailable = true;
        }
    }
}

bool RadarLD2420::hasNewFrame() {
    return _newFrameAvailable;
}

RadarFrame RadarLD2420::getLatestFrame() {
    _newFrameAvailable = false;
    return _currentFrame;
}
