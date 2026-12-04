#pragma once
#include <Arduino.h>
#include <WiFiClientSecure.h>

class TelegramNotifier {
public:
    static TelegramNotifier& instance();

    void begin();
    bool send(const char* message);
    bool sendFormatted(const char* format, ...);

private:
    TelegramNotifier();
    WiFiClientSecure _secureClient;
};
