// main.cpp - Node B (Yolo:Bit): bom, quat, LED, IR. T06
#include "node_b.h"
#include <WiFi.h>
#include <esp_wifi.h>

void setup() {
    relay_begin();   // dau tien: relay ve TAT
    Serial.begin(115200);
    delay(300);
    Serial.printf("=== %s v%s ===\n", FW_TITLE, FW_VERSION);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    if (strcmp(WIFI_SSID, "TEN_WIFI_LAB") != 0) {
        WiFi.begin(WIFI_SSID, WIFI_PASS);
        for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] kenh %d (phai trung kenh Node A)\n", WiFi.channel());
    } else {
        WiFi.disconnect();
        esp_wifi_set_channel(WIFI_FALLBACK_CH, WIFI_SECOND_CHAN_NONE);
        Serial.printf("[WIFI] Khong vao duoc Wi-Fi -> kenh %d\n", WIFI_FALLBACK_CH);
    }
    espnow_begin();
    xTaskCreatePinnedToCore(task_relay, "relay", 3072, nullptr, 3, nullptr, 1);
    xTaskCreatePinnedToCore(task_espnow, "espnow", 4096, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(task_ir, "ir", 3072, nullptr, 1, nullptr, 1);
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }
