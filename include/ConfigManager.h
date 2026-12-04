#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "Config.h"

class ConfigManager {
public:
    static ConfigManager& instance();

    void begin();
    void load();
    void save();
    void resetToDefaults();
    void clearNvs();
    void setInstalledFirmwareVersion(const char* version);
    const char* getInstalledFirmwareVersion() const;
    void setLastOtaCheck(uint32_t timestampSec);
    uint32_t getLastOtaCheck() const;
    void setLastSuccessfulOtaVersion(const char* version);
    const char* getLastSuccessfulOtaVersion() const;
    void appendOtaLog(const String& entry);
    String getOtaLog() const;
    String getOtaLogTail(size_t count = 6) const;
    void setOtaAutoCheckEnabled(bool enabled);
    bool getOtaAutoCheckEnabled() const;
    void setOtaCheckIntervalSec(uint32_t seconds);
    uint32_t getOtaCheckIntervalSec() const;

    void checkFactoryResetButton();

    bool hasValidCredentials() const;

    AppSettings& get() { return _settings; }
    const AppSettings& get() const { return _settings; }

    bool isGateExcluded(uint8_t gate) const {
        if (gate >= TOTAL_GATES) return true;
        return (_settings.excludedGatesMask & (1 << gate)) != 0;
    }

    void setGateExcluded(uint8_t gate, bool excluded) {
        if (gate >= TOTAL_GATES) return;
        if (excluded) {
            _settings.excludedGatesMask |= (1 << gate);
        } else {
            _settings.excludedGatesMask &= ~(1 << gate);
        }
    }

private:
    ConfigManager();
    mutable Preferences _prefs;
    AppSettings _settings;
    unsigned long _bootButtonPressStart = 0;
    bool _isButtonPressed = false;
};
