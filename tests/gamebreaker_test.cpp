#include <cassert>
#include <cmath>

#include "blitz_core.hpp"

int main() {
    blitz::GameState state{};
    blitz::initTournament(state, 9);
    blitz::startCurrentRoundMatch(state);

    // 1. PreSnap LB cycles quarter length 60 -> 90 -> 120 -> 60
    assert(state.meta.quarterLengthSeconds == 60);
    blitz::InputState lb{};
    lb.actionLBPressed = true;
    blitz::stepGame(state, lb, 1.0f / 60.0f);
    assert(state.meta.quarterLengthSeconds == 90);
    assert(state.quarterClockSeconds == 90.0f);
    blitz::stepGame(state, lb, 1.0f / 60.0f);
    assert(state.meta.quarterLengthSeconds == 120);
    blitz::stepGame(state, lb, 1.0f / 60.0f);
    assert(state.meta.quarterLengthSeconds == 60);

    // 2. Gamebreaker Meter fills and activates via Y in LivePlay
    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    blitz::addGamebreakerMeter(state, 100.0f);
    assert(state.gamebreakerMeter == 100.0f);

    blitz::InputState triggerY{};
    triggerY.actionYPressed = true;
    blitz::stepGame(state, triggerY, 1.0f / 60.0f);
    assert(state.gamebreakerTimer > 7.5f);
    assert(state.gamebreakerMeter == 0.0f);

    // 3. Gamebreaker auto-sheds first tackle and scores 2x TD points (14 pts)
    state.offense[0].x = blitz::yardToX(45.0f);
    state.defense[0].x = state.offense[0].x + 4.0f;
    state.defense[0].y = state.offense[0].y;
    blitz::stepGame(state, blitz::InputState{}, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay); // Shed tackle!
    assert(state.gamebreakerShieldUsed == true);

    blitz::finishPlay(state, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(state.scoreOffense == 14); // 7 * 2x Gamebreaker!

    // 4. Lateral pitch pass to trailing teammate
    blitz::startNewDrive(state, 20.0f);
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    state.offense[0].x = blitz::yardToX(35.0f); // Past LOS
    state.offense[4].x = blitz::yardToX(31.0f); // Trailing RB
    state.offense[4].y = state.offense[0].y + 20.0f;
    blitz::InputState lateral{};
    lateral.actionRBPressed = true;
    blitz::stepGame(state, lateral, 1.0f / 60.0f);
    assert(state.ball.inFlight == true);
    assert(state.ball.targetReceiver == 4);
    assert((state.pendingSfxMask & (1u << static_cast<uint8_t>(blitz::SfxId::LateralPitch))) != 0u);

    return 0;
}
