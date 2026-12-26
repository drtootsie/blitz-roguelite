#include <cassert>
#include <cmath>

#include "blitz_core.hpp"

int main() {
    blitz::GameState state{};
    blitz::initTournament(state, 11);
    blitz::startCurrentRoundMatch(state);

    // PreSnap camera zooms in around line of scrimmage
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(state.camZoom > 1.05f);

    // Snap & throw pass -> camera widens toward 1.00f
    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    blitz::InputState passX{};
    passX.actionXPressed = true;
    blitz::stepGame(state, passX, 1.0f / 60.0f);
    assert(state.ball.inFlight == true);
    for (int i = 0; i < 15; ++i) {
        blitz::stepGame(state, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(state.camZoom < 1.08f);

    // Touchdown triggers hit-stop and impact VFX
    blitz::finishPlay(state, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(state.hitStopTimer > 0.0f);
    assert(state.impactVfxTimer > 0.0f);
    blitz::stepGame(state, blitz::InputState{}, 0.05f);
    blitz::stepGame(state, blitz::InputState{}, 0.05f);
    assert(state.hitStopTimer == 0.0f);

    return 0;
}
