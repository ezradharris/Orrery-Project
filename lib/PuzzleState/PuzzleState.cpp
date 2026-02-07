#include "PuzzleState.h"

PuzzleState::PuzzleState(DateEncoder* encoder) {
    _dateEncoder = encoder;
    _phase = PuzzlePhase::SEARCHING;
    _finaleStartTime = 0;
    for (int i = 0; i < 4; i++) {
        _drawerStates[i] = DrawerState::LOCKED;
    }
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

void PuzzleState::update(long dialAngle, long crankAngle, bool buttonPressed) {
    switch (_phase) {
        case PuzzlePhase::SEARCHING:
        case PuzzlePhase::DRAWERS_OPEN:
            checkDateTriggers(dialAngle, crankAngle);

            // Check if button pressed (pin inserted)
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
            // Puzzle finished
            break;
    }
}

void PuzzleState::checkDateTriggers(long dialAngle, long crankAngle) {
    // Non-sequential: any valid date triggers its drawer
    // Drawers stay open once triggered

    if (_drawerStates[0] == DrawerState::LOCKED &&
        _dateEncoder->matchesDate(dialAngle, crankAngle, DATE_ART_NOUVEAU)) {
        triggerDrawer(0);
    }

    if (_drawerStates[1] == DrawerState::LOCKED &&
        _dateEncoder->matchesDate(dialAngle, crankAngle, DATE_BERKELEY)) {
        triggerDrawer(1);
    }

    if (_drawerStates[2] == DrawerState::LOCKED &&
        _dateEncoder->matchesDate(dialAngle, crankAngle, DATE_PENDANT)) {
        triggerDrawer(2);
    }

    if (_drawerStates[3] == DrawerState::LOCKED &&
        _dateEncoder->matchesDate(dialAngle, crankAngle, DATE_GONDOR)) {
        triggerDrawer(3);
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

    // Start smoke and laser
    _smoke->on();
    _laser->on();
    _mayanMotor->pwm(128);  // 50% speed
}

void PuzzleState::updateFinale() {
    unsigned long elapsed = millis() - _finaleStartTime;

    // Finale sequence timing (adjust as needed)
    if (elapsed > 3000 && elapsed < 3100) {
        // At 3 seconds: trigger music box
        _solMusicBoxA->pulse(200);
        _solMusicBoxB->pulse(200);
    }

    if (elapsed > 5000 && elapsed < 5100) {
        // At 5 seconds: trigger sun gear
        _solSunGear->pulse(200);
    }

    if (elapsed > 8000) {
        // At 8 seconds: end finale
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
    return status;
}
