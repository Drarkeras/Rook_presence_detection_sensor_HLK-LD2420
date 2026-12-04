#pragma once
#include <Arduino.h>
#include "Config.h"

struct RadarFrame {
    bool isPresenceOn;
    uint16_t distanceCm;
    uint8_t gate;
    bool isValid;
    unsigned long timestamp;
};

class RadarLD2420 {
public:
    static RadarLD2420& instance();

    void begin();
    void update();

    bool hasNewFrame();
    RadarFrame getLatestFrame();

    // Calcula el Gate: cada gate son 70 cm (0.7m)
    static uint8_t distanceToGate(uint16_t distanceCm) {
        uint8_t g = distanceCm / GATE_SIZE_CM;
        if (g >= TOTAL_GATES) g = TOTAL_GATES - 1;
        return g;
    }

private:
    RadarLD2420();
    HardwareSerial _serialRadar;
    char _rxBuffer[64];
    uint8_t _rxIndex = 0;

    RadarFrame _currentFrame;
    bool _newFrameAvailable = false;

    void processLine(const char* line);
};
