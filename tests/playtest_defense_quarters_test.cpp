#include <cassert>
#include <cmath>

#include "blitz_core.hpp"

int main() {
    // 1. Timed quarters: Q1 -> Q2 -> Halftime (Q3) -> Q4 -> MatchOver
    blitz::GameState state{};
    blitz::initTournament(state, 7);
    blitz::startCurrentRoundMatch(state);
    assert(state.quarter == 1);
    assert(state.quarterClockSeconds == 60.0f);
    assert(state.playerOnOffense == true);

    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    // Anti-Spam AI: calling DaBomb twice triggers repeat counter & adaptation callout
    assert(state.offensePlayRepeatCount == 1);
    blitz::setupPreSnapFormation(state);
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.offensePlayRepeatCount == 2);
    assert(!state.calloutBanner.empty());

    // Advance Q1 clock to 0 -> Q2
    state.quarterClockSeconds = 0.05f;
    blitz::InputState idle{};
    blitz::stepGame(state, idle, 0.10f);
    assert(state.quarter == 2);
    assert(state.quarterClockSeconds == 60.0f);

    // Advance Q2 clock to 0 -> Halftime Chaos + Q3
    state.quarterClockSeconds = 0.05f;
    blitz::stepGame(state, idle, 0.10f);
    assert(state.quarter == 3);
    assert(state.halftimeTriggered == true);
    assert(state.phase == blitz::GamePhase::Halftime);

    // Resume from Halftime and test Playable Defense
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::PreSnap);
    state.playerOnOffense = false;
    blitz::setupPreSnapFormation(state);

    // Cycle Defense Playbook in PreSnap
    blitz::InputState navRight{};
    navRight.navRightPressed = true;
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedDefensePlay == blitz::DefensePlayId::Cover2Zone);

    // Snap on defense -> LivePlay, player controls defender & can switch/dive
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);
    const float startDefX = state.defense[state.controlledDefenseIndex].x;
    blitz::InputState rushLeft{};
    rushLeft.moveX = -1.0f;
    rushLeft.turboHeld = true;
    blitz::stepGame(state, rushLeft, 0.10f);
    assert(state.defense[state.controlledDefenseIndex].x < startDefX);

    // Switch defender via B
    blitz::InputState switchDef{};
    switchDef.actionBPressed = true;
    blitz::stepGame(state, switchDef, 1.0f / 60.0f);

    // Q4 expiration with lead -> MatchOver
    state.quarter = 4;
    state.scoreOffense = 14;
    state.scoreDefense = 7;
    state.quarterClockSeconds = 0.05f;
    blitz::stepGame(state, idle, 0.10f);
    assert(state.phase == blitz::GamePhase::PlayOver);
    state.playOverTimer = 0.01f;
    blitz::stepGame(state, idle, 0.05f);
    assert(state.phase == blitz::GamePhase::MatchOver);

    return 0;
}
