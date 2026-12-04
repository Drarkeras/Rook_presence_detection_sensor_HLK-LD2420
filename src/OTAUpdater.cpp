#include "OTAUpdater.h"
#include "ConfigManager.h"
#include "TelegramNotifier.h"
#include "I18n.h"
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include <Update.h>
#include <ArduinoJson.h>

namespace {
String formatBootSeconds(uint32_t seconds) {
    uint32_t hh = seconds / 3600UL;
    uint32_t mm = (seconds % 3600UL) / 60UL;
    uint32_t ss = seconds % 60UL;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (unsigned long)hh, (unsigned long)mm, (unsigned long)ss);
    return String(buf);
}

String formatOtaEvent(const char* status, const char* version, const String& detail = String()) {
    String line = "[OTA] " + String(status);
    if (version != nullptr && strlen(version) > 0) {
        line += " " + String(version);
    }
    if (detail.length() > 0) {
        line += " - " + detail;
    }
    line += " (uptime " + formatBootSeconds(millis() / 1000UL) + ")";
    return line;
}
}

OTAUpdater& OTAUpdater::instance() {
    static OTAUpdater inst;
    return inst;
}

OTAUpdater::OTAUpdater() {}

void OTAUpdater::begin() {
    httpUpdate.rebootOnUpdate(true);
    httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
}

bool OTAUpdater::isNewerVersion(const char* remoteVer, const char* localVer) {
    int rMaj = 0, rMin = 0, rPat = 0;
    int lMaj = 0, lMin = 0, lPat = 0;
    sscanf(remoteVer, "%d.%d.%d", &rMaj, &rMin, &rPat);
    sscanf(localVer, "%d.%d.%d", &lMaj, &lMin, &lPat);

    if (rMaj > lMaj) return true;
    if (rMaj == lMaj && rMin > lMin) return true;
    if (rMaj == lMaj && rMin == lMin && rPat > lPat) return true;
    return false;
}

