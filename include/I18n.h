#pragma once
#include <Arduino.h>

namespace I18n {
    #define LANG_ES

    #ifdef LANG_ES
    constexpr const char* TG_CONNECTED_WAIT_FMT = 
        "🟢<b>[%s]</b>\nDispositivo conectado. Por favor, despeje la habitación. La calibración comenzará en %d segundos.";
    constexpr const char* TG_CALIB_DONE_FMT = 
        "✅<b>[%s]</b>\nCalibración completada. Distancia base: %d cm (Gate %d). Monitoreo activo.";
    constexpr const char* TG_ALERT_MOTION_FMT = 
        "⚠️ <b>[%s]</b>\n<b>¡Alerta de Movimiento!</b> Detectado cambio a %d cm (Gate %d, dif: %d cm).";
    constexpr const char* TG_BURST_SNOOZE_FMT = 
        "🔕 <b>[%s]</b>\nAlertas silenciadas temporalmente por %d min por actividad continua persistente.";
    constexpr const char* TG_OTA_AVAILABLE_FMT = 
        "🔄 <b>[%s]</b>\nNueva versión encontrada (%s). Descargando la actualización...";

    constexpr const char* AP_SSID_NAME = "Configurar-detector-presencia-rook";
    constexpr const char* WEB_TITLE = "Configuración inicial del detector de presencia Rook";
    constexpr const char* MSG_SAVED_REBOOTING = "Configuración guardada. Reiniciando dispositivo...";

    constexpr const char* LOG_BOOT_BANNER = "[SISTEMA] Radar HLK-LD2420 Iniciado";
    constexpr const char* LOG_NVS_OK = "[NVS] Parámetros cargados desde NVS.";
    constexpr const char* LOG_NVS_CLEARED = "[NVS] Memoria NVS borrada por Reset de Fábrica.";
    constexpr const char* LOG_WIFI_CONNECTING = "[WIFI] Conectando a SSID: ";
    constexpr const char* LOG_WIFI_CONNECTED = "[WIFI] Conexión establecida. IP: ";
    constexpr const char* LOG_AP_STARTED = "[WIFI] Modo AP iniciado. IP: 192.168.4.1";
    constexpr const char* LOG_CALIB_START = "[CALIB] Iniciando ventana de calibración de fondo...";
    constexpr const char* LOG_CALIB_END = "[CALIB] Calibración terminada. Distancia base: ";
    constexpr const char* LOG_ANOMALY = "[RADAR] Posible anomalía: %d cm (Base: %d cm, Gate: %d)";
    constexpr const char* LOG_CONFIRMED_ALERT = "[ALERTA] ¡Presencia confirmada tras 3 comprobaciones consecutivas!";
    #else
    constexpr const char* TG_CONNECTED_WAIT_FMT = 
        "🟢 <b>[%s]</b>\nDevice connected. Please clear the room. Calibration will begin in %d seconds.";
    constexpr const char* TG_CALIB_DONE_FMT = 
        "✅ <b>[%s]</b>\nCalibration completed. Baseline: %d cm (Gate %d). Active monitoring.";
    constexpr const char* TG_ALERT_MOTION_FMT = 
        "⚠️ <b>[%s]</b>\n<b>Motion Alert!</b> Detected change at %d cm (Gate %d, diff: %d cm).";
    constexpr const char* TG_BURST_SNOOZE_FMT = 
        "🔕 <b>[%s]</b>\nAlerts snoozed for %d min due to continuous presence.";
    constexpr const char* TG_OTA_AVAILABLE_FMT = 
        "🔄 <b>[%s]</b>\nNew version available (%s). Downloading update...";

    constexpr const char* AP_SSID_NAME = "Rook-presence-detector-setup";
    constexpr const char* WEB_TITLE = "Rook Presence Detector Initial Setup";
    constexpr const char* MSG_SAVED_REBOOTING = "Settings saved. Rebooting device...";

    constexpr const char* LOG_BOOT_BANNER = "[SYSTEM] HLK-LD2420 Radar Initialized";
    constexpr const char* LOG_NVS_OK = "[NVS] Settings loaded from NVS.";
    constexpr const char* LOG_NVS_CLEARED = "[NVS] NVS wiped by Factory Reset button.";
    constexpr const char* LOG_WIFI_CONNECTING = "[WIFI] Connecting to SSID: ";
    constexpr const char* LOG_WIFI_CONNECTED = "[WIFI] Connected. IP: ";
    constexpr const char* LOG_AP_STARTED = "[WIFI] AP Mode started. IP: 192.168.4.1";
    constexpr const char* LOG_CALIB_START = "[CALIB] Starting background sample window...";
    constexpr const char* LOG_CALIB_END = "[CALIB] Calibration done. Baseline: ";
    constexpr const char* LOG_ANOMALY = "[RADAR] Possible anomaly: %d cm (Base: %d cm, Gate: %d)";
    constexpr const char* LOG_CONFIRMED_ALERT = "[ALERT] Presence confirmed after 3 consecutive checks!";
    #endif
}
