#include "PuzzleState.h"

PuzzleState::PuzzleState(DateEncoder* encoder) {
    _dateEncoder = encoder;
    _phase = PuzzlePhase::SEARCHING;
    _finaleStartTime = 0;
    for (int i = 0; i < 4; i++) {
        _drawerStates[i] = DrawerState::LOCKED;
    }

    // Pre-compute target days from Gregorian dates
    _targetDays[0] = DateEncoder::gregorianToDays(6, 22, 2005);   // Art Nouveau
    _targetDays[1] = DateEncoder::gregorianToDays(4, 27, 2024);   // Berkeley
    _targetDays[2] = DateEncoder::gregorianToDays(6, 11, 2007);   // Pendant
    _targetDays[3] = DateEncoder::gregorianToDays(12, 25, 2008);  // Gondor
}

void PuzzleState::setOutputs(
    HighPowerDriver* artNouveau,
    HighPowerDriver* berkeley,
    HighPowerDriver* pendant,
    HighPowerDriver* gondor,
    HighPowerDriver* musicBoxA,
    HighPowerDriver* musicBoxB,
    HighPowerDriver* sunGear,
    HighPowerDriver* laser,
    HighPowerDriver* smoke,
    TB6612Motor* mayanMotor
) {
    _solArtNouveau = artNouveau;
    _solBerkeley = berkeley;
    _solPendant = pendant;
    _solGondor = gondor;
    _solMusicBoxA = musicBoxA;
    _solMusicBoxB = musicBoxB;
    _solSunGear = sunGear;
    _laser = laser;
    _smoke = smoke;
    _mayanMotor = mayanMotor;
}

void PuzzleState::begin() {
    // All outputs initialized by their own begin() in main
}

void PuzzleState::update(long crankAngle, bool buttonPressed) {
    switch (_phase) {
        case PuzzlePhase::SEARCHING:
        case PuzzlePhase::DRAWERS_OPEN:
            checkDateTriggers(crankAngle);

            if (buttonPressed && _phase == PuzzlePhase::DRAWERS_OPEN) {
                _phase = PuzzlePhase::PIN_INSERTED;
                startFinale();
            }
            break;

        case PuzzlePhase::PIN_INSERTED:
        case PuzzlePhase::FINALE_ACTIVE:
            updateFinale();
            break;

        case PuzzlePhase::COMPLETE:
            break;
    }
}

void PuzzleState::checkDateTriggers(long crankAngle) {
    // Check each drawer's target date against current crank position
    for (int i = 0; i < 4; i++) {
        if (_drawerStates[i] == DrawerState::LOCKED &&
            _dateEncoder->matchesDays(crankAngle, _targetDays[i])) {
            triggerDrawer(i);
        }
    }

    // Check if all drawers open
    bool allOpen = true;
    for (int i = 0; i < 4; i++) {
        if (_drawerStates[i] == DrawerState::LOCKED) {
            allOpen = false;
            break;
        }
    }
    if (allOpen && _phase == PuzzlePhase::SEARCHING) {
        _phase = PuzzlePhase::DRAWERS_OPEN;
    }
}

void PuzzleState::triggerDrawer(int index) {
    _drawerStates[index] = DrawerState::UNLOCKED;

    switch (index) {
        case 0: _solArtNouveau->pulse(200); break;
        case 1: _solBerkeley->pulse(200); break;
        case 2: _solPendant->pulse(200); break;
        case 3: _solGondor->pulse(200); break;
    }
}

void PuzzleState::startFinale() {
    _phase = PuzzlePhase::FINALE_ACTIVE;
    _finaleStartTime = millis();

    _smoke->on();
    _laser->on();
    _mayanMotor->pwm(128);
}

void PuzzleState::updateFinale() {
    unsigned long elapsed = millis() - _finaleStartTime;

    if (elapsed > 3000 && elapsed < 3100) {
        _solMusicBoxA->pulse(200);
        _solMusicBoxB->pulse(200);
    }

    if (elapsed > 5000 && elapsed < 5100) {
        _solSunGear->pulse(200);
    }

    if (elapsed > 8000) {
        _smoke->off();
        _laser->off();
        _mayanMotor->off();
        _phase = PuzzlePhase::COMPLETE;
    }
}

void PuzzleState::forceUnlockDrawer(int index) {
    if (index >= 0 && index < 4) {
        triggerDrawer(index);
    }
}

void PuzzleState::triggerSmokeLaser() {
    _smoke->on();
    _laser->on();
    delay(3000);
    _smoke->off();
    _laser->off();
}

void PuzzleState::triggerFinale() {
    startFinale();
}

void PuzzleState::reset() {
    _phase = PuzzlePhase::SEARCHING;
    for (int i = 0; i < 4; i++) {
        _drawerStates[i] = DrawerState::LOCKED;
    }
    _smoke->off();
    _laser->off();
    _mayanMotor->off();
}

bool PuzzleState::isDrawerUnlocked(int index) const {
    if (index >= 0 && index < 4) {
        return _drawerStates[index] == DrawerState::UNLOCKED;
    }
    return false;
}

String PuzzleState::getStatusString() const {
    String status = "Phase: ";
    switch (_phase) {
        case PuzzlePhase::SEARCHING: status += "SEARCHING"; break;
        case PuzzlePhase::DRAWERS_OPEN: status += "DRAWERS_OPEN"; break;
        case PuzzlePhase::PIN_INSERTED: status += "PIN_INSERTED"; break;
        case PuzzlePhase::FINALE_ACTIVE: status += "FINALE_ACTIVE"; break;
        case PuzzlePhase::COMPLETE: status += "COMPLETE"; break;
    }
    status += "\nDrawers: ";
    for (int i = 0; i < 4; i++) {
        status += (_drawerStates[i] == DrawerState::UNLOCKED) ? "O" : "X";
    }
    status += "\nTargets: ";
    for (int i = 0; i < 4; i++) {
        status += String(_targetDays[i]) + " ";
    }
    return status;
}
