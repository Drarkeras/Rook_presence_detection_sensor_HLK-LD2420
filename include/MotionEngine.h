#pragma once
#include <Arduino.h>
#include "RadarLD2420.h"

enum MotionState {
    STATE_INIT,
    STATE_WAIT_CALIB_30S,
    STATE_CALIBRATING_10S,
    STATE_MONITORING_NORMAL_5S,
    STATE_VERIFYING_1S,
    STATE_ALERT_COOLDOWN_15S,
    STATE_BURST_SNOOZE
};

class MotionEngine {
public:
    static MotionEngine& instance();

    void begin();
    void update();
    void triggerRecalibration();

    MotionState getCurrentState() const { return _state; }
    const char* getStateName() const;

    uint16_t getBaselineDistance() const { return _baselineDistanceCm; }
    uint8_t getBaselineGate() const { return _baselineGate; }
    uint8_t getVerifyCounter() const { return _verifyCounter; }
    uint32_t getTimeRemainingInStateSec() const;

    uint16_t getLastAnomalyDistance() const { return _lastAnomalyDistanceCm; }
    bool isPresenceActive() const { return _presenceActive; }

private:
    MotionEngine();

    MotionState _state;
    unsigned long _stateStartTime;
    unsigned long _lastScanTime;
    unsigned long _lastAlertTime;

    uint32_t _calibSamplesSum = 0;
    uint16_t _calibSamplesCount = 0;
    uint16_t _baselineDistanceCm = 0;
    uint8_t _baselineGate = 0;

    uint8_t _verifyCounter = 0;
    bool _presenceActive = false;
    uint16_t _lastAnomalyDistanceCm = 0;

    uint16_t _consecutiveAlertCount = 0;
    unsigned long _snoozeEndTime = 0;

    void enterState(MotionState newState);
    bool checkAnomalyCondition(const RadarFrame& frame);
};
