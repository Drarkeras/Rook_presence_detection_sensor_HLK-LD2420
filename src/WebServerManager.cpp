#include "WebServerManager.h"
#include "ConfigManager.h"
#include "MotionEngine.h"
#include "RadarLD2420.h"
#include "OTAUpdater.h"
#include "I18n.h"
#include <ArduinoJson.h>

static const char CAPTIVE_PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Setup ESP32 Radar</title><style>:root{--b:#000;--w:#fff}body{font-family:system-ui,-apple-system,sans-serif;background:var(--w);color:var(--b);display:grid;place-items:center;min-height:100vh;margin:0;padding:12px}.box{background:var(--w);border:2px solid var(--b);border-radius:6px;padding:20px;width:100%;max-width:400px}h1{font-size:16px;font-weight:800;margin:0 0 4px}p{font-size:12px;margin:0 0 16px;line-height:1.3}label{display:block;font-size:10px;font-weight:800;text-transform:uppercase;margin:10px 0 2px}input{width:100%;padding:8px 10px;background:var(--w);border:2px solid var(--b);border-radius:4px;color:var(--b);font-size:13px;box-sizing:border-box;outline:none;font-weight:600}input:focus{box-shadow:0 0 0 2px var(--b)}button{width:100%;background:var(--b);color:var(--w);border:2px solid var(--b);padding:10px;border-radius:4px;font-weight:800;font-size:13px;margin-top:16px;cursor:pointer}button:hover{background:var(--w);color:var(--b)}</style></head><body><div class="box"><h1>Radar HLK-LD2420 Setup</h1><p>Configure la conexión Wi-Fi y los parámetros de alerta de Telegram.</p><form method="POST" action="/save"><label>Nombre del Dispositivo</label><input type="text" name="devName" value="Radar Salón" required><label>SSID Wi-Fi</label><input type="text" name="ssid" required><label>Contraseña Wi-Fi</label><input type="password" name="pass" required><label>Telegram Bot Token</label><input type="text" name="tgToken" placeholder="123456:ABC-DEF..." required><label>Telegram Chat ID</label><input type="text" name="tgChat" placeholder="-100xxxx o xxxx" required><button type="submit">Guardar y Conectar</button></form></div></body></html>
)rawliteral";

static const char SKELETON_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Radar HLK-LD2420</title>
<!-- Bootstrap 5 CDN -->
<link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.3/dist/css/bootstrap.min.css">
<!-- Estilos personalizados servidos desde CDN externo (jsDelivr / GitHub Pages) -->
<link rel="stylesheet" href="https://cdn.jsdelivr.net/gh/Drarkeras/Rook_presence_detection_sensor_HLK-LD2420@main/cdn/dashboard.css">
</head><body>
<div id="app" class="container py-4">
  <div class="d-flex align-items-center justify-content-between border-bottom pb-3 mb-4">
    <div class="d-flex align-items-center gap-2">
      <h3 class="m-0" id="headerDeviceName">ESP32 Radar LD2420</h3>
    </div>
    <div class="d-flex align-items-center gap-2">
      <button id="languageToggle" type="button" class="btn btn-sm btn-outline-secondary">ES / EN</button>
      <span id="firmwareVersionBadge" class="badge bg-dark text-light">v1.0.0</span>
      <div id="statusBadge" class="badge bg-secondary fs-6">Conectando...</div>
    </div>
  </div>
  <!-- Pestañas de Navegación -->
  <ul class="nav nav-pills mb-4" id="radarTabs">
    <li class="nav-item">
      <button class="nav-link active" id="tab-sensor" onclick="switchTab('sensor')">Pestaña 1: Ajustes de lectura del sensor</button>
    </li>
    <li class="nav-item">
      <button class="nav-link" id="tab-general" onclick="switchTab('general')">Pestaña 2: Ajustes Generales</button>
    </li>
  </ul>

  <!-- Contenedor dinámico renderizado por dashboard.js -->
  <div id="tabContent"></div>
</div>

<!-- Script externo asíncrono servido desde CDN -->
<script src="https://cdn.jsdelivr.net/gh/Drarkeras/Rook_presence_detection_sensor_HLK-LD2420@main/cdn/dashboard.js"></script>
</body></html>
)rawliteral";

WebServerManager& WebServerManager::instance() {
    static WebServerManager inst;
    return inst;
}

WebServerManager::WebServerManager() : _server(80) {}

void WebServerManager::beginCaptivePortal() {
    _isCaptivePortal = true;
    _dnsServer.start(53, "*", WiFi.softAPIP());

    _server.onNotFound([this]() {
        _server.send(200, "text/html", CAPTIVE_PORTAL_HTML);
    });

    _server.on("/save", HTTP_POST, [this]() {
        handleApiSave();
    });

    _server.begin();
    Serial.println("[WEB] Portal Cautivo iniciado en 192.168.4.1:80");
}

