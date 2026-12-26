#include <cassert>
#include <cmath>
#include <string>

#include "blitz_core.hpp"

int main() {
    // 1. PreSnap play calling cycles through all 4 offensive plays and updates formation
    blitz::GameState state{};
    blitz::initTournament(state, 42);
    blitz::startNewDrive(state, 20.0f);
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::DaBomb);
    const float daBombQbY = state.offense[0].y;

    blitz::InputState navRight{};
    navRight.navRightPressed = true;
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::HailMary);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::QbSweep);
    assert(std::fabs(state.offense[0].y - daBombQbY) > 1.0f);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::SlantBlitz);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::ScreenPass);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::JetSweep);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::CornerPost);

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::GoalLineDive);

    // Wrap around back to DaBomb
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedOffensePlay == blitz::OffensePlayId::DaBomb);

    // 2. Route directions are unit-length and differ by play
    float dx1 = 0.0f, dy1 = 0.0f;
    float dx2 = 0.0f, dy2 = 0.0f;
    blitz::getReceiverRouteDir(blitz::OffensePlayId::DaBomb, 1, 0.5f, dx1, dy1);
    blitz::getReceiverRouteDir(blitz::OffensePlayId::SlantBlitz, 1, 0.5f, dx2, dy2);
    assert(std::fabs(std::hypot(dx1, dy1) - 1.0f) < 1e-4f);
    assert(std::fabs(std::hypot(dx2, dy2) - 1.0f) < 1e-4f);
    assert(std::fabs(dy1 - dy2) > 0.1f);

    // 3. Tutorial toggle in PreSnap via Y and persistence in MetaProfile
    assert(state.meta.tutorialEnabled == true);
    assert(state.tutorialDismissedThisRun == false);
    blitz::InputState toggleTut{};
    toggleTut.actionYPressed = true;
    blitz::stepGame(state, toggleTut, 1.0f / 60.0f);
    assert(state.tutorialDismissedThisRun == true);

    state.meta.tutorialEnabled = false;
    const std::string saved = blitz::serializeMetaProfile(state.meta);
    blitz::MetaProfile loaded{};
    assert(blitz::deserializeMetaProfile(saved, loaded));
    assert(loaded.tutorialEnabled == false);

    // 4. Snap ball transitions to LivePlay
    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(state, snap, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    return 0;
}
