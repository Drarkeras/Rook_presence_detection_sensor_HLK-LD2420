#include "ConfigManager.h"
#include "I18n.h"

ConfigManager& ConfigManager::instance() {
    static ConfigManager inst;
    return inst;
}

ConfigManager::ConfigManager() {
    resetToDefaults();
}

void ConfigManager::begin() {
    pinMode(PIN_FACTORY_RESET, INPUT_PULLUP);
    _prefs.begin("radar-cfg", false);
    load();
}

void ConfigManager::resetToDefaults() {
    memset(&_settings, 0, sizeof(AppSettings));
    strncpy(_settings.deviceName, "Radar Salón", sizeof(_settings.deviceName));
    strncpy(_settings.wifiSsid, "", sizeof(_settings.wifiSsid));
    strncpy(_settings.wifiPassword, "", sizeof(_settings.wifiPassword));
    strncpy(_settings.telegramToken, "", sizeof(_settings.telegramToken));
    strncpy(_settings.telegramChatId, "", sizeof(_settings.telegramChatId));
    strncpy(_settings.otaServerUrl, "https://raw.githubusercontent.com/Drarkeras/Rook_presence_detection_sensor_HLK-LD2420/main/ota/version.json", sizeof(_settings.otaServerUrl));
    _settings.otaAutoCheckEnabled = true;
    _settings.otaCheckIntervalSec = 86400;

    _settings.scanIntervalSec = 5;
    _settings.minNotifyCooldownSec = 15;
    _settings.anomalyToleranceCm = 25;
    _settings.excludedGatesMask = 0x0000; // Ninguno excluido por defecto
    _settings.uiLanguage = 0; // 0 = Español
    _settings.enableBurstSnooze = false;
    _settings.burstAlertCount = 6;
    _settings.burstSnoozeSec = 300;
}

void ConfigManager::load() {
    if (!_prefs.isKey("initialized")) {
        Serial.println("[NVS] Primera ejecución: Guardando valores por defecto.");
        resetToDefaults();
        save();
        if (!_prefs.isKey("fwVer")) {
            _prefs.putString("fwVer", CURRENT_FIRMWARE_VER);
        }
        if (!_prefs.isKey("otaLastSuccessVer")) {
            _prefs.putString("otaLastSuccessVer", CURRENT_FIRMWARE_VER);
        }
        return;
    }

    if (_prefs.isKey("devName")) _prefs.getString("devName", _settings.deviceName, sizeof(_settings.deviceName));
    if (_prefs.isKey("wifiSsid")) _prefs.getString("wifiSsid", _settings.wifiSsid, sizeof(_settings.wifiSsid));
    if (_prefs.isKey("wifiPass")) _prefs.getString("wifiPass", _settings.wifiPassword, sizeof(_settings.wifiPassword));
    if (_prefs.isKey("tgToken")) _prefs.getString("tgToken", _settings.telegramToken, sizeof(_settings.telegramToken));
    if (_prefs.isKey("tgChat")) _prefs.getString("tgChat", _settings.telegramChatId, sizeof(_settings.telegramChatId));
    if (_prefs.isKey("otaUrl")) _prefs.getString("otaUrl", _settings.otaServerUrl, sizeof(_settings.otaServerUrl));

    if (!_prefs.isKey("fwVer")) {
        _prefs.putString("fwVer", CURRENT_FIRMWARE_VER);
    }
    if (!_prefs.isKey("otaLastSuccessVer")) {
        _prefs.putString("otaLastSuccessVer", CURRENT_FIRMWARE_VER);
    }

    _settings.otaAutoCheckEnabled = _prefs.getBool("otaAuto", true);
    _settings.otaCheckIntervalSec = _prefs.getUInt("otaInt", 86400);
    if (_settings.otaCheckIntervalSec == 0) {
        _settings.otaCheckIntervalSec = 86400;
    }

    _settings.scanIntervalSec = _prefs.getUShort("scanSec", 5);
    _settings.minNotifyCooldownSec = _prefs.getUShort("coolSec", 15);
    _settings.anomalyToleranceCm = _prefs.getUShort("tolCm", 25);
    _settings.excludedGatesMask = _prefs.getUShort("exMask", 0);
    _settings.uiLanguage = _prefs.getUChar("lang", 0);
    _settings.enableBurstSnooze = _prefs.getBool("snoozeEn", false);
    _settings.burstAlertCount = _prefs.getUShort("snzCount", 6);
    _settings.burstSnoozeSec = _prefs.getUShort("snzSec", 300);

    Serial.println(I18n::LOG_NVS_OK);
}

void ConfigManager::save() {
    _prefs.putBool("initialized", true);
    _prefs.putString("devName", _settings.deviceName);
    _prefs.putString("wifiSsid", _settings.wifiSsid);
    _prefs.putString("wifiPass", _settings.wifiPassword);
    _prefs.putString("tgToken", _settings.telegramToken);
    _prefs.putString("tgChat", _settings.telegramChatId);
    _prefs.putString("otaUrl", _settings.otaServerUrl);
    _prefs.putBool("otaAuto", _settings.otaAutoCheckEnabled);
    _prefs.putUInt("otaInt", _settings.otaCheckIntervalSec);

    _prefs.putUShort("scanSec", _settings.scanIntervalSec);
    _prefs.putUShort("coolSec", _settings.minNotifyCooldownSec);
    _prefs.putUShort("tolCm", _settings.anomalyToleranceCm);
    _prefs.putUShort("exMask", _settings.excludedGatesMask);
    _prefs.putUChar("lang", _settings.uiLanguage);
    _prefs.putBool("snoozeEn", _settings.enableBurstSnooze);
    _prefs.putUShort("snzCount", _settings.burstAlertCount);
    _prefs.putUShort("snzSec", _settings.burstSnoozeSec);

    Serial.println("[NVS] Parámetros guardados con éxito.");
}

