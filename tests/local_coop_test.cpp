#ifdef NDEBUG
#undef NDEBUG
#endif
#include "blitz_core.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <string>

int main() {
    // 1. Multi-controller connection automatically enables 2-4P Couch Co-Op
    blitz::GameState state{};
    state.phase = blitz::GamePhase::Title;
    assert(state.localPlayMode == blitz::LocalPlayMode::Solo);
    assert(state.localPlayerCount == 1);

    blitz::onControllerConnected(state, 0);
    assert(state.localPlayMode == blitz::LocalPlayMode::Solo);
    blitz::onControllerConnected(state, 1);
    assert(state.localPlayMode == blitz::LocalPlayMode::CouchCoOp);
    assert(state.localPlayerCount == 2);
    blitz::onControllerConnected(state, 2);
    blitz::onControllerConnected(state, 3);
    assert(state.localPlayerCount == 4);

    // Title left/right cycles Solo -> CouchCoOp -> CouchVersus
    blitz::InputState navRight{};
    navRight.navRightPressed = true;
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.localPlayMode == blitz::LocalPlayMode::CouchVersus);
    assert(state.localPlayerCount == 4);

    // 2. Couch Co-Op Offense: P1 controls QB, P2/P3/P4 control distinct receivers
    state.localPlayMode = blitz::LocalPlayMode::CouchCoOp;
    state.localPlayerCount = 3;
    blitz::initTournament(state, 19);
    blitz::startCurrentRoundMatch(state);
    assert(state.phase == blitz::GamePhase::PreSnap);
    blitz::syncLocalSlotAssignments(state);
    assert(state.localOffenseSlot[0] == 0);
    assert(state.localOffenseSlot[1] == 4); // RB
    assert(state.localOffenseSlot[2] == 1); // WR1
    assert(state.localOffenseSlot[3] == -1);

    // PreSnap Audible via RB flips play and emits AUDIBLE callout
    blitz::InputState p1Audible{};
    p1Audible.actionRBPressed = true;
    assert(state.selectedOffensePlay == blitz::OffensePlayId::DaBomb);
    blitz::stepGame(state, p1Audible, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::SlantBlitz);
    assert(state.audibleCalledThisPlay);
    assert(state.calloutBanner == "OFFENSE AUDIBLE!");

    // Snap and verify P2 (RB) & P3 (WR1) respond to their own stick inputs
    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    const float rbStartY = state.offense[4].y;
    const float wr1StartY = state.offense[1].y;
    std::array<blitz::InputState, blitz::kMaxLocalPlayers> coopInputs{};
    coopInputs[1].moveY = 1.0f;  // P2 drives RB downfield/south
    coopInputs[2].moveY = -1.0f; // P3 drives WR1 north
    blitz::stepGame(state, coopInputs, 0.10f);
    assert(state.offense[4].y > rbStartY);
    assert(state.offense[1].y < wr1StartY);

    // 3. Couch Co-Op Defense: P1/P2 control distinct defenders
    state.playerOnOffense = false;
    blitz::setupPreSnapFormation(state);
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);
    assert(state.localDefenseSlot[0] >= 0);
    assert(state.localDefenseSlot[1] >= 0);
    assert(state.localDefenseSlot[0] != state.localDefenseSlot[1]);
    const int d1Idx = state.localDefenseSlot[1];
    const float d1StartY = state.defense[static_cast<size_t>(d1Idx)].y;
    std::array<blitz::InputState, blitz::kMaxLocalPlayers> defCoopInputs{};
    defCoopInputs[1].moveY = -1.0f;
    blitz::stepGame(state, defCoopInputs, 0.10f);
    assert(state.defense[static_cast<size_t>(d1Idx)].y < d1StartY);

    // 4. Couch Versus (2P): P1 Offense vs P2 Defense + Defense Play Call + Live Defense Control
    blitz::GameState vs{};
    vs.localPlayMode = blitz::LocalPlayMode::CouchVersus;
    vs.localPlayerCount = 2;
    blitz::initTournament(vs, 99);
    blitz::startCurrentRoundMatch(vs);
    assert(vs.phase == blitz::GamePhase::PreSnap);
    assert(vs.playerOnOffense == true);

    std::array<blitz::InputState, blitz::kMaxLocalPlayers> vsPreSnap{};
    vsPreSnap[1].navRightPressed = true; // P2 changes Defense play in PreSnap
    blitz::stepGame(vs, vsPreSnap, 1.0f / 60.0f);
    assert(vs.selectedDefensePlay == blitz::DefensePlayId::Cover2Zone);
    // Cover2Zone aligns safeties (3, 4) deeper than ManBlitz (148px vs 125px/58px off LOS)
    assert(vs.defense[4].x > blitz::yardToX(vs.lineOfScrimmageYards) + 120.0f);

    std::array<blitz::InputState, blitz::kMaxLocalPlayers> vsSnap{};
    vsSnap[0].actionAPressed = true;
    blitz::stepGame(vs, vsSnap, 1.0f / 60.0f);
    assert(vs.phase == blitz::GamePhase::LivePlay);

    const int vsDefIdx = vs.localDefenseSlot[1];
    assert(vsDefIdx == 0);
    const float vsDefStartY = vs.defense[static_cast<size_t>(vsDefIdx)].y;
    std::array<blitz::InputState, blitz::kMaxLocalPlayers> vsLive{};
    vsLive[1].moveY = 1.0f; // P2 manually rushes/moves defender south
    vsLive[1].turboHeld = true;
    blitz::stepGame(vs, vsLive, 0.10f);
    assert(vs.defense[static_cast<size_t>(vsDefIdx)].y > vsDefStartY);

    // Role swap: when playerOnOffense flips false, P2 plays Offense and P1 plays Defense
    vs.playerOnOffense = false;
    blitz::syncLocalSlotAssignments(vs);
    assert(vs.localOffenseSlot[1] == 0);
    assert(vs.localDefenseSlot[0] == 0);

    // 5. Announcer Callouts: "FROM DOWNTOWN!" on 35+ yd completion & "HE'S ON FIRE!" on streak
    blitz::GameState bomb{};
    blitz::initTournament(bomb, 12);
    blitz::startCurrentRoundMatch(bomb);
    blitz::stepGame(bomb, snap, 1.0f / 60.0f); // LivePlay
    bomb.offense[0].x = blitz::yardToX(15.0f);
    bomb.offense[1].x = blitz::yardToX(60.0f); // 45-yard bomb downfield
    bomb.offense[1].y = bomb.offense[0].y;
    bomb.ball.inFlight = true;
    bomb.ball.carrierIndex = -1;
    bomb.ball.targetReceiver = 1;
    bomb.ball.launchX = bomb.offense[0].x;
    bomb.ball.x = bomb.offense[1].x - 4.0f;
    bomb.ball.y = bomb.offense[1].y;
    bomb.ball.vx = 600.0f;
    bomb.ball.vy = 0.0f;
    bomb.ball.maxFlightTime = 2.0f;
    blitz::InputState idle{};
    blitz::stepGame(bomb, idle, 1.0f / 60.0f);
    assert(!bomb.ball.inFlight);
    assert(bomb.ball.carrierIndex == 1);
    assert(bomb.calloutBanner == "FROM DOWNTOWN!");

    bomb.calloutTimer = 0.0f;
    bomb.calloutBanner.clear();
    bomb.onFireCombo = 1;
    bomb.onFireActive = false;
    blitz::recordOnFirePlaySuccess(bomb);
    assert(bomb.onFireActive);
    assert(bomb.calloutBanner == "HE'S ON FIRE!");

    return 0;
}
