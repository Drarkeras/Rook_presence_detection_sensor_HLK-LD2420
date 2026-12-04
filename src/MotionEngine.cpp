#include "MotionEngine.h"
#include "ConfigManager.h"
#include "TelegramNotifier.h"
#include "I18n.h"

MotionEngine& MotionEngine::instance() {
    static MotionEngine inst;
    return inst;
}

MotionEngine::MotionEngine() :
    _state(STATE_INIT),
    _stateStartTime(0),
    _lastScanTime(0),
    _lastAlertTime(0) {}

void MotionEngine::begin() {
    enterState(STATE_WAIT_CALIB_30S);
}

void MotionEngine::triggerRecalibration() {
    enterState(STATE_WAIT_CALIB_30S);
}

void MotionEngine::enterState(MotionState newState) {
    _state = newState;
    _stateStartTime = millis();
    const AppSettings& cfg = ConfigManager::instance().get();

    switch (_state) {
        case STATE_WAIT_CALIB_30S:
            Serial.println("[ESTADO] Esperando 30s para despejar la habitación...");
            TelegramNotifier::instance().sendFormatted(
                I18n::TG_CONNECTED_WAIT_FMT,
                cfg.deviceName,
                30
            );
            break;

        case STATE_CALIBRATING_10S:
            Serial.println(I18n::LOG_CALIB_START);
            _calibSamplesSum = 0;
            _calibSamplesCount = 0;
            break;

        case STATE_MONITORING_NORMAL_5S:
            Serial.println("[ESTADO] Monitoreo normal activo (escaneo cada 5s).");
            _verifyCounter = 0;
            _presenceActive = false;
            break;

        case STATE_VERIFYING_1S:
            Serial.println("[ESTADO] Anomalía detectada: verificando cada 1s (3 confirmaciones necesarias)...");
            break;

        case STATE_ALERT_COOLDOWN_15S:
            Serial.println("[ESTADO] Cooldown entre alertas activo (15s).");
            break;

        case STATE_BURST_SNOOZE:
            Serial.printf("[ESTADO] Modo silencio por ráfaga activo por %d segundos.\n", cfg.burstSnoozeSec);
            TelegramNotifier::instance().sendFormatted(
                I18n::TG_BURST_SNOOZE_FMT,
                cfg.deviceName,
                cfg.burstSnoozeSec / 60
            );
            _snoozeEndTime = millis() + ((unsigned long)cfg.burstSnoozeSec * 1000);
            break;

        default:
            break;
    }
}

bool MotionEngine::checkAnomalyCondition(const RadarFrame& frame) {
    if (!frame.isValid) return false;

    if (ConfigManager::instance().isGateExcluded(frame.gate)) {
        return false;
    }

    const AppSettings& cfg = ConfigManager::instance().get();
    int diff = abs((int)frame.distanceCm - (int)_baselineDistanceCm);

    if (diff > cfg.anomalyToleranceCm && frame.distanceCm > 0) {
        return true;
    }

    return false;
}

