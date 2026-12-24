#include "blitz_core.hpp"

#include <cassert>
#include <cmath>

int main() {
    blitz::GameState state{};
    blitz::confirmDraftAndStart(state, 42);
    blitz::startCurrentRoundMatch(state);
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(state.selectedPlay == blitz::PlayCallId::DaBomb);
    assert(!state.audibleUsedThisPlay);

    // 1. 4-button quick playbook in PreSnap: X=DaBomb, Y=HailMary, B=QBSweep, LB=BlitzPackage
    {
        blitz::InputState in{};
        in.actionYPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::HailMary);
    }
    const float hailMarySafetyX = state.defense[3].x;

    {
        blitz::InputState in{};
        in.actionBPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::QBSweep);
    }
    const float qbSweepY = state.offense[0].y;
    const float midY = (blitz::kFieldTopY + blitz::kFieldBottomY) * 0.5f;
    assert(qbSweepY < midY); // QB aligned offset toward sweep side

    {
        blitz::InputState in{};
        in.actionLBPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::BlitzPackage);
    }
    // BlitzPackage brings safety closer to LOS than HailMary
    assert(state.defense[3].x < hailMarySafetyX);

    {
        blitz::InputState in{};
        in.actionXPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::DaBomb);
    }

    // Left/Right cycling in PreSnap
    {
        blitz::InputState in{};
        in.navRightPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::HailMary);
    }
    {
        blitz::InputState in{};
        in.navLeftPressed = true;
        blitz::stepGame(state, in, 0.016f);
        assert(state.selectedPlay == blitz::PlayCallId::DaBomb);
    }

    // 2. Snap ball and verify DaBomb pass speed bonus vs QBSweep
    {
        blitz::InputState snap{};
        snap.actionAPressed = true;
        blitz::stepGame(state, snap, 0.016f);
        assert(state.phase == blitz::GamePhase::LivePlay);
    }
    // Step a couple frames so receivers have route velocity
    for (int i = 0; i < 10; ++i) {
        blitz::stepGame(state, blitz::InputState{}, 0.016f);
    }
    assert(blitz::throwPassToReceiver(state, 1));
    const float daBombPassSpeed = std::hypot(state.ball.vx, state.ball.vy);
    const float baseSpecPassSpeed = blitz::getArchetypeSpec(state.selectedArchetype).passSpeed;
    assert(daBombPassSpeed > baseSpecPassSpeed * 1.08f);

    // 3. Live-play audible behind LOS: works once, updates selectedPlay & callout, cannot repeat
    blitz::setupPreSnapFormation(state);
    assert(state.phase == blitz::GamePhase::PreSnap);
    assert(!state.audibleUsedThisPlay);
    {
        blitz::InputState snap{};
        snap.actionAPressed = true;
        blitz::stepGame(state, snap, 0.016f);
        assert(state.phase == blitz::GamePhase::LivePlay);
    }
    const auto beforeAudible = state.selectedPlay;
    {
        blitz::InputState aud{};
        aud.audiblePressed = true;
        blitz::stepGame(state, aud, 0.016f);
        assert(state.audibleUsedThisPlay);
        assert(state.selectedPlay != beforeAudible);
        assert(state.calloutBanner.find("AUDIBLE:") == 0);
    }
    const auto afterFirstAudible = state.selectedPlay;
    {
        blitz::InputState aud2{};
        aud2.audiblePressed = true;
        blitz::stepGame(state, aud2, 0.016f);
        assert(state.selectedPlay == afterFirstAudible); // Only 1 audible per play
    }

    // 4. QBSweep gives QB speed boost vs DaBomb
    blitz::setupPreSnapFormation(state);
    blitz::selectPlayCall(state, blitz::PlayCallId::QBSweep);
    {
        blitz::InputState snap{};
        snap.actionAPressed = true;
        blitz::stepGame(state, snap, 0.016f);
    }
    const float qbSweepStartX = state.offense[0].x;
    {
        blitz::InputState runRight{};
        runRight.moveX = 1.0f;
        blitz::stepGame(state, runRight, 0.05f);
    }
    const float qbSweepDx = state.offense[0].x - qbSweepStartX;

    blitz::setupPreSnapFormation(state);
    blitz::selectPlayCall(state, blitz::PlayCallId::DaBomb);
    {
        blitz::InputState snap{};
        snap.actionAPressed = true;
        blitz::stepGame(state, snap, 0.016f);
    }
    const float daBombStartX = state.offense[0].x;
    {
        blitz::InputState runRight{};
        runRight.moveX = 1.0f;
        blitz::stepGame(state, runRight, 0.05f);
    }
    const float daBombDx = state.offense[0].x - daBombStartX;
    assert(qbSweepDx > daBombDx * 1.08f);

    // 5. BlitzPackage rushes more defenders immediately at snap
    blitz::setupPreSnapFormation(state);
    blitz::selectPlayCall(state, blitz::PlayCallId::BlitzPackage);
    {
        blitz::InputState snap{};
        snap.actionAPressed = true;
        blitz::stepGame(state, snap, 0.016f);
    }
    const float def4StartX = state.defense[4].x;
    blitz::stepGame(state, blitz::InputState{}, 0.05f);
    // Defender 4 rushes toward QB (leftward, decreasing X) instead of dropping into coverage
    assert(state.defense[4].x < def4StartX);

    return 0;
}