bool OTAUpdater::checkForUpdate(bool forceCheck) {
    AppSettings& cfg = ConfigManager::instance().get();
    String localVersion = String(ConfigManager::instance().getInstalledFirmwareVersion());

    if (!forceCheck && !cfg.otaAutoCheckEnabled) {
        return false;
    }

    if (strlen(cfg.otaServerUrl) == 0) {
        Serial.println("[OTA] URL de servidor OTA vacía. Omitiendo comprobación.");
        return false;
    }

    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    ConfigManager::instance().setLastOtaCheck(millis() / 1000UL);
    Serial.printf("[OTA] Consultando manifiesto en: %s\n", cfg.otaServerUrl);

    HTTPClient http;
    http.begin(cfg.otaServerUrl);
    http.setTimeout(7000);

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[OTA] Error consultando version.json. Código HTTP: %d\n", httpCode);
        ConfigManager::instance().appendOtaLog(formatOtaEvent("check failed", nullptr, "HTTP " + String(httpCode)));
        http.end();
        return false;
    }

    String payload = http.getString();
    http.end();

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err) {
        Serial.printf("[OTA] Error parseando JSON: %s\n", err.c_str());
        ConfigManager::instance().appendOtaLog(formatOtaEvent("check failed", nullptr, "JSON invalid"));
        return false;
    }

    const char* remoteVersion = doc["version"];
    const char* binaryUrl = doc["bin_url"];

    if (!remoteVersion || !binaryUrl) {
        Serial.println("[OTA] Campos 'version' o 'bin_url' ausentes en version.json");
        ConfigManager::instance().appendOtaLog(formatOtaEvent("check failed", nullptr, "missing fields"));
        return false;
    }

    Serial.printf("[OTA] Versión local: %s | Versión remota: %s\n", localVersion.c_str(), remoteVersion);

    if (isNewerVersion(remoteVersion, localVersion.c_str())) {
        Serial.println("[OTA] ¡Nueva versión disponible! Iniciando actualización OTA...");
        ConfigManager::instance().appendOtaLog(formatOtaEvent("update detected", remoteVersion, "current v" + localVersion));

        TelegramNotifier::instance().sendFormatted(
            I18n::TG_OTA_AVAILABLE_FMT,
            cfg.deviceName,
            remoteVersion
        );

        HTTPClient httpBin;
        WiFiClientSecure* secureClient = nullptr;
        WiFiClient* plainClient = nullptr;

        if (String(binaryUrl).startsWith("https://")) {
            secureClient = new WiFiClientSecure();
            secureClient->setInsecure();
            secureClient->setTimeout(30000);
            httpBin.begin(*secureClient, binaryUrl);
        } else {
            plainClient = new WiFiClient();
            plainClient->setTimeout(30000);
            httpBin.begin(*plainClient, binaryUrl);
        }

        httpBin.setTimeout(30000);
        httpBin.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

        int code = httpBin.GET();
        if (code != HTTP_CODE_OK) {
            Serial.printf("[OTA] Error descargando binario (%d) desde %s\n", code, binaryUrl);
            ConfigManager::instance().appendOtaLog(formatOtaEvent("update failed", remoteVersion, "download HTTP " + String(code)));
            httpBin.end();
            delete secureClient;
            delete plainClient;
            return false;
        }

        int contentLength = httpBin.getSize();
        if (contentLength <= 0) {
            contentLength = UPDATE_SIZE_UNKNOWN;
        }

        if (!Update.begin(contentLength)) {
            Serial.printf("[OTA] No se pudo preparar la actualización. Error: %s\n", Update.errorString());
            ConfigManager::instance().appendOtaLog(formatOtaEvent("update failed", remoteVersion, "begin " + String(Update.errorString())));
            httpBin.end();
            delete secureClient;
            delete plainClient;
            return false;
        }

        unsigned long total = 0;
        uint8_t buffer[512];
        WiFiClient* clientStream = httpBin.getStreamPtr();

        while (contentLength == UPDATE_SIZE_UNKNOWN ? (clientStream->connected() || clientStream->available())
                                                    : (total < (unsigned long)contentLength)) {
            if (clientStream->available() <= 0) {
                if (!clientStream->connected()) {
                    break;
                }
                delay(10);
                continue;
            }

            int bytesToRead = min((int)sizeof(buffer), clientStream->available());
            int bytesRead = clientStream->read(buffer, bytesToRead);
            if (bytesRead <= 0) {
                if (!clientStream->connected()) {
                    break;
                }
                delay(10);
                continue;
            }

            size_t written = Update.write(buffer, bytesRead);
            if (written != (size_t)bytesRead) {
                Serial.println("[OTA] Error escribiendo en la partición de actualización.");
                Update.abort();
                ConfigManager::instance().appendOtaLog(formatOtaEvent("update failed", remoteVersion, "write error"));
                httpBin.end();
                delete secureClient;
                delete plainClient;
                return false;
            }

            total += written;
            if (contentLength != UPDATE_SIZE_UNKNOWN) {
                Serial.printf("[OTA] Descargando firmware: %lu/%d bytes\n", total, contentLength);
            }
        }

        if ((contentLength != UPDATE_SIZE_UNKNOWN) && (total != (unsigned long)contentLength)) {
            Serial.printf("[OTA] Descarga incompleta: %lu/%d bytes\n", total, contentLength);
            Update.abort();
            ConfigManager::instance().appendOtaLog(formatOtaEvent("update failed", remoteVersion, "download incomplete"));
            httpBin.end();
            delete secureClient;
            delete plainClient;
            return false;
        }

        if (!Update.end(true)) {
            Serial.printf("[OTA] Error finalizando actualización. Error: %s\n", Update.errorString());
            ConfigManager::instance().appendOtaLog(formatOtaEvent("update failed", remoteVersion, "end " + String(Update.errorString())));
            httpBin.end();
            delete secureClient;
            delete plainClient;
            return false;
        }

        ConfigManager::instance().setInstalledFirmwareVersion(remoteVersion);
        ConfigManager::instance().setLastSuccessfulOtaVersion(remoteVersion);
        ConfigManager::instance().appendOtaLog(formatOtaEvent("update success", remoteVersion, "installed"));

        Serial.println("[OTA] Actualización completada con éxito. Reiniciando...");
        httpBin.end();
        delete secureClient;
        delete plainClient;
        return true;
    }

    Serial.println("[OTA] El firmware está en su última versión.");
    return false;
}
