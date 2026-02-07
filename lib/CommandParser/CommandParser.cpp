#include "CommandParser.h"

CommandParser::CommandParser(Stream* serial, Stream* debugSerial) {
    _serial = serial;
    _debugSerial = debugSerial;
    _bufferIndex = 0;
    _puzzle = nullptr;
    _dialTracker = nullptr;
    _crankTracker = nullptr;
    _outputCount = 0;
    _motor = nullptr;
}

void CommandParser::setPuzzle(PuzzleState* puzzle) {
    _puzzle = puzzle;
}

void CommandParser::setTrackers(RotationTracker* dial, RotationTracker* crank) {
    _dialTracker = dial;
    _crankTracker = crank;
}

void CommandParser::setOutputs(HighPowerDriver** outputs, const char** names, int count) {
    _outputCount = min(count, 10);
    for (int i = 0; i < _outputCount; i++) {
        _outputs[i] = outputs[i];
        _outputNames[i] = names[i];
    }
}

void CommandParser::setMotor(TB6612Motor* motor) {
    _motor = motor;
}

void CommandParser::println(const char* msg) {
    if (_serial) _serial->println(msg);
    if (_debugSerial) _debugSerial->println(msg);
}

void CommandParser::println(const String& msg) {
    if (_serial) _serial->println(msg);
    if (_debugSerial) _debugSerial->println(msg);
}

void CommandParser::update() {
    while (_serial && _serial->available()) {
        char c = _serial->read();

        if (c == '\n' || c == '\r') {
            if (_bufferIndex > 0) {
                _buffer[_bufferIndex] = '\0';
                processCommand(_buffer);
                _bufferIndex = 0;
            }
        } else if (_bufferIndex < sizeof(_buffer) - 1) {
            _buffer[_bufferIndex++] = c;
        }
    }
}

void CommandParser::processCommand(const char* cmd) {
    // Skip leading whitespace
    while (*cmd == ' ') cmd++;

    if (strcasecmp(cmd, "help") == 0 || strcasecmp(cmd, "?") == 0) {
        printHelp();
    }
    else if (strcasecmp(cmd, "status") == 0 || strcasecmp(cmd, "s") == 0) {
        printStatus();
    }
    else if (strcasecmp(cmd, "reset") == 0) {
        if (_puzzle) _puzzle->reset();
        println("Puzzle reset");
    }
    else if (strncasecmp(cmd, "drawer ", 7) == 0) {
        int drawer = atoi(cmd + 7) - 1;  // Convert 1-4 to 0-3
        if (_puzzle && drawer >= 0 && drawer < 4) {
            _puzzle->forceUnlockDrawer(drawer);
            String msg = "Triggered drawer " + String(drawer + 1);
            println(msg);
        } else {
            println("Invalid drawer (use 1-4)");
        }
    }
    else if (strcasecmp(cmd, "smoke") == 0) {
        if (_puzzle) _puzzle->triggerSmokeLaser();
        println("Triggered smoke+laser");
    }
    else if (strcasecmp(cmd, "finale") == 0) {
        if (_puzzle) _puzzle->triggerFinale();
        println("Triggered finale sequence");
    }
    else if (strncasecmp(cmd, "on ", 3) == 0) {
        handleOutputCommand(cmd);
    }
    else if (strncasecmp(cmd, "off ", 4) == 0) {
        handleOutputCommand(cmd);
    }
    else if (strncasecmp(cmd, "pulse ", 6) == 0) {
        handleOutputCommand(cmd);
    }
    else if (strncasecmp(cmd, "pwm ", 4) == 0) {
        // pwm motor 128
        const char* rest = cmd + 4;
        while (*rest == ' ') rest++;

        // Check for motor first
        if (_motor && strncasecmp(rest, "motor", 5) == 0) {
            int value = atoi(rest + 5);
            _motor->pwm(value);
            String msg = "motor PWM " + String(value);
            println(msg);
            return;
        }

        // Find the output name and value
        for (int i = 0; i < _outputCount; i++) {
            int nameLen = strlen(_outputNames[i]);
            if (strncasecmp(rest, _outputNames[i], nameLen) == 0) {
                int value = atoi(rest + nameLen);
                _outputs[i]->pwm(value);
                String msg = String(_outputNames[i]) + " PWM " + String(value);
                println(msg);
                return;
            }
        }
        println("Unknown output");
    }
    else {
        println("Unknown command. Type 'help'");
    }
}

void CommandParser::printHelp() {
    println(F("=== Orrery Commands ==="));
    println(F("help       - Show this help"));
    println(F("status (s) - Show current state"));
    println(F("reset      - Reset puzzle"));
    println(F("drawer N   - Trigger drawer 1-4"));
    println(F("smoke      - Trigger smoke+laser"));
    println(F("finale     - Start finale sequence"));
    println(F("on NAME    - Turn output on"));
    println(F("off NAME   - Turn output off"));
    println(F("pulse NAME - Pulse output"));
    println(F("pwm NAME V - Set PWM 0-255"));
    println(F("Outputs: sol1-sol7 laser smoke motor"));
}

void CommandParser::printStatus() {
    println(F("=== Orrery Status ==="));

    if (_dialTracker) {
        String msg = "Dial: " + String(_dialTracker->getTotalAngle()) +
                     " (" + String(_dialTracker->getCurrentAngle(), 1) +
                     " + " + String(_dialTracker->getRotations()) + " rot)";
        println(msg);
    }

    if (_crankTracker) {
        String msg = "Crank: " + String(_crankTracker->getTotalAngle()) +
                     " (" + String(_crankTracker->getCurrentAngle(), 1) +
                     " + " + String(_crankTracker->getRotations()) + " rot)";
        println(msg);
    }

    if (_puzzle) {
        println(_puzzle->getStatusString());
    }
}

void CommandParser::handleOutputCommand(const char* cmd) {
    bool isOn = (strncasecmp(cmd, "on ", 3) == 0);
    bool isOff = (strncasecmp(cmd, "off ", 4) == 0);
    bool isPulse = (strncasecmp(cmd, "pulse ", 6) == 0);

    const char* name = cmd;
    if (isOn) name += 3;
    else if (isOff) name += 4;
    else if (isPulse) name += 6;
    else return;

    // Skip whitespace
    while (*name == ' ') name++;

    // Check for motor
    if (_motor && strcasecmp(name, "motor") == 0) {
        if (isOn) {
            _motor->on();
            println("motor ON");
        } else if (isOff) {
            _motor->off();
            println("motor OFF");
        } else if (isPulse) {
            _motor->forward(255);
            delay(200);
            _motor->off();
            println("motor PULSED");
        }
        return;
    }

    // Find matching output
    for (int i = 0; i < _outputCount; i++) {
        if (strcasecmp(name, _outputNames[i]) == 0) {
            if (isOn) {
                _outputs[i]->on();
                String msg = String(_outputNames[i]) + " ON";
                println(msg);
            } else if (isOff) {
                _outputs[i]->off();
                String msg = String(_outputNames[i]) + " OFF";
                println(msg);
            } else if (isPulse) {
                _outputs[i]->pulse(200);
                String msg = String(_outputNames[i]) + " PULSED";
                println(msg);
            }
            return;
        }
    }
    println("Unknown output");
}
