// node_b.h - khai bao chung cua Node B (T06)
#pragma once
#include <Arduino.h>
#include "pins.h"
#include "config.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
#include "si_protocol.h"

enum Src { S_ESPNOW = 0, S_IR = 1, S_SAFE = 2 };

// relay.cpp
void relay_begin();
void task_relay(void *);
uint8_t relay_water(uint8_t sec, Src src);   // tra ve RS_*
void relay_stop(Src src);
void relay_fan(bool on, Src src);
bool relay_pump();
bool relay_fan_state();
void relay_set_level(bool tank_ok, float dist_mm);
void relay_set_fault(uint8_t f);
bool relay_tank_ok();
float relay_dist();

// espnow_b.cpp
void espnow_begin();
void task_espnow(void *);
void espnow_notify();   // trang thai doi -> gui ngay cho Node A

// ir.cpp
void task_ir(void *);