void ConfigManager::clearNvs() {
    _prefs.clear();
    Serial.println(I18n::LOG_NVS_CLEARED);
}

void ConfigManager::setInstalledFirmwareVersion(const char* version) {
    if (version == nullptr || strlen(version) == 0) {
        return;
    }
    _prefs.putString("fwVer", version);
}

const char* ConfigManager::getInstalledFirmwareVersion() const {
    static char versionBuffer[32];
    if (_prefs.isKey("fwVer")) {
        String version = _prefs.getString("fwVer");
        strncpy(versionBuffer, version.c_str(), sizeof(versionBuffer));
    } else {
        strncpy(versionBuffer, CURRENT_FIRMWARE_VER, sizeof(versionBuffer));
    }
    versionBuffer[sizeof(versionBuffer) - 1] = '\0';
    return versionBuffer;
}

void ConfigManager::setLastOtaCheck(uint32_t timestampSec) {
    _prefs.putUInt("otaLastCheck", timestampSec);
}

uint32_t ConfigManager::getLastOtaCheck() const {
    return _prefs.getUInt("otaLastCheck", 0);
}

void ConfigManager::setLastSuccessfulOtaVersion(const char* version) {
    if (version == nullptr || strlen(version) == 0) {
        return;
    }
    _prefs.putString("otaLastSuccessVer", version);
}

const char* ConfigManager::getLastSuccessfulOtaVersion() const {
    static char versionBuffer[32];
    if (_prefs.isKey("otaLastSuccessVer")) {
        String version = _prefs.getString("otaLastSuccessVer");
        strncpy(versionBuffer, version.c_str(), sizeof(versionBuffer));
    } else {
        strncpy(versionBuffer, CURRENT_FIRMWARE_VER, sizeof(versionBuffer));
    }
    versionBuffer[sizeof(versionBuffer) - 1] = '\0';
    return versionBuffer;
}

void ConfigManager::appendOtaLog(const String& entry) {
    if (entry.length() == 0) {
        return;
    }

    String log = _prefs.isKey("otaLog") ? _prefs.getString("otaLog") : "";
    String next = log;
    if (next.length() > 0) {
        next += "\n";
    }
    next += entry;

    const int MAX_LINES = 12;
    String entries[MAX_LINES];
    int count = 0;
    int start = 0;
    while (count < MAX_LINES) {
        int end = next.indexOf('\n', start);
        String piece = (end >= 0) ? next.substring(start, end) : next.substring(start);
        if (piece.length() > 0) {
            entries[count++] = piece;
        }
        if (end < 0) {
            break;
        }
        start = end + 1;
    }

    next = "";
    int fromIndex = max(0, count - MAX_LINES);
    for (int i = fromIndex; i < count; i++) {
        if (next.length() > 0) {
            next += "\n";
        }
        next += entries[i];
    }

    _prefs.putString("otaLog", next);
}

String ConfigManager::getOtaLog() const {
    return _prefs.isKey("otaLog") ? _prefs.getString("otaLog") : "";
}

String ConfigManager::getOtaLogTail(size_t count) const {
    String log = getOtaLog();
    if (log.length() == 0 || count == 0) {
        return "";
    }

    const int MAX_LINES = 16;
    String entries[MAX_LINES];
    int countSeen = 0;
    int start = 0;

    while (countSeen < MAX_LINES) {
        int end = log.indexOf('\n', start);
        String line = (end >= 0) ? log.substring(start, end) : log.substring(start);
        if (line.length() > 0) {
            entries[countSeen++] = line;
        }
        if (end < 0) {
            break;
        }
        start = end + 1;
    }

    String out = "";
    int begin = max(0, countSeen - (int)count);
    for (int i = begin; i < countSeen; i++) {
        if (out.length() > 0) {
            out += "\n";
        }
        out += entries[i];
    }
    return out;
}

void ConfigManager::setOtaAutoCheckEnabled(bool enabled) {
    _settings.otaAutoCheckEnabled = enabled;
    _prefs.putBool("otaAuto", enabled);
}

bool ConfigManager::getOtaAutoCheckEnabled() const {
    return _prefs.isKey("otaAuto") ? _prefs.getBool("otaAuto") : true;
}

void ConfigManager::setOtaCheckIntervalSec(uint32_t seconds) {
    if (seconds == 0) {
        seconds = 86400;
    }
    _settings.otaCheckIntervalSec = seconds;
    _prefs.putUInt("otaInt", seconds);
}

uint32_t ConfigManager::getOtaCheckIntervalSec() const {
    return _prefs.isKey("otaInt") ? _prefs.getUInt("otaInt") : 86400;
}

bool ConfigManager::hasValidCredentials() const {
    return (strlen(_settings.wifiSsid) > 0 && strlen(_settings.wifiPassword) > 0);
}

void ConfigManager::checkFactoryResetButton() {
    bool pressed = (digitalRead(PIN_FACTORY_RESET) == LOW);

    if (pressed) {
        if (!_isButtonPressed) {
            _isButtonPressed = true;
            _bootButtonPressStart = millis();
            Serial.println("[RESET] Botón BOOT presionado. Mantenga 5 segundos para resetear...");
        } else {
            unsigned long duration = millis() - _bootButtonPressStart;
            if (duration >= FACTORY_RESET_HOLD_MS) {
                Serial.println("[RESET] Borrando NVS...");
                clearNvs();
                delay(500);
                ESP.restart();
            }
        }
    } else {
        if (_isButtonPressed) {
            _isButtonPressed = false;
        }
    }
}
