#include <Arduino.h>
#include <WiFi.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "../include/config.h"
#include "wifi_manager.h"
#include "camera.h"
#include "stream_server.h"

void setup() {
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // désactive le détecteur brownout

    Serial.begin(SERIAL_BAUD);
    Serial.setDebugOutput(false);
    delay(500);
    Serial.println("\n=== ESP32-CAM OnBoard ===");

    if (!camera_init()) {
        Serial.println("[FATAL] Caméra non disponible — redémarrage dans 5s");
        delay(5000);
        ESP.restart();
    }

    if (!wifi_connect()) {
        Serial.println("[FATAL] WiFi non disponible — redémarrage dans 5s");
        delay(5000);
        ESP.restart();
    }

    stream_server_start();

    Serial.printf("[OK] Stream disponible sur http://%s/\n",
                  WiFi.localIP().toString().c_str());
}

void loop() {
    delay(1);
}
