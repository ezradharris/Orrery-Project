#include <Arduino.h>
#include <Wire.h>

// I2C pins
#define DIAL_SDA_PIN    0
#define DIAL_SCL_PIN    1

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("Step 1: I2C init");

    // Wire1 for Day Dial (I2C1)
    Wire1.setSDA(DIAL_SDA_PIN);
    Wire1.setSCL(DIAL_SCL_PIN);
    Wire1.begin();

    // Wire for Crank/FRAM (I2C0) - default pins
    Wire.begin();

    Serial.println("I2C initialized OK");
}

void loop() {
    Serial.println(millis());
    delay(1000);
}
