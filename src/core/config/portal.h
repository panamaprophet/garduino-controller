#pragma once

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <core/config/config.h>

namespace core {
    class ConfigPortal {
        private:
            Config& config;
            ESP8266WebServer server;
            DNSServer dns;

            bool isSaved = false;
            unsigned long lastActivity = 0;

            void onForm();
            void onSave();
            void onNotFound();

        public:
            ConfigPortal(Config& config);

            void run();
    };
}
