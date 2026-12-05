// relay.cpp - task_relay: dong ngat bom, quat; tu tat; tu choi bom (muc 6.3); LED trang thai. T06
#include "node_b.h"
#include <Adafruit_NeoPixel.h>

static SemaphoreHandle_t mtx;
static bool pump = false, fan = false;
static uint32_t pump_off_at = 0;
static bool tank_ok = false, has_level = false;
static uint32_t level_ms = 0;
static float dist = NAN;
static uint8_t fault = FT_OK;
static Adafruit_NeoPixel *rgb = nullptr;

static void out(int pin, bool on, bool active_low) {
    if (pin < 0) return;
    digitalWrite(pin, (on ^ active_low) ? HIGH : LOW);
}

void relay_begin() {
    mtx = xSemaphoreCreateMutex();
    // ghi muc TAT truoc roi moi chuyen OUTPUT -> relay khong nha luc cap nguon / reset
    if (PIN_PUMP >= 0) { out(PIN_PUMP, false, PUMP_ACTIVE_LOW); pinMode(PIN_PUMP, OUTPUT); out(PIN_PUMP, false, PUMP_ACTIVE_LOW); }
    if (PIN_FAN >= 0)  { out(PIN_FAN, false, FAN_ACTIVE_LOW);   pinMode(PIN_FAN, OUTPUT);  out(PIN_FAN, false, FAN_ACTIVE_LOW); }
    if (PIN_PUMP < 0 || PIN_FAN < 0) Serial.println("[RELAY] CHUA KHAI BAO CHAN trong pins.h -> khong dieu khien tai");
    if (PIN_RGB >= 0) {
        rgb = new Adafruit_NeoPixel(RGB_COUNT, PIN_RGB, NEO_GRB + NEO_KHZ800);
        rgb->begin();
        rgb->clear();
        rgb->show();
    }
}

uint8_t relay_water(uint8_t sec, Src src) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    uint8_t r = si_pump_check(sec, tank_ok, has_level, millis(), level_ms);
    if (r == RS_OK) {
        sec = si_clamp_sec(sec);
        pump = true;
        pump_off_at = millis() + sec * 1000UL;
        out(PIN_PUMP, true, PUMP_ACTIVE_LOW);
    }
    xSemaphoreGive(mtx);
    if (r == RS_OK) Serial.printf("[RELAY] BOM %u s (nguon %d)\n", sec, src);
    else Serial.printf("[RELAY] TU CHOI bom: %s (nguon %d)\n", si_reason(r), src);
    espnow_notify();
    return r;
}

void relay_stop(Src src) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    bool was = pump;
    pump = false;
    out(PIN_PUMP, false, PUMP_ACTIVE_LOW);
    xSemaphoreGive(mtx);
    if (was) Serial.printf("[RELAY] TAT bom (nguon %d)\n", src);
    espnow_notify();
}

void relay_fan(bool on, Src src) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    bool ch = fan != on;
    fan = on;
    out(PIN_FAN, on, FAN_ACTIVE_LOW);
    xSemaphoreGive(mtx);
    if (ch) Serial.printf("[RELAY] Quat %s (nguon %d)\n", on ? "BAT" : "TAT", src);
    espnow_notify();
}

bool relay_pump() { return pump; }
bool relay_fan_state() { return fan; }
bool relay_tank_ok() { return tank_ok; }
float relay_dist() { return dist; }

void relay_set_level(bool ok, float d) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    tank_ok = ok;
    dist = d;
    has_level = !isnan(d);
    if (has_level) level_ms = millis();
    xSemaphoreGive(mtx);
}

void relay_set_fault(uint8_t f) { fault = f; }

static void led(uint8_t r, uint8_t g, uint8_t b) {
    if (!rgb) return;
    for (int i = 0; i < RGB_COUNT; i++) rgb->setPixelColor(i, rgb->Color(r, g, b));
    rgb->show();
}

void task_relay(void *) {
    int last = -1;
    for (;;) {
        // bo dem tu tat: moi lenh bom toi da PUMP_MAX_S
        if (pump && (int32_t)(millis() - pump_off_at) >= 0) {
            Serial.println("[RELAY] Het thoi gian bom -> tu tat");
            relay_stop(S_SAFE);
        }
        // bon can trong luc bom -> tat ngay
        if (pump && !tank_ok) {
            Serial.println("[RELAY] Bon can trong luc bom -> tat");
            relay_stop(S_SAFE);
        }
        int st = pump ? 1 : ((fault != FT_OK || !tank_ok) ? 2 : 0);
        if (st != last) {
            last = st;
            if (st == 1) led(0, 0, 80);        // xanh duong: dang bom
            else if (st == 2) led(80, 0, 0);   // do: loi
            else led(0, 80, 0);                // xanh la: binh thuong
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