void WebServerManager::beginStationDashboard() {
    _isCaptivePortal = false;

    _server.on("/", HTTP_GET, [this]() {
        _server.send(200, "text/html", SKELETON_HTML);
    });

    _server.on("/api/status", HTTP_GET, [this]() { handleApiStatus(); });
    _server.on("/api/config", HTTP_GET, [this]() { handleApiConfig(); });
    _server.on("/api/updates", HTTP_GET, [this]() { handleApiUpdates(); });
    _server.on("/api/check-update", HTTP_POST, [this]() { handleApiCheckUpdate(); });
    _server.on("/api/save", HTTP_POST, [this]() { handleApiSave(); });
    _server.on("/api/gates", HTTP_POST, [this]() { handleApiGateMask(); });
    _server.on("/api/language", HTTP_POST, [this]() { handleApiSetLanguage(); });
    _server.on("/api/calibrate", HTTP_POST, [this]() { handleApiCalibrate(); });

    _server.begin();
    Serial.printf("[WEB] Servidor web iniciado en http://%s/\n", WiFi.localIP().toString().c_str());
}

void WebServerManager::update() {
    if (_isCaptivePortal) {
        _dnsServer.processNextRequest();
    }
    _server.handleClient();
}

void WebServerManager::handleApiStatus() {
    RadarFrame frame = RadarLD2420::instance().getLatestFrame();
    MotionEngine& engine = MotionEngine::instance();
    AppSettings& cfg = ConfigManager::instance().get();

    JsonDocument doc;
    doc["deviceName"] = cfg.deviceName;
    doc["firmwareVersion"] = ConfigManager::instance().getInstalledFirmwareVersion();
    doc["lastSuccessfulVersion"] = ConfigManager::instance().getLastSuccessfulOtaVersion();
    doc["otaAutoCheckEnabled"] = cfg.otaAutoCheckEnabled;
    doc["otaCheckIntervalSec"] = cfg.otaCheckIntervalSec;
    doc["language"] = cfg.uiLanguage;
    doc["state"] = engine.getStateName();
    doc["timeRemainingSec"] = engine.getTimeRemainingInStateSec();
    doc["baselineDistanceCm"] = engine.getBaselineDistance();
    doc["baselineGate"] = engine.getBaselineGate();
    doc["currentDistanceCm"] = frame.distanceCm;
    doc["currentGate"] = frame.gate;
    doc["isPresenceOn"] = frame.isPresenceOn;
    doc["verifyCounter"] = engine.getVerifyCounter();
    doc["excludedMask"] = cfg.excludedGatesMask;

    JsonArray excludedArr = doc["excludedGates"].to<JsonArray>();
    for (int i = 0; i < TOTAL_GATES; i++) {
        excludedArr.add((cfg.excludedGatesMask & (1 << i)) != 0);
    }

    String output;
    serializeJson(doc, output);
    _server.send(200, "application/json", output);
}

void WebServerManager::handleApiConfig() {
    const AppSettings& cfg = ConfigManager::instance().get();
    JsonDocument doc;

    doc["deviceName"] = cfg.deviceName;
    doc["firmwareVersion"] = ConfigManager::instance().getInstalledFirmwareVersion();
    doc["lastSuccessfulVersion"] = ConfigManager::instance().getLastSuccessfulOtaVersion();
    doc["language"] = cfg.uiLanguage;
    doc["wifiSsid"] = cfg.wifiSsid;
    doc["telegramChatId"] = cfg.telegramChatId;
    doc["telegramTokenMasked"] = (strlen(cfg.telegramToken) > 6) ? "******" : "";
    doc["telegramChatIdMasked"] = cfg.telegramChatId;
    doc["otaServerUrl"] = cfg.otaServerUrl;
    doc["otaAutoCheckEnabled"] = cfg.otaAutoCheckEnabled;
    doc["otaCheckIntervalSec"] = cfg.otaCheckIntervalSec;

    doc["scanIntervalSec"] = cfg.scanIntervalSec;
    doc["minNotifyCooldownSec"] = cfg.minNotifyCooldownSec;
    doc["anomalyToleranceCm"] = cfg.anomalyToleranceCm;
    doc["excludedMask"] = cfg.excludedGatesMask;
    doc["enableBurstSnooze"] = cfg.enableBurstSnooze;
    doc["burstAlertCount"] = cfg.burstAlertCount;
    doc["burstSnoozeSec"] = cfg.burstSnoozeSec;

    String output;
    serializeJson(doc, output);
    _server.send(200, "application/json", output);
}

