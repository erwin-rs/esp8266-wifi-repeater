#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <lwip/napt.h>
#include <lwip/dns.h>
#include "config_storage.h"
#include "web_portal.h"

extern "C" {
#include "user_interface.h"
}

#define STATUS_LED LED_BUILTIN

ESP8266WebServer server(80);
DNSServer dnsServer;
RepeaterConfig currentConfig;

bool naptActive = false;
bool isSetupMode = true;
unsigned long lastBlink = 0;
bool ledState = false;
unsigned long scheduledReboot = 0;
int lockedChannel = 1;

void setLed(bool on) {
    digitalWrite(STATUS_LED, on ? LOW : HIGH);
}

void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

void handleScan() {
    Serial.println(F("[HTTP] Scan requested"));
    int n = WiFi.scanNetworks();
    String json = "[";
    for (int i = 0; i < n; ++i) {
        if (i > 0) json += ",";
        json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + ",\"enc\":" + String(WiFi.encryptionType(i) == ENC_TYPE_NONE ? "false" : "true") + "}";
    }
    json += "]";
    server.send(200, "application/json", json);
}

void handleStatus() {
    int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
    int sig = (rssi <= -100) ? 0 : (rssi >= -50 ? 100 : 2 * (rssi + 100));
    String json = "{";
    json += "\"sta_connected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
    json += "\"sta_ssid\":\"" + String(currentConfig.sta_ssid) + "\",";
    json += "\"sta_ip\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "0.0.0.0") + "\",";
    json += "\"rssi\":" + String(rssi) + ",";
    json += "\"signal_pct\":" + String(sig) + ",";
    json += "\"channel\":" + String(WiFi.channel()) + ",";
    json += "\"ap_ssid\":\"" + String(currentConfig.ap_ssid[0] ? currentConfig.ap_ssid : "ESP8266-Repeater-Setup") + "\",";
    json += "\"ap_clients\":" + String(WiFi.softAPgetStationNum()) + ",";
    json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
    json += "\"uptime_s\":" + String(millis() / 1000);
    json += "}";
    server.send(200, "application/json", json);
}

void handleSave() {
    String body = server.arg("plain");
    RepeaterConfig newCfg;
    memset(&newCfg, 0, sizeof(newCfg));

    auto getVal = [&](const String &key, char *out, size_t maxLen) {
        if (server.hasArg(key)) {
            strncpy(out, server.arg(key).c_str(), maxLen - 1);
            return;
        }
        int k = body.indexOf("\"" + key + "\"");
        if (k != -1) {
            int c = body.indexOf(':', k);
            int q1 = body.indexOf('"', c);
            int q2 = body.indexOf('"', q1 + 1);
            if (q1 != -1 && q2 != -1) {
                String v = body.substring(q1 + 1, q2);
                strncpy(out, v.c_str(), maxLen - 1);
            }
        }
    };

    getVal("sta_ssid", newCfg.sta_ssid, sizeof(newCfg.sta_ssid));
    getVal("sta_pass", newCfg.sta_pass, sizeof(newCfg.sta_pass));
    getVal("ap_ssid", newCfg.ap_ssid, sizeof(newCfg.ap_ssid));
    getVal("ap_pass", newCfg.ap_pass, sizeof(newCfg.ap_pass));

    if (strlen(newCfg.sta_ssid) == 0 || strlen(newCfg.ap_ssid) == 0) {
        server.send(400, "text/plain", "Campos requeridos vacios");
        return;
    }

    ConfigStorage::save(newCfg);
    server.send(200, "text/plain", "OK");
    Serial.println(F("[CONFIG] Saved. Restarting in 1s..."));
    scheduledReboot = millis() + 1000;
}

void handleReset() {
    ConfigStorage::clear();
    server.send(200, "text/plain", "Reset OK");
    Serial.println(F("[CONFIG] Reset. Restarting in 1s..."));
    scheduledReboot = millis() + 1000;
}

void handleReboot() {
    server.send(200, "text/plain", "Rebooting");
    scheduledReboot = millis() + 500;
}

void applyLowLatencyTuning() {
    // 1. Force hardware sleep OFF at SDK level
    wifi_set_sleep_type(NONE_SLEEP_T);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);

    // 2. Maximize RF output power
    WiFi.setOutputPower(20.5f);

    // 3. Set DTIM and Beacon parameters for minimal delivery latency
    struct softap_config ap_conf;
    wifi_softap_get_config(&ap_conf);
    ap_conf.beacon_interval = 100; // 100ms beacon interval
    wifi_softap_set_config_current(&ap_conf);
}

