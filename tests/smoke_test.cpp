#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <string>

int main() {
    // 1. Verify all 4 archetypes exist with distinct stats & signatures
    const auto& speedster = blitz::getArchetypeSpec(blitz::ArchetypeId::Speedster);
    const auto& enforcer = blitz::getArchetypeSpec(blitz::ArchetypeId::Enforcer);
    const auto& sharpshooter = blitz::getArchetypeSpec(blitz::ArchetypeId::Sharpshooter);
    const auto& playmaker = blitz::getArchetypeSpec(blitz::ArchetypeId::Playmaker);

    assert(std::string(speedster.name) == "SPEEDSTER");
    assert(std::string(enforcer.name) == "ENFORCER");
    assert(std::string(sharpshooter.name) == "SHARPSHOOTER");
    assert(std::string(playmaker.name) == "PLAYMAKER");
    assert(speedster.turboSpeed > enforcer.turboSpeed);
    assert(enforcer.tackleForce > speedster.tackleForce);
    assert(sharpshooter.passSpeed > playmaker.passSpeed);
    assert(playmaker.catchRadius > enforcer.catchRadius);

    // 2. Draft navigation and confirmation
    blitz::GameState state{};
    assert(state.phase == blitz::GamePhase::Draft);
    assert(state.selectedArchetype == blitz::ArchetypeId::Speedster);

    blitz::InputState navLeft{};
    navLeft.navLeftPressed = true;
    blitz::stepGame(state, navLeft, 1.0f / 60.0f);
    assert(state.selectedArchetype == blitz::ArchetypeId::Playmaker); // wraps backward

    blitz::InputState navRight{};
    navRight.navRightPressed = true;
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedArchetype == blitz::ArchetypeId::Speedster); // wraps forward

    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.selectedArchetype == blitz::ArchetypeId::Enforcer);

    blitz::InputState confirm{};
    confirm.actionAPressed = true;
    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(state.down == 1);
    assert(std::abs(state.lineOfScrimmageYards - 20.0f) < 1e-4f);
    assert(std::abs(state.firstDownLineYards - 50.0f) < 1e-4f);

    // 3. Snap ball -> LivePlay
    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LivePlay);

    // 4. Enforcer signature (Shockwave Hit) stuns & knocks back nearby defenders
    state.defense[0].x = state.offense[0].x + 25.0f;
    state.defense[0].y = state.offense[0].y;
    const float prePushX = state.defense[0].x;
    blitz::InputState sigInput{};
    sigInput.actionYPressed = true;
    blitz::stepGame(state, sigInput, 1.0f / 60.0f);
    assert(state.signatureCooldown > 0.0f);
    assert(state.defense[0].stunTimer > 0.0f);
    assert(state.defense[0].x > prePushX);

    // 5. Passing & catching switches control to receiver
    blitz::selectArchetype(state, blitz::ArchetypeId::Sharpshooter);
    blitz::confirmDraftAndStart(state);
    blitz::stepGame(state, confirm, 1.0f / 60.0f); // snap

    const float wr1BeforeX = state.offense[1].x;
    blitz::InputState passX{};
    passX.actionXPressed = true;
    blitz::stepGame(state, passX, 1.0f / 60.0f);
    assert(state.ball.inFlight);
    assert(state.ball.carrierIndex == -1);
    assert(state.offense[1].x >= wr1BeforeX);

    // Step until ball is caught or play ends
    for (int i = 0; i < 120 && state.ball.inFlight; ++i) {
        blitz::stepGame(state, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(!state.ball.inFlight);
    assert(state.ball.carrierIndex == 1);
    assert(state.controlledOffenseIndex == 1);

    // 6. Touchdown scoring (+7)
    state.offense[1].x = blitz::kGoalRightX + 2.0f;
    blitz::stepGame(state, blitz::InputState{}, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::PlayOver);
    assert(state.lastOutcome == blitz::PlayOutcome::Touchdown);
    assert(state.scoreOffense == 7);

    // 7. 30-yard First Down & Turnover on Downs
    blitz::startNewDrive(state, 20.0f);
    blitz::finishPlay(state, blitz::PlayOutcome::Tackled, 52.0f);
    assert(state.lastOutcome == blitz::PlayOutcome::FirstDown);
    assert(state.down == 1);
    assert(std::abs(state.lineOfScrimmageYards - 52.0f) < 1e-4f);

    state.down = 4;
    blitz::finishPlay(state, blitz::PlayOutcome::Tackled, 55.0f);
    assert(state.lastOutcome == blitz::PlayOutcome::TurnoverOnDowns);
    assert(state.scoreDefense == 3);

    return 0;
}
