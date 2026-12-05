// Relay bom, quat; bao ve bom khong phu thuoc Gateway hay Internet (F02, F08)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "actuator.h"
#include "pins.h"
#include "si_protocol.h"

static SemaphoreHandle_t m;
static bool pump = false, fan = false;
static bool tankOk = false, haveLevel = false;
static uint32_t pumpAt, pumpMs, levelAt;

static void lock()   { xSemaphoreTake(m, portMAX_DELAY); }
static void unlock() { xSemaphoreGive(m); }

static bool stale() {
  return !haveLevel || millis() - levelAt > LEVEL_TIMEOUT_MS;
}

static void off(const char *why) {
  digitalWrite(PIN_PUMP, RELAY_OFF);
  if (pump) Serial.printf("TAT bom (%s)\n", why);
  pump = false;
}

void actInit() {
  pinMode(PIN_PUMP, OUTPUT);         // tat relay ngay khi khoi dong
  digitalWrite(PIN_PUMP, RELAY_OFF);
  pinMode(PIN_FAN, OUTPUT);
  digitalWrite(PIN_FAN, RELAY_OFF);
  m = xSemaphoreCreateMutex();
}

void actLevel(bool ok) {
  lock();
  tankOk = ok;
  haveLevel = true;
  levelAt = millis();
  unlock();
}

uint8_t actPumpOn(int sec) {
  uint8_t r = RS_OK;
  lock();
  if (sec <= 0)       r = RS_BADCMD;
  else if (stale())   r = RS_STALE;
  else if (!tankOk)   r = RS_EMPTY;
  else if (pump)      r = RS_BUSY;     // khong cho keo dai them
  else {
    if (sec > PUMP_MAX_S) sec = PUMP_MAX_S;
    pump = true;
    pumpAt = millis();
    pumpMs = sec * 1000UL;
    digitalWrite(PIN_PUMP, RELAY_ON);
    Serial.printf("BAT bom %d s\n", sec);
  }
  unlock();
  if (r != RS_OK) Serial.printf("Tu choi bom: %s\n", siReason(r));
  return r;
}

void actPumpOff() {
  lock();
  off("lenh dung");
  unlock();
}

void actFan(bool on) {
  lock();
  fan = on;
  digitalWrite(PIN_FAN, on ? RELAY_ON : RELAY_OFF);
  unlock();
  Serial.printf("Quat %s\n", on ? "BAT" : "TAT");
}

void actTick() {
  lock();
  if (pump) {
    if (millis() - pumpAt >= pumpMs) off("het gio");
    else if (!tankOk)                off("bon can");
    else if (stale())                off("mat so muc nuoc");
  }
  // mat Node A qua 30 s thi tat ca quat: lenh tat co the khong toi duoc
  if (fan && stale()) {
    fan = false;
    digitalWrite(PIN_FAN, RELAY_OFF);
    Serial.println("Quat TAT (mat lien lac Node A)");
  }
  unlock();
}

bool actPump()     { return pump; }
bool actFanState() { return fan; }
bool actTankBad()  { return stale() || !tankOk; }
