#ifndef PUZZLE_STATE_H
#define PUZZLE_STATE_H

#include <Arduino.h>
#include "DateEncoder.h"
#include "HighPowerDriver.h"
#include "TB6612Motor.h"

// Puzzle trigger dates
const OrreryDate DATE_ART_NOUVEAU = {6, 22, 2005};
const OrreryDate DATE_BERKELEY    = {4, 27, 2024};
const OrreryDate DATE_PENDANT     = {6, 11, 2007};
const OrreryDate DATE_GONDOR      = {12, 25, 2008};

enum class DrawerState : uint8_t {
    LOCKED,
    UNLOCKED
};

enum class PuzzlePhase : uint8_t {
    SEARCHING,       // Player exploring dates
    DRAWERS_OPEN,    // All 4 drawer dates found
    PIN_INSERTED,    // Button pressed after drawers
    FINALE_ACTIVE,   // Smoke + laser sequence running
    COMPLETE         // Puzzle solved
};

class PuzzleState {
  private:
    DateEncoder* _dateEncoder;

    // Output drivers
    HighPowerDriver* _solArtNouveau;
    HighPowerDriver* _solBerkeley;
    HighPowerDriver* _solPendant;
    HighPowerDriver* _solGondor;
    HighPowerDriver* _solMusicBoxA;
    HighPowerDriver* _solMusicBoxB;
    HighPowerDriver* _solSunGear;
    HighPowerDriver* _laser;
    HighPowerDriver* _smoke;
    TB6612Motor* _mayanMotor;

    // State tracking
    DrawerState _drawerStates[4];
    PuzzlePhase _phase;
    unsigned long _finaleStartTime;

    // Internal methods
    void checkDateTriggers(long dialAngle, long crankAngle);
    void triggerDrawer(int index);
    void startFinale();
    void updateFinale();

  public:
    PuzzleState(DateEncoder* encoder);

    // Set output drivers (called during setup)
    void setOutputs(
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
    );

    void begin();
    void update(long dialAngle, long crankAngle, bool buttonPressed);

    // Manual control for debug
    void forceUnlockDrawer(int index);
    void triggerSmokeLaser();
    void triggerFinale();
    void reset();

    // Status
    PuzzlePhase getPhase() const { return _phase; }
    bool isDrawerUnlocked(int index) const;
    String getStatusString() const;
};

#endif
