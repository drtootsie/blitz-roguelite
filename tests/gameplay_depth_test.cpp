#ifdef NDEBUG
#undef NDEBUG
#endif
#include "blitz_core.hpp"

#include <cassert>
#include <cmath>

static bool hasSfx(const blitz::GameState& state, blitz::SfxId id) {
    return (state.pendingSfxMask & (1u << static_cast<uint8_t>(id))) != 0u;
}

int main() {
    // 1. #49 + #53: 3D ball.z arc physics & Lob vs Bullet passing
    blitz::GameState passState{};
    blitz::initTournament(passState, 11);
    blitz::startNewDrive(passState, 20.0f);
    blitz::InputState snap{};
    snap.actionAPressed = true;
    blitz::stepGame(passState, snap, 1.0f / 60.0f);
    assert(passState.phase == blitz::GamePhase::LivePlay);

    // Lob pass launches with higher vz and peaks higher than Bullet pass
    passState.offense[1].x = passState.offense[0].x + 260.0f;
    assert(blitz::throwPassToReceiver(passState, 1, false));
    assert(passState.ball.inFlight);
    assert(!passState.ball.isBulletPass);
    const float lobVz = passState.ball.vz;
    const float lobSpeed = std::hypot(passState.ball.vx, passState.ball.vy);
    for (int i = 0; i < 10; ++i) {
        blitz::stepGame(passState, blitz::InputState{}, 1.0f / 60.0f);
    }
    const float lobPeakZ = passState.ball.z;
    assert(lobPeakZ > 24.0f);

    // Bullet pass is significantly faster and lower-arc
    blitz::GameState bulletState{};
    blitz::initTournament(bulletState, 11);
    blitz::startNewDrive(bulletState, 20.0f);
    blitz::stepGame(bulletState, snap, 1.0f / 60.0f);
    bulletState.offense[1].x = bulletState.offense[0].x + 260.0f;
    assert(blitz::throwPassToReceiver(bulletState, 1, true));
    assert(bulletState.ball.isBulletPass);
    const float bulletVz = bulletState.ball.vz;
    const float bulletSpeed = std::hypot(bulletState.ball.vx, bulletState.ball.vy);
    assert(bulletSpeed > lobSpeed * 1.25f);
    assert(lobVz > bulletVz * 1.5f);

    // Long bullet pass (420px downfield) must stay aloft until caught (not drop to z=0 prematurely)
    blitz::GameState longBullet{};
    blitz::initTournament(longBullet, 11);
    longBullet.selectedArchetype = blitz::ArchetypeId::Enforcer;
    blitz::startNewDrive(longBullet, 20.0f);
    blitz::stepGame(longBullet, snap, 1.0f / 60.0f);
    longBullet.offense[1].x = longBullet.offense[0].x + 420.0f;
    longBullet.offense[1].y = longBullet.offense[0].y;
    assert(blitz::throwPassToReceiver(longBullet, 1, true));
    for (int f = 0; f < 45 && longBullet.ball.inFlight && longBullet.phase == blitz::GamePhase::LivePlay; ++f) {
        // Keep WR1 stationary at 420px so we test exact flight arc reach
        longBullet.offense[1].x = longBullet.ball.launchX + 420.0f;
        longBullet.offense[1].y = longBullet.offense[0].y;
        blitz::stepGame(longBullet, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(longBullet.phase == blitz::GamePhase::LivePlay);
    assert(!longBullet.ball.inFlight);
    assert(longBullet.ball.carrierIndex == 1);

    // 2. #54: User-timed DB jump interception on defense
    blitz::GameState intState{};
    blitz::initTournament(intState, 22);
    intState.playerOnOffense = false;
    blitz::startNewDrive(intState, 25.0f);
    blitz::stepGame(intState, snap, 1.0f / 60.0f);
    assert(intState.phase == blitz::GamePhase::LivePlay);

    intState.ball.inFlight = true;
    intState.ball.carrierIndex = -1;
    intState.ball.targetReceiver = 1;
    intState.ball.x = intState.defense[0].x + 6.0f;
    intState.ball.y = intState.defense[0].y;
    intState.ball.vx = 0.0f;
    intState.ball.vy = 0.0f;
    intState.ball.z = 34.0f; // Overhead lob height — requires DB leap!
    intState.ball.vz = 0.0f;
    intState.ball.maxFlightTime = 2.0f;

    blitz::InputState leap{};
    leap.actionAPressed = true;
    blitz::stepGame(intState, leap, 1.0f / 60.0f);
    assert(intState.defJumpTimer > 0.0f || intState.lastPlayWasInterception);
    for (int f = 0; f < 10 && intState.phase == blitz::GamePhase::LivePlay; ++f) {
        blitz::stepGame(intState, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(intState.phase == blitz::GamePhase::PlayOver);
    assert(intState.lastOutcome == blitz::PlayOutcome::FumbleTurnover);
    assert(intState.lastPlayWasInterception);
    assert(intState.calloutBanner == "INTERCEPTED! +3");
    assert(hasSfx(intState, blitz::SfxId::TurnoverStinger));

    // Non-leaping defender at chest-high pass (12 < z <= 22) produces Pass Breakup (Incomplete)
    blitz::GameState pbuState{};
    blitz::initTournament(pbuState, 22);
    pbuState.playerOnOffense = false;
    blitz::startNewDrive(pbuState, 25.0f);
    blitz::stepGame(pbuState, snap, 1.0f / 60.0f);
    pbuState.ball.inFlight = true;
    pbuState.ball.carrierIndex = -1;
    pbuState.ball.targetReceiver = 1;
    pbuState.ball.x = pbuState.defense[0].x + 6.0f;
    pbuState.ball.y = pbuState.defense[0].y;
    pbuState.ball.vx = 0.0f;
    pbuState.ball.vy = 0.0f;
    pbuState.ball.z = 18.0f;
    pbuState.ball.vz = 0.0f;
    pbuState.ball.maxFlightTime = 2.0f;
    blitz::stepGame(pbuState, blitz::InputState{}, 1.0f / 60.0f);
    assert(pbuState.phase == blitz::GamePhase::PlayOver);
    assert(pbuState.lastOutcome == blitz::PlayOutcome::Incomplete);
    assert(pbuState.calloutBanner == "PASS BREAKUP!");

    // 3. #55: Pre-Snap 2-Point Conversion Blitz PAT after Touchdown
    blitz::GameState patState{};
    blitz::initTournament(patState, 33);
    blitz::startNewDrive(patState, 20.0f);
    blitz::finishPlay(patState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(patState.scoreOffense == 7);
    assert(patState.patChoiceAvailable);

    blitz::InputState goFor2{};
    goFor2.actionXPressed = true;
    blitz::stepGame(patState, goFor2, 1.0f / 60.0f);
    assert(patState.phase == blitz::GamePhase::PreSnap);
    assert(patState.patAttemptActive);
    assert(patState.scoreOffense == 6); // Auto +1 kick removed for 2-pt gamble
    assert(std::fabs(patState.lineOfScrimmageYards - 95.0f) < 0.01f);

    blitz::finishPlay(patState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(patState.scoreOffense == 8); // 6 + 2 conversion!
    assert(!patState.patAttemptActive);
    assert(patState.calloutBanner == "2-PT CONVERSION! +2");

    // 4. #56: 8-Play Offensive Playbook across 4 Formations
    const auto& playbook = blitz::getOffensePlayTable();
    assert(playbook.size() == 8);
    blitz::GameState pbState{};
    blitz::initTournament(pbState, 44);
    blitz::startNewDrive(pbState, 20.0f);
    pbState.selectedOffensePlay = blitz::OffensePlayId::GoalLineDive;
    blitz::setupPreSnapFormation(pbState);
    const float glWr1Y = pbState.offense[1].y;
    pbState.selectedOffensePlay = blitz::OffensePlayId::HailMary;
    blitz::setupPreSnapFormation(pbState);
    assert(std::fabs(pbState.offense[1].y - glWr1Y) > 30.0f);

    // 5. #66: 1st Down & 4th Down Stinger SFX emissions
    blitz::GameState sfxState{};
    blitz::initTournament(sfxState, 55);
    blitz::startNewDrive(sfxState, 20.0f);
    blitz::finishPlay(sfxState, blitz::PlayOutcome::FirstDown, 55.0f);
    assert(hasSfx(sfxState, blitz::SfxId::FirstDownStinger));

    sfxState.pendingSfxMask = 0;
    sfxState.down = blitz::kMaxDowns;
    sfxState.playerOnOffense = false;
    blitz::finishPlay(sfxState, blitz::PlayOutcome::Incomplete, 40.0f);
    assert(sfxState.lastOutcome == blitz::PlayOutcome::TurnoverOnDowns);
    assert(hasSfx(sfxState, blitz::SfxId::FourthDownStinger));
    assert(hasSfx(sfxState, blitz::SfxId::TurnoverStinger));

    return 0;
}
