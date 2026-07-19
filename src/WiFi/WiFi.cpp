#include "WiFi/WiFi.h"

WiFiManager wm;

const char* customCSS = "<style>"
"h1{background:#FFDE00;color:#000;padding:15px;margin:-8px -8px 20px -8px;}"
"button{background:#FFDE00;color:#000;border:none;}"
"button:hover{background:#FFC700;}"
"</style>";

void resetWiFiSettings() {
    wm.resetSettings();
}

bool hasSavedWiFiCredentials() {
    return wm.getWiFiIsSaved();
}

bool connectToWiFi() {
    wm.setCustomHeadElement(customCSS);
    return wm.autoConnect("Flex Box");
}