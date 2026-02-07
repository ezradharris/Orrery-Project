#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <Arduino.h>
#include "PuzzleState.h"
#include "RotationTracker.h"
#include "HighPowerDriver.h"
#include "TB6612Motor.h"

class CommandParser {
  private:
    Stream* _serial;
    Stream* _debugSerial;  // Secondary output (USB Serial)
    PuzzleState* _puzzle;
    RotationTracker* _dialTracker;
    RotationTracker* _crankTracker;

    // Output drivers for manual control
    HighPowerDriver* _outputs[10];
    const char* _outputNames[10];
    int _outputCount;

    // Motor driver (separate from generic outputs)
    TB6612Motor* _motor;

    char _buffer[64];
    uint8_t _bufferIndex;

    void processCommand(const char* cmd);
    void printHelp();
    void printStatus();
    void handleOutputCommand(const char* cmd);

  public:
    CommandParser(Stream* serial, Stream* debugSerial = nullptr);

    void setPuzzle(PuzzleState* puzzle);
    void setTrackers(RotationTracker* dial, RotationTracker* crank);
    void setOutputs(HighPowerDriver** outputs, const char** names, int count);
    void setMotor(TB6612Motor* motor);

    void update();  // Call in loop to process incoming data
    void println(const char* msg);  // Print to both serials
    void println(const String& msg);
};

#endif
