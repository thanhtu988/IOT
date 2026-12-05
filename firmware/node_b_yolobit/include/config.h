// config.h - cau hinh Node B (T06)
#pragma once

#define FW_TITLE    "SI-Actuator"
#define FW_VERSION  "1.0.0"

#define STATUS_MS        5000   // gui trang thai cho Node A moi 5 s
#define IR_WATER_SEC     5
#define WIFI_FALLBACK_CH 1      // khong vao duoc Wi-Fi thi dung kenh nay (Node A cung phai vay)

// MAC Node A (YoloUNO). Toan 0 -> tu hoc tu goi dau tien Node A gui toi
#define NODE_A_MAC {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
