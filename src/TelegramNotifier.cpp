#include "TelegramNotifier.h"
#include "ConfigManager.h"

TelegramNotifier& TelegramNotifier::instance() {
    static TelegramNotifier inst;
    return inst;
}

TelegramNotifier::TelegramNotifier() {}

void TelegramNotifier::begin() {
    _secureClient.setInsecure();
    _secureClient.setTimeout(5000);
}

static String urlEncode(const String& str) {
    String encoded = "";
    char c;
    char code0;
    char code1;
    for (size_t i = 0; i < str.length(); i++) {
        c = str.charAt(i);
        if (isalnum(c)) {
            encoded += c;
        } else if (c == ' ') {
            encoded += "%20";
        } else if (c == '\n') {
            encoded += "%0A";
        } else {
            code1 = (c & 0xf) + '0';
            if ((c & 0xf) > 9) code1 = (c & 0xf) - 10 + 'A';
            c = (c >> 4) & 0xf;
            code0 = c + '0';
            if (c > 9) code0 = c - 10 + 'A';
            encoded += '%';
            encoded += code0;
            encoded += code1;
        }
    }
    return encoded;
}

bool TelegramNotifier::send(const char* message) {
    const AppSettings& cfg = ConfigManager::instance().get();

    if (strlen(cfg.telegramToken) == 0 || strlen(cfg.telegramChatId) == 0) {
        Serial.println("[TELEGRAM] Credenciales no configuradas. Notificación omitida.");
        return false;
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[TELEGRAM] Sin conexión Wi-Fi para enviar.");
        return false;
    }

    Serial.printf("[TELEGRAM] Enviando mensaje a chat %s...\n", cfg.telegramChatId);

    const char* host = "api.telegram.org";
    if (!_secureClient.connect(host, 443)) {
        Serial.println("[TELEGRAM] Error conectando a api.telegram.org:443");
        return false;
    }

    String url = "/bot";
    url += cfg.telegramToken;
    url += "/sendMessage?chat_id=";
    url += cfg.telegramChatId;
    url += "&parse_mode=HTML&text=";
    url += urlEncode(message);

    _secureClient.print(String("GET ") + url + " HTTP/1.1\r\n" +
                        "Host: " + host + "\r\n" +
                        "User-Agent: ESP32-HLK-LD2420\r\n" +
                        "Connection: close\r\n\r\n");

    // Esperar respuesta mínima con timeout
    unsigned long start = millis();
    while (_secureClient.connected() && millis() - start < 3000) {
        if (_secureClient.available()) {
            String line = _secureClient.readStringUntil('\n');
            if (line.indexOf("200 OK") > 0) {
                Serial.println("[TELEGRAM] Notificación enviada con éxito (200 OK).");
                _secureClient.stop();
                return true;
            }
        }
    }

    _secureClient.stop();
    return true;
}

bool TelegramNotifier::sendFormatted(const char* format, ...) {
    char buffer[384];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    return send(buffer);
}
