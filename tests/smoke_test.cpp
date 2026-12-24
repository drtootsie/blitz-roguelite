#include "blitz_core.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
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
    assert(state.phase == blitz::GamePhase::Bracket);
    assert(state.tournament.currentRound == 0);
    assert(state.tournament.round1Slots[0] == -1);
    assert(state.tournament.round1Slots[15] == state.tournament.bossTeamId);

    // Start Round 1 match from Bracket -> PreSnap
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
    assert(state.phase == blitz::GamePhase::Bracket);
    blitz::stepGame(state, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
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

    // 8. Boss teams & Rival Scouting verification
    assert(std::string(blitz::getTeamSpec(6).name) == "GRIDIRON TITANS");
    assert(std::string(blitz::getTeamSpec(7).name) == "MONSTAR FIVE");
    assert(std::string(blitz::getTeamSpec(8).name) == "IRON STRIKERS");
    assert(blitz::getTeamSpec(6).isBoss);
    assert(blitz::getTeamSpec(7).isBoss);
    assert(blitz::getTeamSpec(8).isBoss);
    assert(!blitz::getTeamSpec(0).isBoss);
    assert(blitz::getTeamSpec(6).defenseSpeed > blitz::getTeamSpec(0).defenseSpeed);

    // 9. 4-round knockout tournament bracket + scouting toggle + Boss Final + Championship
    blitz::GameState tourney{};
    blitz::confirmDraftAndStart(tourney, 1); // Seed 1 -> Monstar Five (7)
    assert(tourney.phase == blitz::GamePhase::Bracket);
    assert(tourney.tournament.bossTeamId == 7);
    assert(!tourney.tournament.scoutingBossPreview);
    assert(blitz::getScoutedTeamId(tourney) == blitz::getCurrentOpponentId(tourney));

    // Toggle boss scouting preview with Y
    blitz::InputState scoutToggle{};
    scoutToggle.actionYPressed = true;
    blitz::stepGame(tourney, scoutToggle, 1.0f / 60.0f);
    assert(tourney.tournament.scoutingBossPreview);
    assert(blitz::getScoutedTeamId(tourney) == 7);

    // Play & win Rounds 1, 2, 3, and 4 (Boss Final)
    for (int r = 0; r < blitz::kTotalRounds; ++r) {
        assert(tourney.phase == blitz::GamePhase::Bracket);
        assert(tourney.tournament.currentRound == r);
        if (r == 3) {
            assert(blitz::getCurrentOpponentId(tourney) == 7);
            assert(blitz::getTeamSpec(blitz::getCurrentOpponentId(tourney)).isBoss);
        }

        // Bracket -> PreSnap
        blitz::stepGame(tourney, confirm, 1.0f / 60.0f);
        assert(tourney.phase == blitz::GamePhase::PreSnap);
        assert(tourney.scoreOffense == 0 && tourney.scoreDefense == 0);

        // Score two TDs to reach kMatchTargetScore (14)
        tourney.scoreOffense = 7;
        blitz::finishPlay(tourney, blitz::PlayOutcome::Touchdown, 100.0f);
        assert(tourney.scoreOffense >= blitz::kMatchTargetScore);
        assert(tourney.phase == blitz::GamePhase::PlayOver);

        // PlayOver -> MatchOver
        blitz::stepGame(tourney, confirm, 1.0f / 60.0f);
        assert(tourney.phase == blitz::GamePhase::MatchOver);
        assert(tourney.tournament.wins == r + 1);

        // MatchOver -> RelicDraft (rounds 0..2) -> Bracket (or Draft if Champion)
        blitz::stepGame(tourney, confirm, 1.0f / 60.0f);
        if (r < blitz::kTotalRounds - 1) {
            assert(tourney.phase == blitz::GamePhase::RelicDraft);
            assert(tourney.relicChoiceCount == 3);
            blitz::stepGame(tourney, confirm, 1.0f / 60.0f);
        }
    }
    assert(tourney.tournament.champion);
    assert(tourney.phase == blitz::GamePhase::Draft);
    assert(tourney.tournament.runSeed == 2);
    assert(blitz::countOwnedRelics(tourney) == 3);

    // 10. Knockout elimination on defense reaching kMatchTargetScore
    blitz::confirmDraftAndStart(tourney, 2); // Seed 2 -> Iron Strikers (8)
    assert(tourney.tournament.bossTeamId == 8);
    blitz::stepGame(tourney, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    tourney.scoreDefense = blitz::kMatchTargetScore;
    blitz::finishPlay(tourney, blitz::PlayOutcome::Tackled, 25.0f);
    blitz::stepGame(tourney, confirm, 1.0f / 60.0f); // PlayOver -> MatchOver
    assert(tourney.phase == blitz::GamePhase::MatchOver);
    assert(tourney.tournament.eliminated);
    assert(tourney.tournament.losses == 1);
    blitz::stepGame(tourney, confirm, 1.0f / 60.0f); // MatchOver -> Draft
    assert(tourney.phase == blitz::GamePhase::Draft);

    // 11. Wave 3: Between-Match 1-of-3 Relic Draft navigation & uniqueness
    blitz::GameState relicRun{};
    blitz::confirmDraftAndStart(relicRun, 4);
    relicRun.phase = blitz::GamePhase::MatchOver;
    blitz::stepGame(relicRun, confirm, 1.0f / 60.0f);
    assert(relicRun.phase == blitz::GamePhase::RelicDraft);
    assert(relicRun.relicChoiceCount == 3);
    assert(relicRun.relicChoices[0] != relicRun.relicChoices[1]);
    assert(relicRun.relicChoices[1] != relicRun.relicChoices[2]);
    assert(relicRun.relicChoices[0] != relicRun.relicChoices[2]);

    blitz::stepGame(relicRun, navRight, 1.0f / 60.0f);
    assert(relicRun.selectedRelicChoice == 1);
    blitz::stepGame(relicRun, navLeft, 1.0f / 60.0f);
    assert(relicRun.selectedRelicChoice == 0);
    const blitz::RelicId pickedRelic = relicRun.relicChoices[0];
    blitz::stepGame(relicRun, confirm, 1.0f / 60.0f);
    assert(relicRun.phase == blitz::GamePhase::Bracket);
    assert(blitz::hasRelic(relicRun, pickedRelic));
    assert(blitz::countOwnedRelics(relicRun) == 1);

    // 12. Wave 3: Duo / Synergy Relic unlocks
    blitz::GameState duoState{};
    blitz::confirmDraftAndStart(duoState, 0);
    blitz::grantRelic(duoState, blitz::RelicId::ExplosiveTackles);
    assert(blitz::countOwnedDuos(duoState) == 0);
    assert(blitz::findDuoPartner(duoState, blitz::RelicId::MagneticBall) ==
           static_cast<int>(blitz::DuoRelicId::ShockwaveBlitz));
    blitz::grantRelic(duoState, blitz::RelicId::MagneticBall);
    assert(blitz::hasDuoRelic(duoState, blitz::DuoRelicId::ShockwaveBlitz));
    assert(duoState.lastUnlockedDuo == static_cast<int>(blitz::DuoRelicId::ShockwaveBlitz));

    // 13. Wave 3: Relic & Duo gameplay effects
    // 13a. Permanent On Fire keeps turbo at 100 while sprinting
    blitz::GameState fireState{};
    blitz::confirmDraftAndStart(fireState, 0);
    blitz::grantRelic(fireState, blitz::RelicId::PermanentOnFire);
    blitz::stepGame(fireState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(fireState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    blitz::InputState sprint{};
    sprint.moveY = -1.0f;
    sprint.turboHeld = true;
    for (int i = 0; i < 20; ++i) {
        blitz::stepGame(fireState, sprint, 1.0f / 60.0f);
    }
    assert(fireState.phase == blitz::GamePhase::LivePlay);
    assert(std::abs(fireState.turboMeter - 100.0f) < 1e-4f);

    // 13b. Teleport Pass + Warp Inferno Duo: instant completion + speed surge
    blitz::grantRelic(fireState, blitz::RelicId::TeleportPass);
    assert(blitz::hasDuoRelic(fireState, blitz::DuoRelicId::WarpInferno));
    blitz::InputState passWr1{};
    passWr1.actionXPressed = true;
    blitz::stepGame(fireState, passWr1, 1.0f / 60.0f);
    assert(!fireState.ball.inFlight);
    assert(fireState.ball.carrierIndex == 1);
    assert(fireState.controlledOffenseIndex == 1);
    assert(fireState.warpInfernoTimer > 2.0f);

    // 13c. Explosive Tackles + Shockwave Blitz: blasts defender on contact instead of tackling
    blitz::GameState blastState{};
    blitz::confirmDraftAndStart(blastState, 0);
    blitz::grantRelic(blastState, blitz::RelicId::ExplosiveTackles);
    blitz::grantRelic(blastState, blitz::RelicId::MagneticBall);
    assert(blitz::hasDuoRelic(blastState, blitz::DuoRelicId::ShockwaveBlitz));
    blitz::stepGame(blastState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(blastState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    blastState.defense[0].x = blastState.offense[0].x + 15.0f;
    blastState.defense[0].y = blastState.offense[0].y;
    const float preBlastDefX = blastState.defense[0].x;
    blitz::stepGame(blastState, blitz::InputState{}, 1.0f / 60.0f);
    assert(blastState.phase == blitz::GamePhase::LivePlay); // not tackled!
    assert(blastState.explosiveTackleUsedThisPlay);
    assert(blastState.defense[0].stunTimer > 1.0f);
    assert(blastState.defense[0].x > preBlastDefX);

    // 13d. Giant Goalposts + Bumper Walls (Pinball Fortress): 90-yd TD & 10 pts + wall bounce
    blitz::GameState pinballState{};
    blitz::confirmDraftAndStart(pinballState, 0);
    blitz::grantRelic(pinballState, blitz::RelicId::GiantGoalposts);
    blitz::grantRelic(pinballState, blitz::RelicId::BumperWalls);
    assert(blitz::hasDuoRelic(pinballState, blitz::DuoRelicId::PinballFortress));
    blitz::stepGame(pinballState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(pinballState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    pinballState.offense[0].x = blitz::yardToX(90.5f);
    blitz::stepGame(pinballState, blitz::InputState{}, 1.0f / 60.0f);
    assert(pinballState.phase == blitz::GamePhase::PlayOver);
    assert(pinballState.lastOutcome == blitz::PlayOutcome::Touchdown);
    assert(pinballState.scoreOffense == 10);

    // 14. Wave 4: Halftime Chaos Modifiers (30s arcade twists)
    // 14a. Halftime triggers once at 7 pts -> GamePhase::Halftime -> PreSnap
    blitz::GameState htState{};
    blitz::confirmDraftAndStart(htState, 0);
    blitz::stepGame(htState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::finishPlay(htState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(htState.scoreOffense == 7);
    assert(htState.phase == blitz::GamePhase::PlayOver);
    blitz::stepGame(htState, confirm, 1.0f / 60.0f); // PlayOver -> Halftime
    assert(htState.phase == blitz::GamePhase::Halftime);
    assert(htState.halftimeTriggered);
    assert(htState.activeHalftimeChaos != blitz::HalftimeChaosId::None);
    assert(std::abs(htState.halftimeChaosTimer - blitz::kHalftimeChaosDuration) < 1e-4f);
    blitz::stepGame(htState, confirm, 1.0f / 60.0f); // Halftime -> PreSnap
    assert(htState.phase == blitz::GamePhase::PreSnap);

    // 14b. Golden Ball 2x Pts doubles TD score (7 -> 14) and expires after 30s
    blitz::activateHalftimeChaos(htState, blitz::HalftimeChaosId::GoldenBall, 30.0f);
    assert(blitz::isHalftimeChaosActive(htState, blitz::HalftimeChaosId::GoldenBall));
    htState.scoreOffense = 0;
    blitz::finishPlay(htState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(htState.scoreOffense == 14);

    // Timer counts down during LivePlay and clears modifier at 0
    blitz::startNewDrive(htState, 20.0f);
    htState.halftimeChaosTimer = 0.02f;
    blitz::stepGame(htState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    blitz::stepGame(htState, blitz::InputState{}, 0.03f);
    assert(htState.halftimeChaosTimer == 0.0f);
    assert(htState.activeHalftimeChaos == blitz::HalftimeChaosId::None);

    // 14c. Low Gravity increases pass hangtime
    blitz::GameState lowGravState{};
    blitz::confirmDraftAndStart(lowGravState, 0);
    blitz::stepGame(lowGravState, confirm, 1.0f / 60.0f);
    blitz::stepGame(lowGravState, confirm, 1.0f / 60.0f);
    blitz::activateHalftimeChaos(lowGravState, blitz::HalftimeChaosId::LowGravity, 30.0f);
    assert(blitz::throwPassToReceiver(lowGravState, 1));
    assert(lowGravState.ball.maxFlightTime > 0.8f);

    // 14d. Bumper Turf bounces carrier & stuns defender on sideline
    blitz::GameState bumperState{};
    blitz::confirmDraftAndStart(bumperState, 0);
    blitz::stepGame(bumperState, confirm, 1.0f / 60.0f);
    blitz::stepGame(bumperState, confirm, 1.0f / 60.0f);
    blitz::activateHalftimeChaos(bumperState, blitz::HalftimeChaosId::BumperTurf, 30.0f);
    bumperState.offense[0].y = blitz::kFieldTopY + 18.0f;
    bumperState.defense[1].y = blitz::kFieldTopY + 10.0f;
    const float preBounceX = bumperState.offense[0].x;
    blitz::stepGame(bumperState, blitz::InputState{}, 1.0f / 60.0f);
    assert(bumperState.offense[0].x > preBounceX);
    assert(bumperState.offense[0].y > blitz::kFieldTopY + 30.0f);
    assert(bumperState.defense[1].stunTimer > 0.4f);

    // 15. Wave 4: Curse / Risk-Reward Pact Shrine & Modifiers
    // 15a. Bracket -> X -> CursePact -> Accept/Decline
    blitz::GameState curseState{};
    blitz::confirmDraftAndStart(curseState, 0);
    assert(curseState.phase == blitz::GamePhase::Bracket);
    blitz::InputState openCurse{};
    openCurse.actionXPressed = true;
    blitz::stepGame(curseState, openCurse, 1.0f / 60.0f);
    assert(curseState.phase == blitz::GamePhase::CursePact);
    assert(curseState.curseChoiceCount == 2);
    blitz::stepGame(curseState, navRight, 1.0f / 60.0f);
    assert(curseState.selectedCurseChoice == 1);
    const blitz::CurseId pickedCurse = curseState.curseChoices[1];
    blitz::stepGame(curseState, confirm, 1.0f / 60.0f); // Accept pact
    assert(curseState.phase == blitz::GamePhase::Bracket);
    assert(curseState.cursePactOfferedThisRound);
    assert(blitz::hasCurse(curseState, pickedCurse));

    // 15b. GlassCannon: 2x TD score (14 pts) & No Turbo Regen
    blitz::GameState gcState{};
    blitz::confirmDraftAndStart(gcState, 0);
    blitz::grantCurse(gcState, blitz::CurseId::GlassCannon);
    blitz::stepGame(gcState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::stepGame(gcState, confirm, 1.0f / 60.0f); // PreSnap -> LivePlay
    gcState.turboMeter = 50.0f;
    blitz::stepGame(gcState, sprint, 1.0f / 60.0f); // drain turbo
    const float drainedTurbo = gcState.turboMeter;
    assert(drainedTurbo < 50.0f);
    blitz::stepGame(gcState, blitz::InputState{}, 0.05f); // no regen!
    assert(std::abs(gcState.turboMeter - drainedTurbo) < 1e-4f);
    blitz::finishPlay(gcState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(gcState.scoreOffense == 14);

    // 15c. SuddenDeath: First score wins match immediately (target score = 1)
    blitz::GameState sdState{};
    blitz::confirmDraftAndStart(sdState, 0);
    blitz::grantCurse(sdState, blitz::CurseId::SuddenDeath);
    assert(blitz::getMatchTargetScore(sdState) == 1);
    blitz::stepGame(sdState, confirm, 1.0f / 60.0f); // Bracket -> PreSnap
    blitz::finishPlay(sdState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(sdState.scoreOffense >= 1);
    blitz::stepGame(sdState, confirm, 1.0f / 60.0f); // PlayOver -> MatchOver immediately
    assert(sdState.phase == blitz::GamePhase::MatchOver);
    assert(sdState.tournament.wins == 1);

    // 15d. BloodPact: +3 TD pts (10 pts total)
    blitz::GameState bpState{};
    blitz::confirmDraftAndStart(bpState, 0);
    blitz::grantCurse(bpState, blitz::CurseId::BloodPact);
    blitz::finishPlay(bpState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(bpState.scoreOffense == 10);

    // 16. Wave 5: Locker Room Meta-Shop & Trophy Token Currency
    blitz::GameState shopState{};
    assert(shopState.meta.trophyTokens == 0);
    assert(!blitz::isCaptainUnlocked(shopState.meta, blitz::ArchetypeId::BlitzViper));
    assert(!blitz::isCaptainUnlocked(shopState.meta, blitz::ArchetypeId::IronLegend));
    assert(blitz::isStadiumUnlocked(shopState.meta, blitz::StadiumId::NeonTurf));
    assert(!blitz::isStadiumUnlocked(shopState.meta, blitz::StadiumId::VolcanoBowl));

    // Attempting to buy without tokens fails safely
    blitz::InputState openShop{};
    openShop.actionXPressed = true;
    blitz::stepGame(shopState, openShop, 1.0f / 60.0f);
    assert(shopState.phase == blitz::GamePhase::LockerRoom);
    assert(shopState.lockerCategory == blitz::LockerCategory::Captains);
    shopState.lockerCursor = static_cast<int>(blitz::ArchetypeId::BlitzViper);
    assert(!blitz::activateLockerSelection(shopState));
    assert(!blitz::isCaptainUnlocked(shopState.meta, blitz::ArchetypeId::BlitzViper));

    // Award tokens via wins (10/round, +25 Championship bonus -> 65 for full run)
    blitz::GameState tokenRun{};
    blitz::confirmDraftAndStart(tokenRun, 0);
    for (int r = 0; r < blitz::kTotalRounds; ++r) {
        blitz::advanceTournamentAfterWin(tokenRun);
    }
    assert(tokenRun.tournament.champion);
    assert(tokenRun.meta.trophyTokens == 65);
    assert(tokenRun.lastTokensAwarded == 35);

    // Unlock BlitzViper (25 tok), MidnightDome (20 tok), and TeleportPass starting relic (35 -> need 80, give +15)
    tokenRun.meta.trophyTokens += 15; // 80 tokens
    tokenRun.phase = blitz::GamePhase::Draft;
    blitz::stepGame(tokenRun, openShop, 1.0f / 60.0f);
    assert(tokenRun.phase == blitz::GamePhase::LockerRoom);

    // Buy & equip BlitzViper (cursor 4)
    for (int i = 0; i < 4; ++i) blitz::stepGame(tokenRun, navRight, 1.0f / 60.0f);
    assert(tokenRun.lockerCursor == 4);
    blitz::stepGame(tokenRun, confirm, 1.0f / 60.0f);
    assert(blitz::isCaptainUnlocked(tokenRun.meta, blitz::ArchetypeId::BlitzViper));
    assert(tokenRun.selectedArchetype == blitz::ArchetypeId::BlitzViper);
    assert(tokenRun.meta.trophyTokens == 55);

    // Switch to Stadiums tab (navDown) and buy MidnightDome (20 tok)
    blitz::InputState navDown{};
    navDown.navDownPressed = true;
    blitz::stepGame(tokenRun, navDown, 1.0f / 60.0f);
    assert(tokenRun.lockerCategory == blitz::LockerCategory::Stadiums);
    blitz::stepGame(tokenRun, navRight, 1.0f / 60.0f);
    blitz::stepGame(tokenRun, confirm, 1.0f / 60.0f);
    assert(blitz::isStadiumUnlocked(tokenRun.meta, blitz::StadiumId::MidnightDome));
    assert(tokenRun.meta.selectedStadium == blitz::StadiumId::MidnightDome);
    assert(tokenRun.meta.trophyTokens == 35);

    // Switch to Starting Relics tab (navDown) and buy TeleportPass (index 3, cost 35)
    blitz::stepGame(tokenRun, navDown, 1.0f / 60.0f);
    assert(tokenRun.lockerCategory == blitz::LockerCategory::StartingRelics);
    for (int i = 0; i < 3; ++i) blitz::stepGame(tokenRun, navRight, 1.0f / 60.0f);
    blitz::stepGame(tokenRun, confirm, 1.0f / 60.0f);
    assert(blitz::isStartingRelicUnlocked(tokenRun.meta, blitz::RelicId::TeleportPass));
    assert(tokenRun.meta.equippedStartingRelic == static_cast<int>(blitz::RelicId::TeleportPass));
    assert(tokenRun.meta.trophyTokens == 0);

    // Back to Draft -> starting a new run preserves meta unlocks and grants equipped starting relic
    blitz::InputState backBtn{};
    backBtn.actionBPressed = true;
    blitz::stepGame(tokenRun, backBtn, 1.0f / 60.0f);
    assert(tokenRun.phase == blitz::GamePhase::Draft);
    blitz::stepGame(tokenRun, confirm, 1.0f / 60.0f); // Draft -> Bracket
    assert(tokenRun.phase == blitz::GamePhase::Bracket);
    assert(blitz::hasRelic(tokenRun, blitz::RelicId::TeleportPass));
    assert(tokenRun.selectedArchetype == blitz::ArchetypeId::BlitzViper);

    // 17. Wave 5: Persistent Achievements
    // 17a. Boomshakalaka (10 On-Fire streaks)
    blitz::GameState achState{};
    blitz::confirmDraftAndStart(achState, 0);
    for (int s = 0; s < blitz::kBoomshakalakaTarget; ++s) {
        blitz::finishPlay(achState, blitz::PlayOutcome::Touchdown, 100.0f);
        assert(!achState.onFireActive);
        blitz::finishPlay(achState, blitz::PlayOutcome::Touchdown, 100.0f);
        assert(achState.onFireActive);
        // Break streak so next 2-play combo starts a fresh On-Fire streak
        blitz::finishPlay(achState, blitz::PlayOutcome::Incomplete, 20.0f);
        assert(!achState.onFireActive);
    }
    assert(achState.meta.onFireStreaks == blitz::kBoomshakalakaTarget);
    assert(blitz::hasAchievement(achState.meta, blitz::AchievementId::Boomshakalaka));

    // 17b. No Flags Allowed (50 late hits during PlayOver)
    blitz::startNewDrive(achState, 20.0f);
    for (int h = 0; h < blitz::kNoFlagsAllowedTarget; ++h) {
        achState.phase = blitz::GamePhase::PlayOver;
        achState.playOverTimer = 1.45f;
        achState.defense[0].stunTimer = 0.0f;
        achState.defense[0].x = achState.offense[0].x + 25.0f;
        achState.defense[0].y = achState.offense[0].y;
        blitz::InputState lateHitInput{};
        lateHitInput.actionXPressed = true;
        blitz::stepGame(achState, lateHitInput, 1.0f / 60.0f);
    }
    assert(achState.meta.lateHits == blitz::kNoFlagsAllowedTarget);
    assert(blitz::hasAchievement(achState.meta, blitz::AchievementId::NoFlagsAllowed));

    // 17c. Triple-Sport Champion (defeat Gridiron Titans, Monstar Five, Iron Strikers)
    for (int seed = 0; seed < 3; ++seed) {
        blitz::confirmDraftAndStart(achState, seed);
        for (int r = 0; r < blitz::kTotalRounds; ++r) {
            blitz::advanceTournamentAfterWin(achState);
        }
        assert(achState.tournament.champion);
    }
    assert(blitz::countDefeatedBosses(achState.meta) == 3);
    assert(blitz::hasAchievement(achState.meta, blitz::AchievementId::TripleSportChampion));
    assert(blitz::countUnlockedAchievements(achState.meta) == 3);

    // 17d. Save & Load round-trip persistence
    const std::string tempSavePath = "test_meta_save_tmp.ini";
    assert(blitz::saveMetaProfileToFile(tokenRun.meta, tempSavePath));
    blitz::MetaProfile loadedMeta{};
    assert(blitz::loadMetaProfileFromFile(tempSavePath, loadedMeta));
    std::remove(tempSavePath.c_str());
    assert(loadedMeta.trophyTokens == tokenRun.meta.trophyTokens);
    assert(loadedMeta.totalTokensEarned == tokenRun.meta.totalTokensEarned);
    assert(blitz::isCaptainUnlocked(loadedMeta, blitz::ArchetypeId::BlitzViper));
    assert(blitz::isStadiumUnlocked(loadedMeta, blitz::StadiumId::MidnightDome));
    assert(loadedMeta.selectedStadium == blitz::StadiumId::MidnightDome);
    assert(loadedMeta.equippedStartingRelic == static_cast<int>(blitz::RelicId::TeleportPass));

    const std::string tempAchPath = "test_ach_save_tmp.ini";
    assert(blitz::saveMetaProfileToFile(achState.meta, tempAchPath));
    blitz::MetaProfile loadedAch{};
    assert(blitz::loadMetaProfileFromFile(tempAchPath, loadedAch));
    std::remove(tempAchPath.c_str());
    assert(loadedAch.onFireStreaks == blitz::kBoomshakalakaTarget);
    assert(loadedAch.lateHits == blitz::kNoFlagsAllowedTarget);
    assert(loadedAch.defeatedBossMask == blitz::kTripleSportBossMask);
    assert(blitz::countUnlockedAchievements(loadedAch) == 3);

    // 18. Achievements Step 1: JSON Save Store & Toast Banner (First 5 Football Triggers)
    blitz::GameState toastState{};
    blitz::confirmDraftAndStart(toastState, 0);

    // 18a. Trigger 1: First Touchdown -> unlocks FirstTouchdown + pushes toast
    blitz::finishPlay(toastState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(blitz::hasFootballAchievement(toastState.achievementStore, blitz::FootballAchievementId::FirstTouchdown));
    assert(toastState.achievementStore.toastQueue.size() == 1);
    assert(toastState.achievementStore.toastQueue.front().title == "FIRST BLOOD");

    // 18b. Trigger 2: On-Fire Streak (2nd consecutive scoring/first-down play)
    blitz::finishPlay(toastState, blitz::PlayOutcome::Touchdown, 100.0f);
    assert(blitz::hasFootballAchievement(toastState.achievementStore, blitz::FootballAchievementId::OnFireStreak));
    assert(toastState.achievementStore.toastQueue.size() == 2);
    assert(toastState.achievementStore.toastQueue.back().title == "ON FIRE!");
    // Ensure FirstTouchdown is not re-queued on 2nd TD
    assert(toastState.achievementStore.touchdowns == 2);

    // Drain toast queue via stepAchievementToasts
    blitz::stepAchievementToasts(toastState.achievementStore, 3.6f);
    assert(toastState.achievementStore.toastQueue.size() == 1);
    assert(toastState.achievementStore.toastQueue.front().title == "ON FIRE!");
    blitz::stepAchievementToasts(toastState.achievementStore, 3.6f);
    assert(toastState.achievementStore.toastQueue.empty());

    // 18c. Trigger 3: Late Hit Enforcer (5 late hits during PlayOver)
    blitz::startNewDrive(toastState, 20.0f);
    for (int h = 0; h < 5; ++h) {
        toastState.phase = blitz::GamePhase::PlayOver;
        toastState.playOverTimer = 1.45f;
        toastState.defense[0].stunTimer = 0.0f;
        toastState.defense[0].x = toastState.offense[0].x + 25.0f;
        toastState.defense[0].y = toastState.offense[0].y;
        blitz::InputState lateInput{};
        lateInput.actionXPressed = true;
        blitz::stepGame(toastState, lateInput, 1.0f / 60.0f);
    }
    assert(toastState.achievementStore.lateHits == 5);
    assert(blitz::hasFootballAchievement(toastState.achievementStore, blitz::FootballAchievementId::LateHitEnforcer));
    assert(toastState.achievementStore.toastQueue.size() == 1);
    assert(toastState.achievementStore.toastQueue.front().title == "NO FLAGS!");

    // 18d. Trigger 4: Air Blitz Hurdle (carrier z > 8 over defender in LivePlay)
    blitz::startNewDrive(toastState, 20.0f);
    toastState.phase = blitz::GamePhase::LivePlay;
    toastState.ball.inFlight = false;
    toastState.ball.carrierIndex = 0;
    toastState.offense[0].z = 12.0f;
    toastState.hurdleTimer = 0.3f;
    toastState.hurdleBonusAwarded = false;
    toastState.defense[0].stunTimer = 0.0f;
    toastState.defense[0].x = toastState.offense[0].x + 10.0f;
    toastState.defense[0].y = toastState.offense[0].y;
    blitz::InputState emptyInput{};
    blitz::stepGame(toastState, emptyInput, 1.0f / 60.0f);
    assert(toastState.achievementStore.hurdles >= 1);
    assert(blitz::hasFootballAchievement(toastState.achievementStore, blitz::FootballAchievementId::AirBlitzHurdle));

    // 18e. Trigger 5: Tournament Champion (4-round win)
    for (int r = 0; r < blitz::kTotalRounds; ++r) {
        blitz::advanceTournamentAfterWin(toastState);
    }
    assert(toastState.tournament.champion);
    assert(blitz::hasFootballAchievement(toastState.achievementStore, blitz::FootballAchievementId::TournamentChampion));
    assert(blitz::countUnlockedFootballAchievements(toastState.achievementStore) == 5);

    // 18f. JSON save/load round-trip + malformed JSON guard
    const std::string tempJsonPath = "test_achievements_tmp.json";
    assert(blitz::saveAchievementsJsonToFile(toastState.achievementStore, tempJsonPath));
    blitz::AchievementStore loadedStore{};
    assert(blitz::loadAchievementsJsonFromFile(tempJsonPath, loadedStore));
    std::remove(tempJsonPath.c_str());
    assert(loadedStore.touchdowns == toastState.achievementStore.touchdowns);
    assert(loadedStore.onFireStreaks == toastState.achievementStore.onFireStreaks);
    assert(loadedStore.lateHits == toastState.achievementStore.lateHits);
    assert(loadedStore.hurdles == toastState.achievementStore.hurdles);
    assert(loadedStore.tournamentWins == toastState.achievementStore.tournamentWins);
    assert(blitz::countUnlockedFootballAchievements(loadedStore) == 5);
    assert(loadedStore.entries[0].unlockedAtEpoch > 0);
    blitz::AchievementStore badStore{};
    assert(!blitz::deserializeAchievementsJson("not valid json", badStore));

    return 0;
}
