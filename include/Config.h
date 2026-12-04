#pragma once
#include <Arduino.h>

#define PIN_RADAR_RX      16
#define PIN_RADAR_TX      17
#define PIN_RADAR_OT2      4
#define PIN_FACTORY_RESET  0

#define RADAR_UART_BAUDRATE 115200

#define TOTAL_GATES            16
#define GATE_SIZE_CM           70
#define MAX_MEASURABLE_CM      1120

#define CALIB_WAIT_TIME_MS     30000
#define CALIB_SAMPLE_TIME_MS   10000
#define FACTORY_RESET_HOLD_MS  5000

#define CURRENT_FIRMWARE_VER   "1.0.0"

struct AppSettings {
    char deviceName[40];
    char wifiSsid[40];
    char wifiPassword[64];
    char telegramToken[64];
    char telegramChatId[32];
    char otaServerUrl[128];
    bool otaAutoCheckEnabled;
    uint32_t otaCheckIntervalSec;

    uint16_t scanIntervalSec;
    uint16_t minNotifyCooldownSec;
    uint16_t anomalyToleranceCm;
    uint16_t excludedGatesMask;
    uint8_t uiLanguage;

    bool enableBurstSnooze;
    uint16_t burstAlertCount;
    uint16_t burstSnoozeSec;
};
