#include <core/config/config.h>

namespace {
    constexpr const char* CONFIG_PATH = "config.json";
}

core::Config::Config() {
    LittleFS.begin();

    auto file = LittleFS.open(CONFIG_PATH, "r");
    auto size = file.size();

    char config[size];

    file.readBytes(config, size);
    file.close();

    JsonDocument json;
    deserializeJson(json, config);

    strcpy(controllerId, json["controllerId"]);
    strcpy(host, json["host"]);

    strcpy(ssid, json["wifi"]["ssid"]);
    strcpy(password, json["wifi"]["password"]);

    pinFan = json["pins"]["fan"].as<int>();
    pinLight = json["pins"]["light"].as<int>();
    pinSensor = json["pins"]["sensor"].as<int>();

    json.clear();
};

void core::Config::save() {
    JsonDocument json;

    json["controllerId"] = controllerId;
    json["host"] = host;

    json["wifi"]["ssid"] = ssid;
    json["wifi"]["password"] = password;

    json["pins"]["fan"] = pinFan;
    json["pins"]["light"] = pinLight;
    json["pins"]["sensor"] = pinSensor;

    auto file = LittleFS.open(CONFIG_PATH, "w");
    serializeJson(json, file);
    file.close();
}
