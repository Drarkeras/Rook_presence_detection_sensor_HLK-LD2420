#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "ConfigManager.h"
#include "RadarLD2420.h"
#include "TelegramNotifier.h"
#include "OTAUpdater.h"
#include "WebServerManager.h"
#include "MotionEngine.h"
#include "I18n.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println(I18n::LOG_BOOT_BANNER);

    ConfigManager::instance().begin();
    const char* installedVersion = ConfigManager::instance().getInstalledFirmwareVersion();
    if (strlen(installedVersion) == 0) {
        ConfigManager::instance().setInstalledFirmwareVersion(CURRENT_FIRMWARE_VER);
    }
    RadarLD2420::instance().begin();

    if (!ConfigManager::instance().hasValidCredentials()) {
        Serial.println("[WIFI] Sin credenciales guardadas. Iniciando Punto de Acceso (AP)...");
        WiFi.mode(WIFI_AP);
        WiFi.softAP(I18n::AP_SSID_NAME);
        WebServerManager::instance().beginCaptivePortal();
        return;
    }

    const AppSettings& cfg = ConfigManager::instance().get();
    Serial.print(I18n::LOG_WIFI_CONNECTING);
    Serial.println(cfg.wifiSsid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.wifiSsid, cfg.wifiPassword);

    unsigned long wifiStart = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 15000) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WIFI] Error de conexión. Iniciando AP de rescate...");
        WiFi.mode(WIFI_AP);
        WiFi.softAP(I18n::AP_SSID_NAME);
        WebServerManager::instance().beginCaptivePortal();
        return;
    }

    Serial.print(I18n::LOG_WIFI_CONNECTED);
    Serial.println(WiFi.localIP());

    TelegramNotifier::instance().begin();
    OTAUpdater::instance().begin();
    OTAUpdater::instance().checkForUpdate();
    WebServerManager::instance().beginStationDashboard();
    MotionEngine::instance().begin();
}

void loop() {
    static uint32_t lastAutoCheckMs = 0;
    ConfigManager::instance().checkFactoryResetButton();
    RadarLD2420::instance().update();
    WebServerManager::instance().update();
    MotionEngine::instance().update();

    const AppSettings& cfg = ConfigManager::instance().get();
    if (cfg.otaAutoCheckEnabled && cfg.otaCheckIntervalSec > 0) {
        uint32_t nowMs = millis();
        if ((nowMs - lastAutoCheckMs) >= (uint32_t)cfg.otaCheckIntervalSec * 1000UL) {
            OTAUpdater::instance().checkForUpdate(false);
            lastAutoCheckMs = nowMs;
        }
    }
}
