#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <DNSServer.h>

class WebServerManager {
public:
    static WebServerManager& instance();

    void beginCaptivePortal();
    void beginStationDashboard();
    void update();

private:
    WebServerManager();
    WebServer _server;
    DNSServer _dnsServer;
    bool _isCaptivePortal = false;

    void handleCaptivePortalHtml();
    void handleDashboardSkeleton();
    void handleApiStatus();
    void handleApiConfig();
    void handleApiUpdates();
    void handleApiCheckUpdate();
    void handleApiGateMask();
    void handleApiSetLanguage();
    void handleApiSave();
    void handleApiCalibrate();
};