void WebServerManager::handleApiUpdates() {
    const AppSettings& cfg = ConfigManager::instance().get();
    JsonDocument doc;
    doc["lastSuccessfulVersion"] = ConfigManager::instance().getLastSuccessfulOtaVersion();
    doc["lastInstalledVersion"] = ConfigManager::instance().getInstalledFirmwareVersion();
    doc["otaAutoCheckEnabled"] = cfg.otaAutoCheckEnabled;
    doc["otaCheckIntervalSec"] = cfg.otaCheckIntervalSec;
    doc["lastOtaCheck"] = ConfigManager::instance().getLastOtaCheck();
    JsonArray log = doc["log"].to<JsonArray>();
    String rawLog = ConfigManager::instance().getOtaLog();
    int start = 0;
    while (start <= rawLog.length()) {
        int end = rawLog.indexOf('\n', start);
        String line = (end >= 0) ? rawLog.substring(start, end) : rawLog.substring(start);
        if (line.length() > 0) {
            log.add(line);
        }
        if (end < 0) break;
        start = end + 1;
    }

    String output;
    serializeJson(doc, output);
    _server.send(200, "application/json", output);
}

void WebServerManager::handleApiCheckUpdate() {
    bool updated = OTAUpdater::instance().checkForUpdate(true);
    JsonDocument doc;
    doc["status"] = updated ? "updated" : "checked";
    doc["updated"] = updated;
    doc["currentVersion"] = ConfigManager::instance().getInstalledFirmwareVersion();
    String output;
    serializeJson(doc, output);
    _server.send(200, "application/json", output);
}

void WebServerManager::handleApiGateMask() {
    AppSettings& cfg = ConfigManager::instance().get();

    if (_server.hasArg("exMask")) {
        cfg.excludedGatesMask = (uint16_t)_server.arg("exMask").toInt();
        ConfigManager::instance().save();
    }

    _server.send(200, "application/json", R"({"status":"ok"})");
}

void WebServerManager::handleApiSetLanguage() {
    AppSettings& cfg = ConfigManager::instance().get();

    if (_server.hasArg("lang")) {
        cfg.uiLanguage = (_server.arg("lang") == "en") ? 1 : 0;
        ConfigManager::instance().save();
    }

    _server.send(200, "application/json", R"({"status":"ok"})");
}

void WebServerManager::handleApiSave() {
    AppSettings& cfg = ConfigManager::instance().get();

    if (_server.hasArg("devName")) strncpy(cfg.deviceName, _server.arg("devName").c_str(), sizeof(cfg.deviceName));
    if (_server.hasArg("ssid") && _server.arg("ssid").length() > 0) strncpy(cfg.wifiSsid, _server.arg("ssid").c_str(), sizeof(cfg.wifiSsid));
    if (_server.hasArg("pass") && _server.arg("pass") != "******" && _server.arg("pass").length() > 0) {
        strncpy(cfg.wifiPassword, _server.arg("pass").c_str(), sizeof(cfg.wifiPassword));
    }
    if (_server.hasArg("tgToken") && _server.arg("tgToken") != "******" && _server.arg("tgToken").length() > 0) {
        strncpy(cfg.telegramToken, _server.arg("tgToken").c_str(), sizeof(cfg.telegramToken));
    }
    if (_server.hasArg("tgChat") && _server.arg("tgChat") != "******" && _server.arg("tgChat").length() > 0) {
        strncpy(cfg.telegramChatId, _server.arg("tgChat").c_str(), sizeof(cfg.telegramChatId));
    }
    if (_server.hasArg("otaUrl")) strncpy(cfg.otaServerUrl, _server.arg("otaUrl").c_str(), sizeof(cfg.otaServerUrl));
    if (_server.hasArg("otaAuto")) cfg.otaAutoCheckEnabled = (_server.arg("otaAuto") == "1" || _server.arg("otaAuto") == "true");
    if (_server.hasArg("otaInt")) cfg.otaCheckIntervalSec = (uint32_t)_server.arg("otaInt").toInt();

    if (_server.hasArg("scanSec")) cfg.scanIntervalSec = _server.arg("scanSec").toInt();
    if (_server.hasArg("coolSec")) cfg.minNotifyCooldownSec = _server.arg("coolSec").toInt();
    if (_server.hasArg("tolCm")) cfg.anomalyToleranceCm = _server.arg("tolCm").toInt();
    if (_server.hasArg("exMask")) cfg.excludedGatesMask = (uint16_t)_server.arg("exMask").toInt();
    if (_server.hasArg("lang")) cfg.uiLanguage = (_server.arg("lang") == "en") ? 1 : 0;
    if (_server.hasArg("snoozeEn")) cfg.enableBurstSnooze = (_server.arg("snoozeEn") == "1" || _server.arg("snoozeEn") == "true");
    if (_server.hasArg("snzCount")) cfg.burstAlertCount = _server.arg("snzCount").toInt();
    if (_server.hasArg("snzSec")) cfg.burstSnoozeSec = _server.arg("snzSec").toInt();

    ConfigManager::instance().save();

    _server.send(200, "text/plain", I18n::MSG_SAVED_REBOOTING);
    delay(1000);
    ESP.restart();
}

void WebServerManager::handleApiCalibrate() {
    MotionEngine::instance().triggerRecalibration();
    _server.send(200, "application/json", R"({"status":"ok","message":"Calibración iniciada"})");
}
