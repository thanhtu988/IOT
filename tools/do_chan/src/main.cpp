// do_chan - do chan cong mach mo rong Yolo:Bit (Node B). Ket qua ghi vao docs/wiring.md va pins.h
#include <Arduino.h>

int ds[] = {2, 4, 5, 12, 13, 14, 15, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};

void setup() { Serial.begin(115200); }

void loop() {
    for (int p : ds) {
        Serial.println(p);
        pinMode(p, OUTPUT);
        digitalWrite(p, HIGH); delay(2000);
        digitalWrite(p, LOW);  delay(1000);
        pinMode(p, INPUT);
    }
}