void MotionEngine::update() {
    unsigned long now = millis();
    const AppSettings& cfg = ConfigManager::instance().get();
    RadarFrame frame = RadarLD2420::instance().getLatestFrame();

    switch (_state) {
        case STATE_INIT:
            break;

        case STATE_WAIT_CALIB_30S:
            if (now - _stateStartTime >= CALIB_WAIT_TIME_MS) {
                enterState(STATE_CALIBRATING_10S);
            }
            break;

        case STATE_CALIBRATING_10S:
            if (frame.isValid && frame.distanceCm > 0) {
                _calibSamplesSum += frame.distanceCm;
                _calibSamplesCount++;
            }

            if (now - _stateStartTime >= CALIB_SAMPLE_TIME_MS) {
                if (_calibSamplesCount > 0) {
                    _baselineDistanceCm = _calibSamplesSum / _calibSamplesCount;
                } else {
                    _baselineDistanceCm = 200;
                }
                _baselineGate = RadarLD2420::distanceToGate(_baselineDistanceCm);

                Serial.printf("%s %d cm (Gate %d)\n", I18n::LOG_CALIB_END, _baselineDistanceCm, _baselineGate);
                TelegramNotifier::instance().sendFormatted(
                    I18n::TG_CALIB_DONE_FMT,
                    cfg.deviceName,
                    _baselineDistanceCm,
                    _baselineGate
                );

                enterState(STATE_MONITORING_NORMAL_5S);
            }
            break;

        case STATE_MONITORING_NORMAL_5S:
            if (now - _lastScanTime >= ((unsigned long)cfg.scanIntervalSec * 1000)) {
                _lastScanTime = now;

                if (checkAnomalyCondition(frame)) {
                    _lastAnomalyDistanceCm = frame.distanceCm;
                    _verifyCounter = 1;
                    enterState(STATE_VERIFYING_1S);
                }
            }
            break;

        case STATE_VERIFYING_1S:
            if (now - _lastScanTime >= 1000) {
                _lastScanTime = now;

                if (checkAnomalyCondition(frame)) {
                    _verifyCounter++;
                    _lastAnomalyDistanceCm = frame.distanceCm;
                    Serial.printf("[VERIF] Confirmación %d/3 exitosa (%d cm)\n", _verifyCounter, frame.distanceCm);

                    if (_verifyCounter >= 3) {
                        // ¡Presencia confirmada!
                        _presenceActive = true;
                        int diff = abs((int)_lastAnomalyDistanceCm - (int)_baselineDistanceCm);

                        TelegramNotifier::instance().sendFormatted(
                            I18n::TG_ALERT_MOTION_FMT,
                            cfg.deviceName,
                            _lastAnomalyDistanceCm,
                            RadarLD2420::distanceToGate(_lastAnomalyDistanceCm),
                            diff
                        );

                        _lastAlertTime = now;
                        _consecutiveAlertCount++;

                        if (cfg.enableBurstSnooze && _consecutiveAlertCount >= cfg.burstAlertCount) {
                            _consecutiveAlertCount = 0;
                            enterState(STATE_BURST_SNOOZE);
                        } else {
                            enterState(STATE_ALERT_COOLDOWN_15S);
                        }
                    }
                } else {
                    Serial.println("[VERIF] Anomalía no persistió 3s. Volviendo a monitoreo de 5s.");
                    enterState(STATE_MONITORING_NORMAL_5S);
                }
            }
            break;

        case STATE_ALERT_COOLDOWN_15S:
            if (now - _lastAlertTime >= ((unsigned long)cfg.minNotifyCooldownSec * 1000)) {
                if (checkAnomalyCondition(frame)) {
                    // Presencia continúa
                    int diff = abs((int)frame.distanceCm - (int)_baselineDistanceCm);
                    TelegramNotifier::instance().sendFormatted(
                        I18n::TG_ALERT_MOTION_FMT,
                        cfg.deviceName,
                        frame.distanceCm,
                        RadarLD2420::distanceToGate(frame.distanceCm),
                        diff
                    );
                    _lastAlertTime = now;
                    _consecutiveAlertCount++;

                    if (cfg.enableBurstSnooze && _consecutiveAlertCount >= cfg.burstAlertCount) {
                        _consecutiveAlertCount = 0;
                        enterState(STATE_BURST_SNOOZE);
                    }
                } else {
                    Serial.println("[ESTADO] Presencia desaparecida. Volviendo a monitoreo normal cada 5s.");
                    _consecutiveAlertCount = 0;
                    enterState(STATE_MONITORING_NORMAL_5S);
                }
            }
            break;

        case STATE_BURST_SNOOZE:
            if (now >= _snoozeEndTime) {
                Serial.println("[ESTADO] Fin del período de silencio. Regresando a monitoreo.");
                enterState(STATE_MONITORING_NORMAL_5S);
            }
            break;
    }
}

const char* MotionEngine::getStateName() const {
    switch (_state) {
        case STATE_INIT: return "INIT";
        case STATE_WAIT_CALIB_30S: return "WAIT_CALIB_30S";
        case STATE_CALIBRATING_10S: return "CALIBRATING_10S";
        case STATE_MONITORING_NORMAL_5S: return "MONITORING_5S";
        case STATE_VERIFYING_1S: return "VERIFYING_1S";
        case STATE_ALERT_COOLDOWN_15S: return "COOLDOWN_15S";
        case STATE_BURST_SNOOZE: return "BURST_SNOOZE";
        default: return "UNKNOWN";
    }
}

uint32_t MotionEngine::getTimeRemainingInStateSec() const {
    unsigned long now = millis();
    switch (_state) {
        case STATE_WAIT_CALIB_30S: {
            unsigned long elapsed = now - _stateStartTime;
            return (elapsed < CALIB_WAIT_TIME_MS) ? ((CALIB_WAIT_TIME_MS - elapsed) / 1000) : 0;
        }
        case STATE_CALIBRATING_10S: {
            unsigned long elapsed = now - _stateStartTime;
            return (elapsed < CALIB_SAMPLE_TIME_MS) ? ((CALIB_SAMPLE_TIME_MS - elapsed) / 1000) : 0;
        }
        case STATE_ALERT_COOLDOWN_15S: {
            const AppSettings& cfg = ConfigManager::instance().get();
            unsigned long cooldownMs = (unsigned long)cfg.minNotifyCooldownSec * 1000;
            unsigned long elapsed = now - _lastAlertTime;
            return (elapsed < cooldownMs) ? ((cooldownMs - elapsed) / 1000) : 0;
        }
        case STATE_BURST_SNOOZE: {
            return (now < _snoozeEndTime) ? ((_snoozeEndTime - now) / 1000) : 0;
        }
        default:
            return 0;
    }
}
