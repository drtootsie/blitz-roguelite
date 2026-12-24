#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <string>

namespace {

bool hasSfx(const blitz::GameState& state, blitz::SfxId id) {
    return (state.pendingSfxMask & (1u << static_cast<uint8_t>(id))) != 0u;
}

} // namespace

int main() {
    // 1. Title screen navigation: Play -> Draft, Locker Room -> Title, Settings tuning, Quit
    blitz::GameState state{};
    state.phase = blitz::GamePhase::Title;
    assert(state.titleCursor == 0);

    blitz::InputState navDown{};
    navDown.navDownPressed = true;
    blitz::InputState navUp{};
    navUp.navUpPressed = true;
    blitz::InputState navLeft{};
    navLeft.navLeftPressed = true;
    blitz::InputState navRight{};
    navRight.navRightPressed = true;
    blitz::InputState confirm{};
    confirm.actionAPressed = true;
    blitz::InputState backB{};
    backB.actionBPressed = true;
    blitz::InputState pause{};
    pause.pausePressed = true;

    // Title -> LockerRoom -> back to Title
    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleCursor == 1);
    assert(hasSfx(state, blitz::SfxId::MenuMove));
    state.pendingSfxMask = 0;

    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::LockerRoom);
    assert(state.lockerReturnPhase == blitz::GamePhase::Title);
    assert(hasSfx(state, blitz::SfxId::MenuConfirm));

    blitz::stepGame(state, backB, 1.0f / 60.0f);
    assert(state.phase == blitz::GamePhase::Title);

    // Title -> Settings -> tune Volume, Rumble, Deadzone, Safe Zone -> Back
    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleCursor == 2);
    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.titleSettingsOpen);
    assert(state.titleSettingsCursor == 0);

    const int initialVol = state.meta.sfxVolume;
    blitz::stepGame(state, navLeft, 1.0f / 60.0f);
    assert(state.meta.sfxVolume == initialVol - 10);
    assert(state.metaDirty);

    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleSettingsCursor == 1);
    const bool initialRumble = state.meta.rumbleEnabled;
    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.meta.rumbleEnabled == !initialRumble);

    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleSettingsCursor == 2);
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(std::abs(state.meta.stickDeadzone - 0.25f) < 1e-4f);

    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleSettingsCursor == 3);
    blitz::stepGame(state, navRight, 1.0f / 60.0f);
    assert(state.meta.hudSafeZonePct == 6);

    blitz::stepGame(state, backB, 1.0f / 60.0f);
    assert(!state.titleSettingsOpen);

    // Title -> Quit
    blitz::stepGame(state, navDown, 1.0f / 60.0f);
    assert(state.titleCursor == 3);
    blitz::stepGame(state, confirm, 1.0f / 60.0f);
    assert(state.quitRequested);

    // 2. MetaProfile serialization round-trip for U1 settings
    state.meta.sfxVolume = 60;
    state.meta.rumbleEnabled = false;
    state.meta.stickDeadzone = 0.30f;
    state.meta.hudSafeZonePct = 8;
    const std::string ini = blitz::serializeMetaProfile(state.meta);
    blitz::MetaProfile reloaded{};
    assert(blitz::deserializeMetaProfile(ini, reloaded));
    assert(reloaded.sfxVolume == 60);
    assert(reloaded.rumbleEnabled == false);
    assert(std::abs(reloaded.stickDeadzone - 0.30f) < 1e-4f);
    assert(reloaded.hudSafeZonePct == 8);

    // 3. Pause menu during LivePlay: Resume, Settings, Quit to Title
    blitz::GameState match{};
    blitz::confirmDraftAndStart(match, 0);
    blitz::stepGame(match, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(match, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    assert(match.phase == blitz::GamePhase::LivePlay);
    assert(hasSfx(match, blitz::SfxId::Whistle));
    match.pendingSfxMask = 0;

    blitz::stepGame(match, pause, 1.0f / 60.0f);
    assert(match.phase == blitz::GamePhase::Paused);
    assert(match.pausedFromPhase == blitz::GamePhase::LivePlay);
    assert(match.pauseCursor == 0);

    // Resume restores LivePlay
    blitz::stepGame(match, confirm, 1.0f / 60.0f);
    assert(match.phase == blitz::GamePhase::LivePlay);

    // Pause -> Quit to Title (cursor 5)
    blitz::stepGame(match, pause, 1.0f / 60.0f);
    assert(match.phase == blitz::GamePhase::Paused);
    blitz::stepGame(match, navUp, 1.0f / 60.0f); // wraps 0 -> 5
    assert(match.pauseCursor == 5);
    blitz::stepGame(match, confirm, 1.0f / 60.0f);
    assert(match.phase == blitz::GamePhase::Title);

    // 4. GameOver menu (eliminated / champion in MatchOver): New Run, Locker Room, Main Title
    blitz::GameState over{};
    over.phase = blitz::GamePhase::MatchOver;
    over.tournament.eliminated = true;
    over.gameOverCursor = 0;
    blitz::stepGame(over, navDown, 1.0f / 60.0f);
    assert(over.gameOverCursor == 1);
    blitz::stepGame(over, navDown, 1.0f / 60.0f);
    assert(over.gameOverCursor == 2);
    blitz::stepGame(over, confirm, 1.0f / 60.0f);
    assert(over.phase == blitz::GamePhase::Title);

    over.phase = blitz::GamePhase::MatchOver;
    over.tournament.champion = true;
    over.gameOverCursor = 1;
    blitz::stepGame(over, confirm, 1.0f / 60.0f);
    assert(over.phase == blitz::GamePhase::LockerRoom);

    // 5. Radial deadzone math
    float dx = 0.0f, dy = 0.0f;
    blitz::applyRadialDeadzone(0.10f, 0.10f, 0.20f, dx, dy); // mag ~0.141 < 0.20
    assert(dx == 0.0f && dy == 0.0f);

    blitz::applyRadialDeadzone(0.60f, 0.0f, 0.20f, dx, dy); // rescaled (0.6-0.2)/0.8 = 0.5
    assert(std::abs(dx - 0.5f) < 1e-4f && std::abs(dy) < 1e-4f);

    blitz::applyRadialDeadzone(1.0f, 1.0f, 0.20f, dx, dy); // clamped to unit circle
    assert(std::abs(std::hypot(dx, dy) - 1.0f) < 1e-4f);

    // 6. HUD safe-zone scaling math
    const auto s0 = blitz::computeSafeZoneRect(1280, 720, 0);
    assert(s0.x == 0 && s0.y == 0 && s0.w == 1280 && s0.h == 720);
    const auto s5 = blitz::computeSafeZoneRect(1280, 720, 5);
    assert(s5.x == 64 && s5.y == 36 && s5.w == 1152 && s5.h == 648);
    const auto s10 = blitz::computeSafeZoneRect(1280, 720, 10);
    assert(s10.x == 128 && s10.y == 72 && s10.w == 1024 && s10.h == 576);

    // 7. SFX & Rumble emissions on Touchdown and Rumble-disabled suppression
    blitz::GameState playState{};
    blitz::confirmDraftAndStart(playState, 0);
    blitz::stepGame(playState, confirm, 1.0f / 60.0f); // PreSnap
    blitz::stepGame(playState, confirm, 1.0f / 60.0f); // LivePlay
    playState.pendingSfxMask = 0;
    playState.pendingRumbleMs = 0;
    blitz::finishPlay(playState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(hasSfx(playState, blitz::SfxId::TouchdownHorn));
    assert(hasSfx(playState, blitz::SfxId::CrowdCheer));
    assert(playState.pendingRumbleMs >= 300);

    playState.meta.rumbleEnabled = false;
    playState.pendingRumbleMs = 0;
    playState.pendingRumbleLow = 0;
    playState.pendingRumbleHigh = 0;
    blitz::finishPlay(playState, blitz::PlayOutcome::Tackled, 30.0f);
    assert(playState.pendingRumbleMs == 0);
    assert(hasSfx(playState, blitz::SfxId::Whistle));
    assert(hasSfx(playState, blitz::SfxId::Hit));

    return 0;
}
