// pins.h - chan cua Yolo:Bit (Node B). Tach rieng khoi phan logic (dac ta 7.2)
// CHUA CO bang cong P -> GPIO cua Yolo:Bit. Do bang tools/do_chan roi dien so GPIO vao day
// va ghi lai vao docs/wiring.md. De -1: firmware KHONG dieu khien chan do (an toan khi chua do).
#pragma once

#define PIN_PUMP   -1   // relay bom   (cong P? cua mach mo rong)
#define PIN_FAN    -1   // relay quat hoac module quat Grove
#define PIN_RGB    -1   // module LED RGB cua kit (WS2812)
#define PIN_IR     -1   // IR receiver

#define RGB_COUNT  4    // so LED tren module, dem tren module that

// Muc kich relay. Relay kit OhStem kich muc CAO -> 0. Relay kich muc thap thi doi thanh 1
#define PUMP_ACTIVE_LOW 0
#define FAN_ACTIVE_LOW  0

// Ma nut remote (giao thuc NEC, truong command). Mo Serial, bam nut, doc dong "[IR] cmd=0x.."
#define IR_WATER   0x00   // tuoi 5 s
#define IR_STOP    0x00   // dung bom
#define IR_FAN     0x00   // dao quat
