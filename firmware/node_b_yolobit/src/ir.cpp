// ir.cpp - task_ir: dieu khien bang remote, van qua lop bao ve cua relay (khong tinh diem)
#include "node_b.h"
#include <IRremote.hpp>

void task_ir(void *) {
    if (PIN_IR < 0) { Serial.println("[IR] Chua khai bao PIN_IR -> tat"); vTaskDelete(nullptr); }
    IrReceiver.begin(PIN_IR, DISABLE_LED_FEEDBACK);
    uint32_t last = 0;
    for (;;) {
        if (IrReceiver.decode()) {
            uint16_t c = IrReceiver.decodedIRData.command;
            bool rep = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
            IrReceiver.resume();
            if (!rep && millis() - last > 300) {
                last = millis();
                Serial.printf("[IR] cmd=0x%02X\n", c);
                if (c == IR_WATER) relay_water(IR_WATER_SEC, S_IR);
                else if (c == IR_STOP) relay_stop(S_IR);
                else if (c == IR_FAN) relay_fan(!relay_fan_state(), S_IR);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
