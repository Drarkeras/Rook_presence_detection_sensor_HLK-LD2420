#pragma once
#include <Arduino.h>

class OTAUpdater {
public:
    static OTAUpdater& instance();

    void begin();
    bool checkForUpdate(bool forceCheck = false);

private:
    OTAUpdater();
    bool isNewerVersion(const char* remoteVer, const char* localVer);
};
