#include <Arduino.h>
#include <Wire.h>
#include "AS5600.h"
#include "SoftAS5600.h"
#include "FRAM.h"
#include "RotationTracker.h"
#include "HighPowerDriver.h"
#include "TB6612Motor.h"
#include "DateEncoder.h"
#include "PuzzleState.h"
#include "CommandParser.h"

// I2C pins - Dial encoder (hardware I2C0)
#define DIAL_SDA_PIN    0
#define DIAL_SCL_PIN    1

// Crank encoder (software I2C on free pins)
#define CRANK_SDA_PIN   2
#define CRANK_SCL_PIN   12

// Solenoids (via 2N2222)
#define SOL_ART_NOUVEAU 3
#define SOL_BERKELEY    4
#define SOL_PENDANT     5
#define SOL_GONDOR      6
#define SOL_MUSIC_BOX_A 7
#define SOL_MUSIC_BOX_B 8
#define SOL_SUN_GEAR    9

// Effects (via 2N2222)
#define LASER_PIN       10
#define SMOKE_PIN       26

// Button input
#define BUTTON_PIN      11  // KB2040 built-in button

// Bluetooth Serial1
#define BT_TX_PIN       28
#define BT_RX_PIN       29

// Mayan Motor (TB6612FNG + GA12-N20 with encoder)
#define MOTOR_PWM_PIN   27
#define MOTOR_IN1_PIN   18
#define MOTOR_IN2_PIN   19
#define MOTOR_ENC_PIN   20

// Output drivers
HighPowerDriver solArtNouveau(SOL_ART_NOUVEAU);
HighPowerDriver solBerkeley(SOL_BERKELEY);
HighPowerDriver solPendant(SOL_PENDANT);
HighPowerDriver solGondor(SOL_GONDOR);
HighPowerDriver solMusicBoxA(SOL_MUSIC_BOX_A);
HighPowerDriver solMusicBoxB(SOL_MUSIC_BOX_B);
HighPowerDriver solSunGear(SOL_SUN_GEAR);
HighPowerDriver laser(LASER_PIN);
HighPowerDriver smoke(SMOKE_PIN);
TB6612Motor mayanMotor(MOTOR_PWM_PIN, MOTOR_IN1_PIN, MOTOR_IN2_PIN, MOTOR_ENC_PIN);

// AS5600 encoders
AS5600 dialEncoder(&Wire, 0x36);            // Dial on hardware I2C0 (GPIO 0/1)
SoftAS5600 crankEncoder(CRANK_SDA_PIN, CRANK_SCL_PIN);  // Crank on software I2C (GPIO 2/12)

// FRAM + RotationTrackers on I2C0 bus
#define FRAM_DIAL_ADDR   0x0000
#define FRAM_CRANK_ADDR  0x0010
FRAM memory(&Wire, 0x50);
RotationTracker dialTracker(&dialEncoder, &memory, FRAM_DIAL_ADDR);
RotationTracker crankTracker(&crankEncoder, &memory, FRAM_CRANK_ADDR);

// Puzzle logic
DateEncoder dateEncoder;
PuzzleState puzzle(&dateEncoder);

// Command parser (BT primary, USB secondary)
CommandParser cmdParser(&Serial1, &Serial);