void setup() {
    Serial.begin(115200);
    delay(200);
    pinMode(STATUS_LED, OUTPUT);
    setLed(false);

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F(" ESP8266 Low-Latency Turbo Repeater     "));
    Serial.println(F("========================================"));

    ConfigStorage::begin();
    bool hasConfig = ConfigStorage::load(currentConfig);

    IPAddress apIP(192, 168, 4, 1);
    IPAddress netMsk(255, 255, 255, 0);

    if (hasConfig) {
        Serial.printf("[BOOT] Starting Low-Latency Repeater: STA='%s' -> AP='%s'\n", currentConfig.sta_ssid, currentConfig.ap_ssid);
        isSetupMode = false;
        WiFi.mode(WIFI_AP_STA);
        applyLowLatencyTuning();

        WiFi.softAPConfig(apIP, apIP, netMsk);
        if (strlen(currentConfig.ap_pass) >= 8) {
            WiFi.softAP(currentConfig.ap_ssid, currentConfig.ap_pass);
        } else {
            WiFi.softAP(currentConfig.ap_ssid);
        }
        WiFi.begin(currentConfig.sta_ssid, currentConfig.sta_pass);
    } else {
        Serial.println(F("[BOOT] Mode Setup: SSID 'ESP8266-Repeater-Setup'"));
        isSetupMode = true;
        WiFi.mode(WIFI_AP);
        applyLowLatencyTuning();

        WiFi.softAPConfig(apIP, apIP, netMsk);
        WiFi.softAP("ESP8266-Repeater-Setup");
        dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
        dnsServer.start(53, "*", apIP);
    }

    server.on("/", HTTP_GET, handleRoot);
    server.on("/scan", HTTP_GET, handleScan);
    server.on("/status", HTTP_GET, handleStatus);
    server.on("/save", HTTP_POST, handleSave);
    server.on("/reset", HTTP_POST, handleReset);
    server.on("/reboot", HTTP_POST, handleReboot);

    server.on("/generate_204", HTTP_GET, []() {
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/plain", "");
    });
    server.on("/hotspot-detect.html", HTTP_GET, []() {
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/plain", "");
    });
    server.onNotFound([]() {
        String host = server.hostHeader();
        if (host.length() > 0 && !host.startsWith("192.168.4.1")) {
            server.sendHeader("Location", "http://192.168.4.1/", true);
            server.send(302, "text/plain", "");
        } else {
            server.send(404, "text/plain", "Not Found");
        }
    });

    server.begin();
    Serial.println(F("[BOOT] Ready at http://192.168.4.1"));
}

void loop() {
    server.handleClient();
    
    if (isSetupMode) {
        dnsServer.processNextRequest();
    }

    unsigned long now = millis();

    if (!isSetupMode) {
        if (WiFi.status() == WL_CONNECTED) {
            if (!naptActive) {
                int ch = WiFi.channel();
                Serial.printf("[WIFI] Connected! WAN IP: %s on Channel %d\n", WiFi.localIP().toString().c_str(), ch);
                
                // Align SoftAP to exact same radio channel as upstream router to eliminate channel-switching hopping
                if (ch != lockedChannel && ch > 0) {
                    lockedChannel = ch;
                    IPAddress apIP(192, 168, 4, 1);
                    IPAddress netMsk(255, 255, 255, 0);
                    WiFi.softAPConfig(apIP, apIP, netMsk);
                    if (strlen(currentConfig.ap_pass) >= 8) {
                        WiFi.softAP(currentConfig.ap_ssid, currentConfig.ap_pass, lockedChannel);
                    } else {
                        WiFi.softAP(currentConfig.ap_ssid, "", lockedChannel);
                    }
                    Serial.printf("[WIFI] SoftAP locked to synchronized Channel %d (zero hopping latency)\n", lockedChannel);
                }

                err_t ret = ip_napt_init(1000, 32);
                if (ret == ERR_OK) {
                    ret = ip_napt_enable_no(SOFTAP_IF, 1);
                    if (ret == ERR_OK) {
                        naptActive = true;
                        Serial.println(F("[NAPT] 160MHz LwIP NAPT active and forwarding packets!"));
                    }
                }
                auto& dhcp = WiFi.softAPDhcpServer();
                dhcp.setDns(WiFi.dnsIP(0));
            }
            setLed((now % 2000) < 1900);
        } else {
            naptActive = false;
            if (now - lastBlink > 400) {
                ledState = !ledState;
                setLed(ledState);
                lastBlink = now;
            }
        }
    } else {
        if (now - lastBlink > 150) {
            ledState = !ledState;
            setLed(ledState);
            lastBlink = now;
        }
    }

    if (scheduledReboot > 0 && now >= scheduledReboot) {
        Serial.println(F("[SYSTEM] Restarting..."));
        ESP.restart();
    }

    // Zero delay for immediate packet processing
    yield();
}
