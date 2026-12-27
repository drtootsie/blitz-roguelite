#ifdef NDEBUG
#undef NDEBUG
#endif
#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <set>
#include <string>

int main() {
    blitz::InputState confirm{};
    confirm.actionAPressed = true;

    // 1. Metadata, Spec Completeness, and Draft Pool Coverage (#60 + #61)
    assert(static_cast<int>(blitz::RelicId::Count) == 12);
    assert(blitz::kRelics.size() == 12);
    assert(blitz::kStartingRelicCosts.size() == 12);
    assert(static_cast<int>(blitz::DuoRelicId::Count) == 7);
    assert(blitz::kDuoRelics.size() == 7);

    std::set<std::string> relicBadges;
    for (size_t i = 0; i < blitz::kRelics.size(); ++i) {
        const auto& spec = blitz::kRelics[i];
        assert(static_cast<size_t>(spec.id) == i);
        assert(std::string(spec.name).size() > 0);
        assert(std::string(spec.shortTag).size() > 0);
        assert(std::string(spec.hudBadge).size() > 0);
        assert(std::string(spec.descLine1).size() <= 25);
        assert(std::string(spec.descLine2).size() <= 24);
        if (i >= 6) {
            assert(std::string(spec.descLine1).size() <= 22);
            assert(std::string(spec.descLine2).size() <= 22);
        }
        relicBadges.insert(spec.hudBadge);
    }
    assert(relicBadges.size() == 12);

    std::set<std::string> duoBadges;
    for (size_t i = 0; i < blitz::kDuoRelics.size(); ++i) {
        const auto& duo = blitz::kDuoRelics[i];
        assert(static_cast<size_t>(duo.id) == i);
        assert(std::string(duo.name).size() > 0);
        assert(std::string(duo.hudBadge).size() > 0);
        assert(std::string(duo.desc).size() > 0);
        duoBadges.insert(duo.hudBadge);
    }
    assert(duoBadges.size() == 7);

    // Ensure new relics appear in draft choices across seeds/rounds
    bool sawNewRelicInDraft = false;
    for (int seed = 0; seed < 8; ++seed) {
        blitz::GameState draftState{};
        blitz::confirmDraftAndStart(draftState, seed);
        draftState.tournament.currentRound = 1;
        blitz::generateRelicChoices(draftState);
        assert(draftState.relicChoiceCount == 3);
        assert(draftState.relicChoices[0] != draftState.relicChoices[1]);
        assert(draftState.relicChoices[1] != draftState.relicChoices[2]);
        assert(draftState.relicChoices[0] != draftState.relicChoices[2]);
        for (int c = 0; c < 3; ++c) {
            if (static_cast<int>(draftState.relicChoices[static_cast<size_t>(c)]) >= 6) {
                sawNewRelicInDraft = true;
            }
        }
    }
    assert(sawNewRelicInDraft);

    // Legacy 6-char save migration + new starting relic round-trip persistence
    blitz::MetaProfile legacyMeta{};
    assert(blitz::deserializeMetaProfile("trophy_tokens=45\nunlocked_relics=000100\nequipped_starting_relic=3\n", legacyMeta));
    assert(blitz::isStartingRelicUnlocked(legacyMeta, blitz::RelicId::TeleportPass));
    assert(!blitz::isStartingRelicUnlocked(legacyMeta, blitz::RelicId::ChainMover));
    assert(legacyMeta.equippedStartingRelic == 3);

    blitz::MetaProfile newMeta{};
    newMeta.trophyTokens = 100;
    newMeta.unlockedStartingRelics[static_cast<size_t>(blitz::RelicId::ChainMover)] = true;
    newMeta.equippedStartingRelic = static_cast<int>(blitz::RelicId::ChainMover);
    const std::string serialized = blitz::serializeMetaProfile(newMeta);
    blitz::MetaProfile roundTripped{};
    assert(blitz::deserializeMetaProfile(serialized, roundTripped));
    assert(blitz::isStartingRelicUnlocked(roundTripped, blitz::RelicId::ChainMover));
    assert(roundTripped.equippedStartingRelic == static_cast<int>(blitz::RelicId::ChainMover));

    // 2. Relic #1: Rocket Arm (+35% pass speed, flatter arc, +10 GB on 25+ yd completion)
    blitz::GameState basePass{};
    blitz::confirmDraftAndStart(basePass, 0);
    blitz::stepGame(basePass, confirm, 1.0f / 60.0f);
    blitz::stepGame(basePass, confirm, 1.0f / 60.0f);
    assert(blitz::throwPassToReceiver(basePass, 1, false));
    const float basePassSpd = std::hypot(basePass.ball.vx, basePass.ball.vy);
    const float baseGrav = blitz::computePassGravity(basePass, false);

    blitz::GameState rocketPass{};
    blitz::confirmDraftAndStart(rocketPass, 0);
    blitz::grantRelic(rocketPass, blitz::RelicId::RocketArm);
    blitz::stepGame(rocketPass, confirm, 1.0f / 60.0f);
    blitz::stepGame(rocketPass, confirm, 1.0f / 60.0f);
    rocketPass.offense[1].x = rocketPass.offense[0].x + 28.0f * blitz::kPixelsPerYard;
    rocketPass.offense[1].y = rocketPass.offense[0].y;
    assert(blitz::throwPassToReceiver(rocketPass, 1, false));
    const float rocketPassSpd = std::hypot(rocketPass.ball.vx, rocketPass.ball.vy);
    const float rocketGrav = blitz::computePassGravity(rocketPass, false);
    assert(std::fabs(rocketPassSpd - basePassSpd * 1.35f) < 1.0f);
    assert(rocketGrav < baseGrav * 0.85f);
    for (int f = 0; f < 60 && rocketPass.ball.inFlight; ++f) {
        rocketPass.offense[1].x = rocketPass.ball.launchX + 28.0f * blitz::kPixelsPerYard;
        rocketPass.offense[1].y = rocketPass.offense[0].y;
        blitz::stepGame(rocketPass, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(!rocketPass.ball.inFlight);
    assert(rocketPass.ball.carrierIndex == 1);
    assert(rocketPass.gamebreakerMeter >= 25.0f); // 15 catch + 10 rocket 25+ yd bonus

    // 3. Relic #2: Greased Pig (slip 1st tackle per play, 2nd tackle drops carrier)
    blitz::GameState pigState{};
    blitz::confirmDraftAndStart(pigState, 0);
    blitz::grantRelic(pigState, blitz::RelicId::GreasedPig);
    blitz::stepGame(pigState, confirm, 1.0f / 60.0f);
    blitz::stepGame(pigState, confirm, 1.0f / 60.0f);
    pigState.offense[0].x = blitz::yardToX(35.0f);
    pigState.defense[0].x = pigState.offense[0].x + 5.0f;
    pigState.defense[0].y = pigState.offense[0].y;
    blitz::stepGame(pigState, blitz::InputState{}, 1.0f / 60.0f);
    assert(pigState.phase == blitz::GamePhase::LivePlay);
    assert(pigState.greasedSlipsUsedThisPlay == 1);
    assert(pigState.defense[0].stunTimer > 0.5f);
    // Second contact by non-stunned defender tackles normally
    pigState.defense[1].x = pigState.offense[0].x + 5.0f;
    pigState.defense[1].y = pigState.offense[0].y;
    pigState.defense[1].stunTimer = 0.0f;
    blitz::stepGame(pigState, blitz::InputState{}, 1.0f / 60.0f);
    assert(pigState.phase == blitz::GamePhase::PlayOver);
    assert(pigState.lastOutcome == blitz::PlayOutcome::Tackled);

    // 4. Relic #3: 4th-Down Assassin (+30% speed, +25% pass/catch, +2 TD pts only on 4th down)
    blitz::GameState fourthState{};
    blitz::confirmDraftAndStart(fourthState, 0);
    blitz::grantRelic(fourthState, blitz::RelicId::FourthDownAssassin);
    blitz::stepGame(fourthState, confirm, 1.0f / 60.0f);
    blitz::stepGame(fourthState, confirm, 1.0f / 60.0f);
    blitz::InputState runRight{};
    runRight.moveX = 1.0f;
    fourthState.down = 1;
    blitz::stepGame(fourthState, runRight, 1.0f / 60.0f);
    const float firstDownVx = fourthState.offense[0].vx;
    fourthState.down = 4;
    blitz::stepGame(fourthState, runRight, 1.0f / 60.0f);
    const float fourthDownVx = fourthState.offense[0].vx;
    assert(fourthDownVx > firstDownVx * 1.25f);
    fourthState.scoreOffense = 0;
    blitz::finishPlay(fourthState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(fourthState.scoreOffense == 9); // 7 + 2 4th-down assassin bonus

    // 5. Relic #4: Blitzkrieg (Defense +25% speed, +12px radius, square-hit forced fumble; CouchVersus guard)
    blitz::GameState blitzDef{};
    blitz::confirmDraftAndStart(blitzDef, 0);
    blitz::grantRelic(blitzDef, blitz::RelicId::Blitzkrieg);
    blitzDef.playerOnOffense = false;
    blitz::startNewDrive(blitzDef, 25.0f);
    blitz::stepGame(blitzDef, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    blitz::InputState defMove{};
    defMove.moveX = -1.0f;
    blitz::stepGame(blitzDef, defMove, 1.0f / 60.0f);
    const float baseDefSpd = blitz::getArchetypeSpec(blitzDef.selectedArchetype).baseSpeed;
    assert(std::fabs(std::fabs(blitzDef.defense[0].vx) - baseDefSpd * 1.25f) < 1.0f);
    // Square hit forces fumble turnover
    blitzDef.ball.inFlight = false;
    blitzDef.ball.carrierIndex = 0;
    blitzDef.offense[0].x = blitz::yardToX(30.0f);
    blitzDef.offense[0].y = 360.0f;
    blitzDef.defense[0].x = blitzDef.offense[0].x + 6.0f;
    blitzDef.defense[0].y = blitzDef.offense[0].y;
    blitz::stepGame(blitzDef, blitz::InputState{}, 1.0f / 60.0f);
    assert(blitzDef.phase == blitz::GamePhase::PlayOver);
    assert(blitzDef.lastOutcome == blitz::PlayOutcome::FumbleTurnover);

    // 6. Relic #5: Ice in Veins (2x GB gain, 10s GB duration, +20% clutch speed when tied/behind)
    blitz::GameState iceState{};
    blitz::confirmDraftAndStart(iceState, 0);
    blitz::grantRelic(iceState, blitz::RelicId::IceInVeins);
    blitz::stepGame(iceState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(iceState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    blitz::addGamebreakerMeter(iceState, 25.0f);
    assert(std::fabs(iceState.gamebreakerMeter - 50.0f) < 1e-4f);
    blitz::addGamebreakerMeter(iceState, 25.0f);
    assert(std::fabs(iceState.gamebreakerMeter - 100.0f) < 1e-4f);
    assert(iceState.scoreOffense == iceState.scoreDefense); // tied -> clutch active!
    assert(blitz::isIceInVeinsClutchActive(iceState));
    blitz::stepGame(iceState, runRight, 1.0f / 60.0f);
    const float clutchVx = iceState.offense[0].vx;
    iceState.scoreOffense = 7; // leading in Q1 -> clutch inactive
    assert(!blitz::isIceInVeinsClutchActive(iceState));
    blitz::stepGame(iceState, runRight, 1.0f / 60.0f);
    assert(clutchVx > iceState.offense[0].vx * 1.15f);
    assert(blitz::activateGamebreaker(iceState));
    assert(std::fabs(iceState.gamebreakerTimer - 10.0f) < 1e-4f);

    // 7. Relic #6: Chain Mover (20yd first downs, +1 pt & full turbo on 1st down; CouchVersus guard)
    blitz::GameState chainState{};
    blitz::confirmDraftAndStart(chainState, 0);
    blitz::grantRelic(chainState, blitz::RelicId::ChainMover);
    blitz::startNewDrive(chainState, 20.0f);
    assert(std::fabs(chainState.firstDownLineYards - 40.0f) < 1e-4f);
    chainState.turboMeter = 25.0f;
    blitz::finishPlay(chainState, blitz::PlayOutcome::Tackled, 41.0f);
    assert(chainState.lastOutcome == blitz::PlayOutcome::FirstDown);
    assert(chainState.down == 1);
    assert(std::fabs(chainState.firstDownLineYards - 61.0f) < 1e-4f);
    assert(std::fabs(chainState.turboMeter - 100.0f) < 1e-4f);
    assert(chainState.scoreOffense == 1);

    // CouchVersus guard: Team B on offense (!playerOnOffense) must not get Team A's 20yd line or award Team A +1 pt
    chainState.playerOnOffense = false;
    blitz::startNewDrive(chainState, 20.0f);
    assert(std::fabs(chainState.firstDownLineYards - 50.0f) < 1e-4f);
    const int savedOffScore = chainState.scoreOffense;
    blitz::finishPlay(chainState, blitz::PlayOutcome::FirstDown, 55.0f);
    assert(chainState.scoreOffense == savedOffScore);

    // 8. Duo #4: Cryo Cannon (RocketArm + IceInVeins)
    blitz::GameState cryoState{};
    blitz::confirmDraftAndStart(cryoState, 0);
    blitz::grantRelic(cryoState, blitz::RelicId::RocketArm);
    assert(blitz::findDuoPartner(cryoState, blitz::RelicId::IceInVeins) ==
           static_cast<int>(blitz::DuoRelicId::CryoCannon));
    blitz::grantRelic(cryoState, blitz::RelicId::IceInVeins);
    assert(blitz::hasDuoRelic(cryoState, blitz::DuoRelicId::CryoCannon));
    blitz::stepGame(cryoState, confirm, 1.0f / 60.0f);
    blitz::stepGame(cryoState, confirm, 1.0f / 60.0f);
    cryoState.signatureCooldown = 3.0f;
    cryoState.offense[1].x = cryoState.offense[0].x + 150.0f;
    cryoState.offense[1].y = cryoState.offense[0].y;
    assert(blitz::throwPassToReceiver(cryoState, 1, false));
    cryoState.defense[1].x = cryoState.offense[1].x + 40.0f;
    cryoState.defense[1].y = cryoState.offense[1].y;
    for (int f = 0; f < 40 && cryoState.ball.inFlight; ++f) {
        cryoState.offense[1].x = cryoState.ball.launchX + 150.0f;
        cryoState.offense[1].y = cryoState.offense[0].y;
        blitz::stepGame(cryoState, blitz::InputState{}, 1.0f / 60.0f);
    }
    assert(!cryoState.ball.inFlight);
    assert(cryoState.defense[1].stunTimer > 0.5f);
    assert(cryoState.signatureCooldown < 2.2f);

    // 9. Duo #5: Phantom Chain (GreasedPig + ChainMover -> 2 slips + surge + 2pt 1st downs)
    blitz::GameState phantomState{};
    blitz::confirmDraftAndStart(phantomState, 0);
    blitz::grantRelic(phantomState, blitz::RelicId::GreasedPig);
    assert(blitz::findDuoPartner(phantomState, blitz::RelicId::ChainMover) ==
           static_cast<int>(blitz::DuoRelicId::PhantomChain));
    blitz::grantRelic(phantomState, blitz::RelicId::ChainMover);
    assert(blitz::hasDuoRelic(phantomState, blitz::DuoRelicId::PhantomChain));
    blitz::stepGame(phantomState, confirm, 1.0f / 60.0f);
    blitz::stepGame(phantomState, confirm, 1.0f / 60.0f);
    phantomState.offense[0].x = blitz::yardToX(35.0f);
    phantomState.defense[0].x = phantomState.offense[0].x + 5.0f;
    phantomState.defense[0].y = phantomState.offense[0].y;
    blitz::stepGame(phantomState, blitz::InputState{}, 1.0f / 60.0f);
    assert(phantomState.greasedSlipsUsedThisPlay == 1);
    assert(phantomState.phantomSurgeTimer > 1.5f);
    phantomState.defense[1].x = phantomState.offense[0].x + 5.0f;
    phantomState.defense[1].y = phantomState.offense[0].y;
    blitz::stepGame(phantomState, blitz::InputState{}, 1.0f / 60.0f);
    assert(phantomState.phase == blitz::GamePhase::LivePlay);
    assert(phantomState.greasedSlipsUsedThisPlay == 2);
    blitz::finishPlay(phantomState, blitz::PlayOutcome::FirstDown, 65.0f);
    assert(phantomState.scoreOffense == 2);

    // 10. Duo #6: Thunder Blitz (Blitzkrieg + ExplosiveTackles -> 2x blasts on offense + def shockwave)
    blitz::GameState thunderState{};
    blitz::confirmDraftAndStart(thunderState, 0);
    blitz::grantRelic(thunderState, blitz::RelicId::Blitzkrieg);
    assert(blitz::findDuoPartner(thunderState, blitz::RelicId::ExplosiveTackles) ==
           static_cast<int>(blitz::DuoRelicId::ThunderBlitz));
    blitz::grantRelic(thunderState, blitz::RelicId::ExplosiveTackles);
    assert(blitz::hasDuoRelic(thunderState, blitz::DuoRelicId::ThunderBlitz));
    blitz::stepGame(thunderState, confirm, 1.0f / 60.0f);
    blitz::stepGame(thunderState, confirm, 1.0f / 60.0f);
    thunderState.defense[0].x = thunderState.offense[0].x + 12.0f;
    thunderState.defense[0].y = thunderState.offense[0].y;
    blitz::stepGame(thunderState, blitz::InputState{}, 1.0f / 60.0f);
    assert(thunderState.explosiveTackleCountThisPlay == 1);
    assert(thunderState.phase == blitz::GamePhase::LivePlay);
    thunderState.defense[1].x = thunderState.offense[0].x + 12.0f;
    thunderState.defense[1].y = thunderState.offense[0].y;
    blitz::stepGame(thunderState, blitz::InputState{}, 1.0f / 60.0f);
    assert(thunderState.explosiveTackleCountThisPlay == 2);
    assert(thunderState.phase == blitz::GamePhase::LivePlay);

    // Defensive Thunder Blitz shockwave stuns offensive blockers
    thunderState.playerOnOffense = false;
    blitz::startNewDrive(thunderState, 25.0f);
    blitz::stepGame(thunderState, confirm, 1.0f / 60.0f);
    thunderState.ball.inFlight = false;
    thunderState.ball.carrierIndex = 0;
    thunderState.offense[0].x = blitz::yardToX(30.0f);
    thunderState.offense[0].y = 360.0f;
    thunderState.offense[4].x = thunderState.offense[0].x + 45.0f;
    thunderState.offense[4].y = thunderState.offense[0].y;
    thunderState.defense[0].x = thunderState.offense[0].x + 8.0f;
    thunderState.defense[0].y = thunderState.offense[0].y;
    blitz::stepGame(thunderState, blitz::InputState{}, 1.0f / 60.0f);
    assert(thunderState.phase == blitz::GamePhase::PlayOver);
    assert(thunderState.offense[4].stunTimer > 0.8f);

    // 11. Duo #7: Clutch Reaper (FourthDownAssassin + PermanentOnFire -> 3rd/4th down overdrive + TD pts)
    blitz::GameState reaperState{};
    blitz::confirmDraftAndStart(reaperState, 0);
    blitz::grantRelic(reaperState, blitz::RelicId::FourthDownAssassin);
    assert(blitz::findDuoPartner(reaperState, blitz::RelicId::PermanentOnFire) ==
           static_cast<int>(blitz::DuoRelicId::ClutchReaper));
    blitz::grantRelic(reaperState, blitz::RelicId::PermanentOnFire);
    assert(blitz::hasDuoRelic(reaperState, blitz::DuoRelicId::ClutchReaper));
    reaperState.down = 3;
    reaperState.scoreOffense = 0;
    blitz::finishPlay(reaperState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(reaperState.scoreOffense == 9); // 7 + 2 ClutchReaper on 3rd down
    reaperState.down = 4;
    reaperState.scoreOffense = 0;
    blitz::finishPlay(reaperState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(reaperState.scoreOffense == 11); // 7 + 2 FourthDownAssassin + 2 ClutchReaper on 4th down

    // 12. CouchVersus isolation guard: Team A's RocketArm does not boost Team B when !playerOnOffense
    blitz::GameState vsGuard{};
    blitz::confirmDraftAndStart(vsGuard, 0);
    vsGuard.localPlayMode = blitz::LocalPlayMode::CouchVersus;
    vsGuard.localPlayerCount = 2;
    blitz::grantRelic(vsGuard, blitz::RelicId::RocketArm);
    vsGuard.playerOnOffense = false;
    blitz::startNewDrive(vsGuard, 20.0f);
    const std::array<blitz::InputState, blitz::kMaxLocalPlayers> vsSnap{{{}, confirm, {}, {}}};
    blitz::stepGame(vsGuard, vsSnap, 1.0f / 60.0f);
    assert(vsGuard.phase == blitz::GamePhase::LivePlay);
    assert(blitz::throwPassToReceiver(vsGuard, 1, false));
    const float teamBPassSpd = std::hypot(vsGuard.ball.vx, vsGuard.ball.vy);
    assert(std::fabs(teamBPassSpd - basePassSpd) < 1.0f);

    return 0;
}
