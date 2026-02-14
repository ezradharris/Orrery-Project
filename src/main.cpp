#include <Arduino.h>
#include <Wire.h>
#include "AS5600.h"
#include "FRAM.h"
#include "RotationTracker.h"
#include "HighPowerDriver.h"
#include "TB6612Motor.h"
#include "DateEncoder.h"
#include "PuzzleState.h"
#include "CommandParser.h"

// I2C pins - Crank encoder (hardware I2C0) - primary input
#define CRANK_SDA_PIN   0
#define CRANK_SCL_PIN   1

// Potentiometers (ADC inputs)
#define POT_DIAL_PIN    26  // Dial pot (was smoke, moved to GPIO 2)
#define POT_AUX_PIN     27  // Second pot (was motor PWM, moved to GPIO 12)

// Solenoids (via ULN2803)
#define SOL_ART_NOUVEAU 3
#define SOL_BERKELEY    4
#define SOL_PENDANT     5
#define SOL_GONDOR      6
#define SOL_MUSIC_BOX_A 7
#define SOL_MUSIC_BOX_B 8
#define SOL_SUN_GEAR    9

// Effects (via ULN2803)
#define LASER_PIN       10
#define SMOKE_PIN       2   // Moved from 26 to free ADC0 for pot

// Button input
#define BUTTON_PIN      11

// Bluetooth Serial1
//#define BT_TX_PIN       28
//#define BT_RX_PIN       29

// Rotary Encoders
#define ROT_01 28
#define ROT_02 29

// Mayan Motor (TB6612FNG + GA12-N20 with encoder)
#define MOTOR_PWM_PIN   13  // STEMMA QT SDA pad (free since Wire uses 0/1)
#define MOTOR_IN1_PIN   18
#define MOTOR_IN2_PIN   19
#define MOTOR_ENC_PIN   20

// Motor-crank sync tuning
#define CRANK_MOTOR_RATIO  2.28125f
#define MOTOR_PPR          210
#define SYNC_DEADBAND      10
#define SYNC_SPEED_FAST    200
#define SYNC_SPEED_SLOW    80
#define SYNC_SLOW_THRESHOLD 50

// RP2040 ADC is 12-bit (0-4095)
#define ADC_MAX         4095
#define INNER_STEPS     18    // Inner ring: 18 positions (months)
#define OUTER_STEPS     20    // Outer ring: 20 positions (days)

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

// Crank encoder (hardware I2C)
AS5600 crankEncoder(&Wire, 0x36);

// FRAM + crank tracker on I2C0 bus
#define FRAM_CRANK_ADDR  0x0000
FRAM memory(&Wire, 0x50);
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

// Button debounce
bool lastButtonState = HIGH;
bool buttonPressed = false;
unsigned long lastButtonTime = 0;

// Read potentiometer as discrete step (0 to steps-1)
int readPotStep(uint8_t pin, int steps) {
    int raw = analogRead(pin);
    int step = map(raw, 0, ADC_MAX, 0, steps);
    if (step >= steps) step = steps - 1;  // Clamp
    return step;
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("Orrery Controller v3");

    // Set ADC to 12-bit
    analogReadResolution(12);

    Serial.println("Step 1: I2C init");
    Wire.setSDA(CRANK_SDA_PIN);
    Wire.setSCL(CRANK_SCL_PIN);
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

    Serial.println("Step 6: Crank encoder (AS5600)");
    crankEncoder.begin();
    Serial.println("  Crank(HW) OK");

    Serial.println("Step 7: Potentiometers");
    pinMode(POT_DIAL_PIN, INPUT);
    pinMode(POT_AUX_PIN, INPUT);
    Serial.print("  Inner (18): ");
    Serial.print(readPotStep(POT_DIAL_PIN, INNER_STEPS));
    Serial.print("  Outer (20): ");
    Serial.println(readPotStep(POT_AUX_PIN, OUTER_STEPS));

    Serial.println("Step 8: FRAM + Crank Tracker");
    crankTracker.begin();
    crankTracker.setRotations(0);
    Serial.println("  Tracker reset to 0");

    Serial.println("Step 9: CommandParser");
    cmdParser.setTrackers(nullptr, &crankTracker);
    cmdParser.setOutputs(allOutputs, outputNames, 9);
    cmdParser.setMotor(&mayanMotor);
    Serial.println("  CommandParser OK");

    Serial.println("Step 10: PuzzleState");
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

void loop() {
    // Update trackers
    crankTracker.update();
    mayanMotor.update();

    // Read potentiometers as discrete steps
    int innerStep = readPotStep(POT_DIAL_PIN, INNER_STEPS);   // 0-17
    int outerStep = readPotStep(POT_AUX_PIN, OUTER_STEPS);    // 0-19

    // Button debounce
    bool currentButton = digitalRead(BUTTON_PIN);
    if (currentButton == LOW && lastButtonState == HIGH && millis() - lastButtonTime > 50) {
        buttonPressed = true;
        lastButtonTime = millis();
    }
    lastButtonState = currentButton;

    // Puzzle state machine
    puzzle.update(crankTracker.getTotalAngle(), buttonPressed);
    buttonPressed = false;

    // Motor-crank sync: closed-loop position control via encoder
    if (puzzle.getPhase() == PuzzlePhase::SEARCHING ||
        puzzle.getPhase() == PuzzlePhase::DRAWERS_OPEN) {
        float crankRotations = crankTracker.getTotalAngle() / 360.0f;
        long targetPulses = (long)(crankRotations * CRANK_MOTOR_RATIO * MOTOR_PPR);
        long actualPulses = mayanMotor.getEncoderCount();
        long error = targetPulses - actualPulses;

        if (error > SYNC_DEADBAND) {
            int spd = (error > SYNC_SLOW_THRESHOLD) ? SYNC_SPEED_FAST : SYNC_SPEED_SLOW;
            mayanMotor.forward(spd);
        } else if (error < -SYNC_DEADBAND) {
            int spd = (-error > SYNC_SLOW_THRESHOLD) ? SYNC_SPEED_FAST : SYNC_SPEED_SLOW;
            mayanMotor.reverse(spd);
        } else {
            mayanMotor.brake();
        }
    }

    // Command parser (BT + USB)
    cmdParser.update();

    // Debug output every 500ms
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint >= 500) {
        lastPrint = millis();

        long crankAng = crankTracker.getTotalAngle();
        long totalDays = dateEncoder.anglesToDays(crankAng);

        float crankRot = crankAng / 360.0f;
        long targetPulses = (long)(crankRot * CRANK_MOTOR_RATIO * MOTOR_PPR);
        long actualPulses = mayanMotor.getEncoderCount();

        char buf[140];
        snprintf(buf, sizeof(buf), "Day %ld | Inner:%d/17 Outer:%d/19 | Motor:%ld/%ld",
                 totalDays, innerStep, outerStep,
                 actualPulses, targetPulses);
        Serial.println(buf);
    }
}
