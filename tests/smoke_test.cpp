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

    return 0;
}
