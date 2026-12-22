#include <core/config/portal.h>
#include <core/logger/logger.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

namespace {
    constexpr const char* ACCESS_POINT = "garduino-setup";
    constexpr unsigned long TIMEOUT_MS = 3 * 60 * 1000;
    constexpr unsigned long RESTART_DELAY_MS = 500;
    constexpr uint16_t DNS_PORT = 53;
    constexpr uint16_t HTTP_PORT = 80;

    constexpr const char PAGE[] PROGMEM = R"(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Garduino</title>
<style>
html, body { height: 100%; margin: 0; font-family: ui-sans-serif, system-ui, sans-serif; }
form { display: flex; flex-direction: column; justify-content: center; gap: 16px; box-sizing: border-box; height: 100%; max-width: 384px; margin: 0 auto; padding: 16px; }
input, button { box-sizing: border-box; width: 100%; padding: 10px; border: none; border-radius: 8px; font: inherit; font-size: 14px; line-height: 20px; }
input { background: #f1f5f9; color: #1e293b; box-shadow: inset 0 1px rgb(0 0 0 / 0.05); outline: none; }
input:focus { box-shadow: 0 0 0 2px #10b981; }
button { background: #10b981; color: #fff; font-weight: 500; cursor: pointer; }
button:hover { background: #059669; }
</style>
</head>
<body>
<form method="post" action="/">
<input name="ssid" value="%SSID%" placeholder="Wi-Fi network" maxlength="32" required>
<input name="password" type="password" placeholder="Password" maxlength="63" autocomplete="current-password">
<button>Save and reboot</button>
</form>
</body>
</html>
)";
}

core::ConfigPortal::ConfigPortal(Config& config): config(config), server(HTTP_PORT) {
    server.on("/", HTTP_GET, [this]() { onForm(); });
    server.on("/", HTTP_POST, [this]() { onSave(); });
    server.onNotFound([this]() { onNotFound(); });
}

void core::ConfigPortal::run() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ACCESS_POINT);

    dns.start(DNS_PORT, "*", WiFi.softAPIP());
    server.begin();

    Logger::info("config-portal", "started %s at %s", ACCESS_POINT, WiFi.softAPIP().toString().c_str());

    lastActivity = millis();

    while (!isSaved && millis() - lastActivity < TIMEOUT_MS) {
        dns.processNextRequest();
        server.handleClient();
        yield();
    }

    if (!isSaved) {
        Logger::info("config-portal", "timeout");
    }

    Logger::info("config-portal", "restarting...");

    delay(RESTART_DELAY_MS);
    ESP.restart();
}

void core::ConfigPortal::onForm() {
    lastActivity = millis();

    String ssid;

    for (auto* c = config.ssid; *c; c++) {
        switch (*c) {
            case '&': ssid += "&amp;"; break;
            case '<': ssid += "&lt;"; break;
            case '>': ssid += "&gt;"; break;
            case '"': ssid += "&quot;"; break;
            default: ssid += *c;
        }
    }

    String page = FPSTR(PAGE);
    page.replace("%SSID%", ssid);

    server.send(200, "text/html", page);
}

void core::ConfigPortal::onSave() {
    auto ssid = server.arg("ssid");
    auto password = server.arg("password");

    if (ssid.isEmpty() || ssid.length() >= sizeof(config.ssid) || password.length() >= sizeof(config.password)) {
        server.send(400, "text/plain", "invalid network name or password");
        return;
    }

    strlcpy(config.ssid, ssid.c_str(), sizeof(config.ssid));
    strlcpy(config.password, password.c_str(), sizeof(config.password));

    config.save();

    Logger::info("config-portal", "saved wifi %s", config.ssid);

    server.send(200, "text/plain", "saved, rebooting");

    isSaved = true;
}

void core::ConfigPortal::onNotFound() {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302);
}