// Output arrays for command parser
HighPowerDriver* allOutputs[] = {
    &solArtNouveau, &solBerkeley, &solPendant, &solGondor,
    &solMusicBoxA, &solMusicBoxB, &solSunGear,
    &laser, &smoke
};
const char* outputNames[] = {
    "sol1", "sol2", "sol3", "sol4",
    "sol5", "sol6", "sol7",
    "laser", "smoke"
};

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("Step 1: I2C init");

    Wire.setSDA(DIAL_SDA_PIN);
    Wire.setSCL(DIAL_SCL_PIN);
    Wire.begin();
    Serial.println("  Wire OK");

    Serial.println("Step 2: GPIO outputs");
    solArtNouveau.begin();
    solBerkeley.begin();
    solPendant.begin();
    solGondor.begin();
    solMusicBoxA.begin();
    solMusicBoxB.begin();
    solSunGear.begin();
    laser.begin();
    smoke.begin();
    Serial.println("  Outputs OK");

    Serial.println("Step 3: Motor driver");
    mayanMotor.begin();
    mayanMotor.resetEncoder();
    Serial.println("  Motor OK");

    Serial.println("Step 4: Button");
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    Serial.println("  Button OK");

    Serial.println("Step 5: Bluetooth Serial1");
    Serial1.setTX(BT_TX_PIN);
    Serial1.setRX(BT_RX_PIN);
    Serial1.begin(9600);
    Serial.println("  BT OK");

    Serial.println("Step 6: AS5600 encoders");
    dialEncoder.begin();
    crankEncoder.begin();
    Serial.println("  AS5600 x2 OK");

    Serial.println("Step 7: FRAM + RotationTrackers");
    dialTracker.begin();
    crankTracker.begin();
    Serial.println("  Trackers OK");

    Serial.println("Step 8: CommandParser");
    cmdParser.setTrackers(&dialTracker, &crankTracker);
    cmdParser.setOutputs(allOutputs, outputNames, 9);
    cmdParser.setMotor(&mayanMotor);
    Serial.println("  CommandParser OK");

    Serial.println("Step 9: PuzzleState");
    puzzle.setOutputs(
        &solArtNouveau, &solBerkeley, &solPendant, &solGondor,
        &solMusicBoxA, &solMusicBoxB, &solSunGear,
        &laser, &smoke, &mayanMotor
    );
    puzzle.begin();
    cmdParser.setPuzzle(&puzzle);
    Serial.println("  Puzzle OK");

    Serial.println("Type 'help' for commands");
}

// Button debounce
bool lastButtonState = HIGH;
bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Motor-crank sync
const float CRANK_TO_MOTOR_RATIO = 20.0;
const float MOTOR_PPR = 210.0;

// Debug output
unsigned long lastDebugPrint = 0;
const unsigned long debugInterval = 1000;

void loop() {
    dialTracker.update();
    crankTracker.update();
    mayanMotor.update();

    // Button debounce
    bool reading = digitalRead(BUTTON_PIN);
    if (reading != lastButtonState) {
        lastDebounceTime = millis();
    }
    if ((millis() - lastDebounceTime) > debounceDelay) {
        buttonPressed = (reading == LOW && lastButtonState == HIGH);
    }
    lastButtonState = reading;

    // Pass button press to puzzle, then clear
    long dialAngle = dialTracker.getTotalAngle();
    long crankAngle = crankTracker.getTotalAngle();
    puzzle.update(dialAngle, crankAngle, buttonPressed);
    if (buttonPressed) buttonPressed = false;

    // Motor-crank sync
    float crankRotations = (float)crankAngle / 360.0;
    float targetMotorRotations = crankRotations * CRANK_TO_MOTOR_RATIO;
    long targetEncoderCount = (long)(targetMotorRotations * MOTOR_PPR);
    long currentEncoderCount = mayanMotor.getEncoderCount();
    long positionError = targetEncoderCount - currentEncoderCount;

    if (abs(positionError) > 10) {
        int speed = constrain(abs(positionError) / 2, 30, 255);
        if (positionError > 0) {
            mayanMotor.forward(speed);
        } else {
            mayanMotor.reverse(speed);
        }
    } else {
        mayanMotor.brake();
    }

    cmdParser.update();

    // Periodic debug output
    if (millis() - lastDebugPrint > debugInterval) {
        Serial.print(F("D:"));
        Serial.print(dialAngle);
        Serial.print(F(" C:"));
        Serial.print(crankAngle);
        Serial.print(F(" M:"));
        Serial.print(currentEncoderCount);
        Serial.print(F("/"));
        Serial.print(targetEncoderCount);
        Serial.print(F(" P:"));
        switch (puzzle.getPhase()) {
            case PuzzlePhase::SEARCHING: Serial.print(F("SEARCH")); break;
            case PuzzlePhase::DRAWERS_OPEN: Serial.print(F("DRAWERS")); break;
            case PuzzlePhase::PIN_INSERTED: Serial.print(F("PIN")); break;
            case PuzzlePhase::FINALE_ACTIVE: Serial.print(F("FINALE")); break;
            case PuzzlePhase::COMPLETE: Serial.print(F("DONE")); break;
        }
        Serial.println();
        lastDebugPrint = millis();
    }

    delay(10);
}
