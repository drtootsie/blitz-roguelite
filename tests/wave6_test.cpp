#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <string>

int main() {
    blitz::InputState confirm{};
    confirm.actionAPressed = true;

    // 1. 5v5 Rosters & Pass Targets (QB + WR1 + WR2 + TE + RB vs 5 Defenders)
    blitz::GameState state{};
    blitz::confirmDraftAndStart(state, 0);
    assert(state.offense.size() == 5);
    assert(state.defense.size() == 5);
    blitz::stepGame(state, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(std::abs(state.lineOfScrimmageYards - 20.0f) < 1e-4f);
    assert(std::abs(state.firstDownLineYards - 50.0f) < 1e-4f); // 30-yard first down

    blitz::stepGame(state, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    assert(state.phase == blitz::GamePhase::LivePlay);

    // Pass to TE (index 3) via LB button behind LOS
    blitz::InputState passTe{};
    passTe.actionLBPressed = true;
    blitz::stepGame(state, passTe, 1.0f / 60.0f);
    assert(state.ball.inFlight);
    assert(state.ball.targetReceiver == 3);
    for (int i = 0; i < 120 && state.ball.inFlight; ++i) {
        blitz::stepGame(state, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(!state.ball.inFlight);
    assert(state.ball.carrierIndex == 3);
    assert(state.controlledOffenseIndex == 3);

    // 2. 30-yard first down progression
    blitz::startNewDrive(state, 20.0f);
    blitz::finishPlay(state, blitz::PlayOutcome::Tackled, 49.0f);
    assert(state.lastOutcome == blitz::PlayOutcome::Tackled);
    assert(state.down == 2);
    blitz::finishPlay(state, blitz::PlayOutcome::Tackled, 51.0f);
    assert(state.lastOutcome == blitz::PlayOutcome::FirstDown);
    assert(state.down == 1);
    assert(std::abs(state.firstDownLineYards - 81.0f) < 1e-4f);

    // 3. Unlimited late hits after the whistle (even on already-stunned defenders, no flags)
    blitz::startNewDrive(state, 20.0f);
    state.phase = blitz::GamePhase::PlayOver;
    state.playOverTimer = 1.45f;
    state.playOverTotalElapsed = 0.0f;
    state.lateHitsThisPlay = 0;
    const int baseLateHits = state.meta.lateHits;
    for (int h = 0; h < 12; ++h) {
        state.defense[0].x = state.offense[0].x + 30.0f;
        state.defense[0].y = state.offense[0].y;
        state.defense[0].stunTimer = 1.0f; // Already knocked down!
        blitz::InputState lateHit{};
        lateHit.actionXPressed = true;
        blitz::stepGame(state, lateHit, 1.0f / 60.0f);
    }
    assert(state.phase == blitz::GamePhase::PlayOver);
    assert(state.lateHitsThisPlay == 12);
    assert(state.meta.lateHits == baseLateHits + 12);

    // 4. Instant turnover fumbles
    // 4a. Exhausted turbo tackle forces instant fumble turnover (+3 def, fresh drive at 20yd)
    blitz::GameState fumbleState{};
    blitz::confirmDraftAndStart(fumbleState, 0);
    blitz::stepGame(fumbleState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(fumbleState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    fumbleState.offense[0].x = blitz::yardToX(35.0f); // QB past LOS
    fumbleState.turboMeter = 4.0f;                     // Exhausted!
    fumbleState.defense[0].x = fumbleState.offense[0].x + 5.0f;
    fumbleState.defense[0].y = fumbleState.offense[0].y;
    fumbleState.defense[0].stunTimer = 0.0f;
    blitz::stepGame(fumbleState, blitz::InputState{}, 1.0f / 60.0f);
    assert(fumbleState.phase == blitz::GamePhase::PlayOver);
    assert(fumbleState.lastOutcome == blitz::PlayOutcome::FumbleTurnover);
    assert(fumbleState.scoreDefense == 3);
    blitz::stepGame(fumbleState, confirm, 1.0f / 60.0f); // PlayOver -> fresh drive at 20yd
    assert(fumbleState.phase == blitz::GamePhase::PreSnap);
    assert(fumbleState.down == 1);
    assert(std::abs(fumbleState.lineOfScrimmageYards - 20.0f) < 1e-4f);
    fumbleState.playerOnOffense = true;
    blitz::setupPreSnapFormation(fumbleState);

    // 4b. MagneticBall secures ball against turbo exhaustion fumble
    blitz::grantRelic(fumbleState, blitz::RelicId::MagneticBall);
    blitz::stepGame(fumbleState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    fumbleState.offense[0].x = blitz::yardToX(30.0f);
    fumbleState.turboMeter = 2.0f;
    fumbleState.defense[0].x = fumbleState.offense[0].x + 5.0f;
    fumbleState.defense[0].y = fumbleState.offense[0].y;
    blitz::stepGame(fumbleState, blitz::InputState{}, 1.0f / 60.0f);
    assert(fumbleState.lastOutcome == blitz::PlayOutcome::Tackled);

    // 4c. Dive recovery hit forces fumble even with MagneticBall
    blitz::startNewDrive(fumbleState, 20.0f);
    blitz::stepGame(fumbleState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    fumbleState.diveRecoveryTimer = 0.20f;
    fumbleState.defense[0].x = fumbleState.offense[0].x + 4.0f;
    fumbleState.defense[0].y = fumbleState.offense[0].y;
    blitz::stepGame(fumbleState, blitz::InputState{}, 1.0f / 60.0f);
    assert(fumbleState.lastOutcome == blitz::PlayOutcome::FumbleTurnover);

    // 5. Turbo Meter & Street Moves
    // 5a. Wall-Run speed boost + Wall-Juke vault off top sideline
    blitz::GameState streetState{};
    blitz::confirmDraftAndStart(streetState, 0);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    streetState.offense[0].x = blitz::yardToX(35.0f);   // Past LOS
    streetState.offense[0].y = blitz::kFieldTopY + 24.0f;
    streetState.turboMeter = 100.0f;
    blitz::InputState wallRunInput{};
    wallRunInput.moveX = 1.0f;
    blitz::stepGame(streetState, wallRunInput, 1.0f / 60.0f);
    assert(streetState.wallRunActive);
    assert(streetState.turboMeter < 100.0f);
    assert(streetState.offense[0].vx > blitz::getArchetypeSpec(streetState.selectedArchetype).baseSpeed * 1.15f);

    // Trigger Wall-Juke with B near wall
    streetState.defense[0].x = streetState.offense[0].x + 30.0f;
    streetState.defense[0].y = streetState.offense[0].y + 10.0f;
    const float preWallJukeTurbo = streetState.turboMeter;
    const float preWallJukeY = streetState.offense[0].y;
    blitz::InputState jukeInput{};
    jukeInput.actionBPressed = true;
    blitz::stepGame(streetState, jukeInput, 1.0f / 60.0f);
    assert(streetState.wallJukeTimer > 0.25f);
    assert(streetState.turboMeter < preWallJukeTurbo - 10.0f);
    assert(streetState.offense[0].y > preWallJukeY); // Vaulted toward midfield
    assert(streetState.defense[0].stunTimer > 0.3f);

    // 5b. Open-field Spin Move evades tackle and stuns nearby defender
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    streetState.offense[0].x = blitz::yardToX(35.0f);
    streetState.offense[0].y = 360.0f;
    streetState.defense[0].x = streetState.offense[0].x + 12.0f;
    streetState.defense[0].y = streetState.offense[0].y;
    streetState.turboMeter = 80.0f;
    blitz::stepGame(streetState, jukeInput, 1.0f / 60.0f);
    assert(streetState.phase == blitz::GamePhase::LivePlay); // Evaded tackle!
    assert(streetState.spinTimer > 0.25f);
    assert(streetState.turboMeter < 70.0f);
    assert(streetState.defense[0].stunTimer > 0.3f);

    // 5c. Hurdle leaps over defender and grants +8 style turbo bonus
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    streetState.offense[0].x = blitz::yardToX(35.0f);
    streetState.offense[0].y = 360.0f;
    streetState.turboMeter = 60.0f;
    blitz::InputState hurdleInput{};
    hurdleInput.actionLBPressed = true;
    blitz::stepGame(streetState, hurdleInput, 1.0f / 60.0f);
    assert(streetState.hurdleTimer > 0.35f);
    assert(streetState.offense[0].z > 8.0f);
    // Step slightly so z stays > 8 while defender crosses underneath
    streetState.defense[0].x = streetState.offense[0].x + 8.0f;
    streetState.defense[0].y = streetState.offense[0].y;
    const float preBonusTurbo = streetState.turboMeter;
    blitz::stepGame(streetState, blitz::InputState{}, 1.0f / 60.0f);
    assert(streetState.phase == blitz::GamePhase::LivePlay); // Hurdled cleanly!
    assert(streetState.hurdleBonusAwarded);
    assert(streetState.turboMeter > preBonusTurbo + 5.0f);

    // 5d. Stiff-Arm shoves defender back and blocks tackle
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    streetState.offense[0].x = blitz::yardToX(35.0f);
    streetState.offense[0].y = 360.0f;
    streetState.defense[0].x = streetState.offense[0].x + 28.0f;
    streetState.defense[0].y = streetState.offense[0].y;
    const float preStiffDefX = streetState.defense[0].x;
    blitz::InputState stiffInput{};
    stiffInput.actionXPressed = true;
    blitz::stepGame(streetState, stiffInput, 1.0f / 60.0f);
    assert(streetState.phase == blitz::GamePhase::LivePlay);
    assert(streetState.stiffArmTimer > 0.25f);
    assert(streetState.defense[0].x > preStiffDefX + 20.0f);
    assert(streetState.defense[0].stunTimer > 0.5f);

    // 5e. Diving Catch while ball is in flight
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    assert(blitz::throwPassToReceiver(streetState, 1));
    assert(streetState.ball.inFlight);
    // Position ball slightly ahead of WR1 within expanded diving catch radius
    streetState.ball.x = streetState.offense[1].x + 48.0f;
    streetState.ball.y = streetState.offense[1].y;
    streetState.ball.vx = 0.0f;
    streetState.ball.vy = 0.0f;
    blitz::InputState diveCatchInput{};
    diveCatchInput.actionAPressed = true;
    blitz::stepGame(streetState, diveCatchInput, 1.0f / 60.0f);
    assert(!streetState.ball.inFlight);
    assert(streetState.ball.carrierIndex == 1);
    assert(streetState.controlledOffenseIndex == 1);
    assert(streetState.calloutBanner == "DIVING CATCH!");

    // 5f. Runner Dive for TD + Turbo gating when empty
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    streetState.offense[0].x = blitz::yardToX(98.5f);
    streetState.turboMeter = 50.0f;
    blitz::InputState diveInput{};
    diveInput.actionAPressed = true;
    diveInput.moveX = 1.0f;
    blitz::stepGame(streetState, diveInput, 1.0f / 60.0f);
    assert(streetState.diveTimer > 0.2f);
    for (int i = 0; i < 15 && streetState.phase == blitz::GamePhase::LivePlay; ++i) {
        blitz::stepGame(streetState, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(streetState.phase == blitz::GamePhase::PlayOver);
    assert(streetState.lastOutcome == blitz::PlayOutcome::Touchdown);

    // Low turbo gates Street moves unless PermanentOnFire
    blitz::startNewDrive(streetState, 20.0f);
    blitz::stepGame(streetState, confirm, 1.0f / 60.0f);
    streetState.offense[0].x = blitz::yardToX(35.0f);
    streetState.turboMeter = 3.0f;
    blitz::stepGame(streetState, jukeInput, 1.0f / 60.0f);
    assert(streetState.spinTimer == 0.0f);

    return 0;
}
