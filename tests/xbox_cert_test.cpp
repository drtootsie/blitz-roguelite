#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

int main() {
    // 1. 10-foot TV safe-zone HUD margins (5% overscan on 1280x720)
    assert(blitz::kTvSafeLeft == 64);
    assert(blitz::kTvSafeRight == 1216);
    assert(blitz::kTvSafeTop == 36);
    assert(blitz::kTvSafeBottom == 684);

    assert(blitz::isInsideSafeZone(blitz::kTvSafeLeft + 16, blitz::kTvSafeTop, 400, 16));
    assert(blitz::isInsideSafeZone(blitz::kTvSafeLeft, blitz::kTvSafeBottom - 20, 400, 16));
    assert(!blitz::isInsideSafeZone(10, 10, 100, 16));
    assert(!blitz::isInsideSafeZone(1150, 600, 100, 16));

    const auto clampedTopLeft = blitz::clampToSafeZone(0, 0, 120, 24);
    assert(clampedTopLeft.x == blitz::kTvSafeLeft);
    assert(clampedTopLeft.y == blitz::kTvSafeTop);
    assert(blitz::isInsideSafeZone(clampedTopLeft.x, clampedTopLeft.y, clampedTopLeft.w, clampedTopLeft.h));

    const auto clampedBottomRight = blitz::clampToSafeZone(1240, 700, 120, 24);
    assert(clampedBottomRight.x + clampedBottomRight.w == blitz::kTvSafeRight);
    assert(clampedBottomRight.y + clampedBottomRight.h == blitz::kTvSafeBottom);
    assert(blitz::isInsideSafeZone(clampedBottomRight.x, clampedBottomRight.y, clampedBottomRight.w, clampedBottomRight.h));

    // 2. Controller disconnect prompt & auto-pause (XR-045)
    blitz::GameState ctrlState{};
    blitz::InputState confirm{};
    confirm.actionAPressed = true;

    blitz::onControllerConnected(ctrlState);
    assert(ctrlState.controllerConnected);
    assert(ctrlState.hadControllerEver);
    assert(!ctrlState.controllerDisconnectedPause);

    blitz::confirmDraftAndStart(ctrlState, 0);
    blitz::stepGame(ctrlState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(ctrlState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    assert(ctrlState.phase == blitz::GamePhase::LivePlay);

    // Disconnect controller mid-play -> freezes simulation
    blitz::onControllerDisconnected(ctrlState);
    assert(!ctrlState.controllerConnected);
    assert(ctrlState.controllerDisconnectedPause);

    const float prePauseX = ctrlState.offense[0].x;
    const float prePauseElapsed = ctrlState.playElapsed;
    blitz::InputState moveRight{};
    moveRight.moveX = 1.0f;
    blitz::stepGame(ctrlState, moveRight, 1.0f / 60.0f);
    assert(ctrlState.offense[0].x == prePauseX);
    assert(ctrlState.playElapsed == prePauseElapsed);

    // Reconnect controller, then press A to resume
    blitz::onControllerConnected(ctrlState);
    assert(ctrlState.controllerConnected);
    assert(ctrlState.controllerDisconnectedPause); // Still paused until A is pressed
    blitz::stepGame(ctrlState, confirm, 1.0f / 60.0f);
    assert(!ctrlState.controllerDisconnectedPause);
    assert(ctrlState.playElapsed == prePauseElapsed); // A-press consumed by resume

    // Subsequent step advances normally
    blitz::stepGame(ctrlState, moveRight, 1.0f / 60.0f);
    assert(ctrlState.playElapsed > prePauseElapsed);

    // Keyboard fallback (B) when controller stays disconnected
    blitz::onControllerDisconnected(ctrlState);
    assert(ctrlState.controllerDisconnectedPause);
    blitz::InputState fallbackB{};
    fallbackB.actionBPressed = true;
    blitz::stepGame(ctrlState, fallbackB, 1.0f / 60.0f);
    assert(!ctrlState.controllerDisconnectedPause);

    // 3. Suspend / Resume state saving (XR-014 / UWP PLM)
    const std::string tempSavePath = "xbox_cert_test_meta.ini";
    std::remove(tempSavePath.c_str());

    blitz::GameState suspendState{};
    suspendState.meta.trophyTokens = 42;
    suspendState.meta.lateHits = 17;
    suspendState.metaDirty = true;

    blitz::confirmDraftAndStart(suspendState, 0);
    blitz::stepGame(suspendState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(suspendState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay

    blitz::onAppSuspend(suspendState, tempSavePath);
    assert(suspendState.suspended);
    assert(suspendState.suspendCount == 1);
    assert(!suspendState.metaDirty);

    // Simulation frozen while suspended
    const float preSuspendElapsed = suspendState.playElapsed;
    blitz::stepGame(suspendState, moveRight, 1.0f / 60.0f);
    assert(suspendState.playElapsed == preSuspendElapsed);

    // Verify persisted meta file reloads cleanly
    blitz::MetaProfile reloaded{};
    assert(blitz::loadMetaProfileFromFile(tempSavePath, reloaded));
    assert(reloaded.trophyTokens == 42);
    assert(reloaded.lateHits == 17);
    std::remove(tempSavePath.c_str());

    // Resume restores active stepping
    blitz::onAppResume(suspendState);
    assert(!suspendState.suspended);
    blitz::stepGame(suspendState, moveRight, 1.0f / 60.0f);
    assert(suspendState.playElapsed > preSuspendElapsed);

    // 4. Zero-crash stability guards (NaN / Inf dt and inputs)
    blitz::InputState nanInput{};
    nanInput.moveX = std::numeric_limits<float>::quiet_NaN();
    nanInput.moveY = std::numeric_limits<float>::infinity();
    blitz::stepGame(suspendState, nanInput, std::numeric_limits<float>::quiet_NaN());
    blitz::stepGame(suspendState, nanInput, std::numeric_limits<float>::infinity());
    blitz::stepGame(suspendState, nanInput, -0.5f);
    blitz::stepGame(suspendState, nanInput, 1.0f / 60.0f);
    assert(std::isfinite(suspendState.offense[0].x));
    assert(std::isfinite(suspendState.offense[0].y));

    return 0;
}
