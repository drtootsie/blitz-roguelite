#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace blitz {

inline constexpr float kScreenWidth = 1280.0f;
inline constexpr float kScreenHeight = 720.0f;

// Field geometry in logical 1280x720 coordinates
inline constexpr float kFieldLeftX = 80.0f;
inline constexpr float kFieldRightX = 1200.0f;
inline constexpr float kFieldTopY = 80.0f;
inline constexpr float kFieldBottomY = 640.0f;
inline constexpr float kGoalLeftX = 180.0f;   // 0-yard line (own goal)
inline constexpr float kGoalRightX = 1100.0f; // 100-yard line (opponent goal)
inline constexpr float kPixelsPerYard = (kGoalRightX - kGoalLeftX) / 100.0f;

inline constexpr float kFirstDownYards = 30.0f;
inline constexpr int kMaxDowns = 4;
inline constexpr int kTotalRounds = 4;
inline constexpr int kMatchTargetScore = 14;

enum class ArchetypeId : uint8_t {
    Speedster = 0,
    Enforcer = 1,
    Sharpshooter = 2,
    Playmaker = 3,
    Count = 4
};

struct ArchetypeSpec {
    ArchetypeId id;
    const char* name;
    const char* roleTag;
    const char* signatureName;
    const char* signatureDesc;
    float baseSpeed;
    float turboSpeed;
    float passSpeed;
    float tackleRadius;
    float tackleForce;
    float catchRadius;
    float signatureCooldown;
    float signatureDuration;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<ArchetypeSpec, 4> kArchetypes{{
    {
        ArchetypeId::Speedster,
        "SPEEDSTER",
        "RB / WR",
        "AFTERBURNER",
        "BURST SPEED + TACKLE EVADE",
        350.0f,
        540.0f,
        680.0f,
        28.0f,
        0.75f,
        34.0f,
        5.5f,
        1.6f,
        56, 189, 248
    },
    {
        ArchetypeId::Enforcer,
        "ENFORCER",
        "LB / FB",
        "SHOCKWAVE HIT",
        "HEAVY TACKLE + KNOCKBACK",
        285.0f,
        435.0f,
        640.0f,
        42.0f,
        1.60f,
        30.0f,
        6.0f,
        1.2f,
        239, 68, 68
    },
    {
        ArchetypeId::Sharpshooter,
        "SHARPSHOOTER",
        "QB",
        "LASER SPIRAL",
        "HIGH-VELOCITY BULLET PASS",
        300.0f,
        455.0f,
        920.0f,
        30.0f,
        0.85f,
        36.0f,
        4.5f,
        2.0f,
        250, 204, 21
    },
    {
        ArchetypeId::Playmaker,
        "PLAYMAKER",
        "WR / QB",
        "FIELD GENERAL",
        "TEAM SPEED + CATCH BOOST",
        325.0f,
        490.0f,
        760.0f,
        33.0f,
        1.00f,
        42.0f,
        4.0f,
        2.2f,
        74, 222, 128
    }
}};

inline const ArchetypeSpec& getArchetypeSpec(ArchetypeId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kArchetypes.size()) {
        return kArchetypes[0];
    }
    return kArchetypes[idx];
}

enum class TeamTendency : uint8_t {
    BlitzHeavy = 0,
    LockdownZone,
    BallHawk,
    BossJuggernaut
};

struct TeamSpec {
    int id;
    const char* name;
    const char* tendencyLabel;
    const char* scoutingTip;
    TeamTendency tendency;
    bool isBoss;
    float defenseSpeed;
    float tackleRadius;
    float coverageOffset;
    float rushMultiplier;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr int kRegularTeamCount = 6;
inline constexpr int kFirstBossTeam = 6;
inline constexpr int kBossTeamCount = 3;

inline constexpr std::array<TeamSpec, 9> kTeams{{
    {0, "METRO VIPERS", "BLITZ HEAVY", "FAST PASS RUSH - QUICK SLANTS", TeamTendency::BlitzHeavy, false, 236.0f, 25.0f, 30.0f, 1.15f, 168, 85, 247},
    {1, "BAYOU GATORS", "BALL HAWK", "HEAVY TACKLES - USE TURBO", TeamTendency::BallHawk, false, 244.0f, 28.0f, 26.0f, 1.02f, 34, 197, 94},
    {2, "NEON SHARKS", "LOCKDOWN ZONE", "TIGHT WR COVERAGE - SCRAMBLE", TeamTendency::LockdownZone, false, 250.0f, 25.5f, 18.0f, 0.98f, 6, 182, 212},
    {3, "CANYON BULLS", "BLITZ HEAVY", "AGGRESSIVE LB - PASS TO WR2", TeamTendency::BlitzHeavy, false, 258.0f, 27.0f, 24.0f, 1.22f, 249, 115, 22},
    {4, "FROST WOLVES", "LOCKDOWN ZONE", "FAST CBS - BULLET PASSES", TeamTendency::LockdownZone, false, 266.0f, 26.5f, 16.0f, 1.06f, 147, 197, 253},
    {5, "STEEL HAWKS", "BALL HAWK", "ELITE PURSUIT - JUKE INSIDE", TeamTendency::BallHawk, false, 272.0f, 28.5f, 20.0f, 1.12f, 148, 163, 184},
    {6, "GRIDIRON TITANS", "BOSS JUGGERNAUT", "BOSS: CRUSHING RUSH + PURSUIT", TeamTendency::BossJuggernaut, true, 286.0f, 30.0f, 15.0f, 1.24f, 239, 68, 68},
    {7, "MONSTAR FIVE", "BOSS JUGGERNAUT", "BOSS: HYPER SPEED + LOCKDOWN", TeamTendency::BossJuggernaut, true, 294.0f, 29.0f, 12.0f, 1.18f, 245, 158, 11},
    {8, "IRON STRIKERS", "BOSS JUGGERNAUT", "BOSS: IRON WALL + HEAVY HITS", TeamTendency::BossJuggernaut, true, 288.0f, 31.0f, 14.0f, 1.26f, 244, 63, 94}
}};

inline const TeamSpec& getTeamSpec(int teamId) {
    if (teamId < 0 || teamId >= static_cast<int>(kTeams.size())) {
        return kTeams[0];
    }
    return kTeams[static_cast<size_t>(teamId)];
}

enum class GamePhase : uint8_t {
    Draft = 0,
    Bracket,
    PreSnap,
    LivePlay,
    PlayOver,
    MatchOver
};

enum class PlayOutcome : uint8_t {
    None = 0,
    Touchdown,
    FirstDown,
    Tackled,
    Incomplete,
    TurnoverOnDowns
};

struct InputState {
    float moveX = 0.0f;
    float moveY = 0.0f;
    bool turboHeld = false;
    bool actionAPressed = false; // Draft confirm / Snap / Pass nearest / Dive tackle
    bool actionXPressed = false; // Pass WR1 / Dive
    bool actionBPressed = false; // Pass WR2 / Juke
    bool actionYPressed = false; // Signature ability
    bool navLeftPressed = false;
    bool navRightPressed = false;
    bool backToDraftPressed = false;
};

struct PlayerEntity {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 16.0f;
    float stunTimer = 0.0f;
    bool isOffense = true;
    bool isCaptain = false;
    int routeIndex = 0;
};

struct BallState {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    int carrierIndex = 0; // index into offense array, -1 when in flight
    int targetReceiver = -1;
    bool inFlight = false;
    float flightTimer = 0.0f;
    float maxFlightTime = 1.8f;
};

struct TournamentState {
    int currentRound = 0; // 0..3 (R16, QF, SF, Boss Final)
    int runSeed = 0;
    int bossTeamId = kFirstBossTeam;
    std::array<int, 16> round1Slots{};
    std::array<int, 8> round2Slots{};
    std::array<int, 4> round3Slots{};
    std::array<int, 2> round4Slots{};
    int wins = 0;
    int losses = 0;
    bool eliminated = false;
    bool champion = false;
    bool scoutingBossPreview = false;
};

struct GameState {
    GamePhase phase = GamePhase::Draft;
    ArchetypeId selectedArchetype = ArchetypeId::Speedster;
    PlayOutcome lastOutcome = PlayOutcome::None;
    TournamentState tournament{};

    int scoreOffense = 0;
    int scoreDefense = 0;
    int down = 1;
    float lineOfScrimmageYards = 20.0f;
    float firstDownLineYards = 50.0f;

    float turboMeter = 100.0f;
    float signatureCooldown = 0.0f;
    float signatureActiveTimer = 0.0f;
    float playOverTimer = 0.0f;
    float playElapsed = 0.0f;
    float screenShakeTimer = 0.0f;

    int controlledOffenseIndex = 0; // 0 = QB/Captain, 1 = WR1, 2 = WR2
    std::array<PlayerEntity, 3> offense{};
    std::array<PlayerEntity, 3> defense{};
    BallState ball{};
};

inline float yardToX(float yards) {
    return kGoalLeftX + std::clamp(yards, 0.0f, 100.0f) * kPixelsPerYard;
}

inline float xToYard(float x) {
    return std::clamp((x - kGoalLeftX) / kPixelsPerYard, 0.0f, 100.0f);
}

inline float clampFieldX(float x) {
    return std::clamp(x, kFieldLeftX + 18.0f, kFieldRightX - 18.0f);
}

inline float clampFieldY(float y) {
    return std::clamp(y, kFieldTopY + 18.0f, kFieldBottomY - 18.0f);
}

inline void setupPreSnapFormation(GameState& state) {
    state.phase = GamePhase::PreSnap;
    state.playElapsed = 0.0f;
    state.controlledOffenseIndex = 0;
    const float losX = yardToX(state.lineOfScrimmageYards);
    const float midY = (kFieldTopY + kFieldBottomY) * 0.5f;

    // Offense: 0 = Captain/QB, 1 = WR1 (top), 2 = WR2 (bottom)
    state.offense[0] = PlayerEntity{clampFieldX(losX - 48.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0};
    state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 140.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1};
    state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 140.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2};

    // Defense: 0 = Rush LB, 1 = CB1 (top), 2 = CB2 (bottom)
    state.defense[0] = PlayerEntity{clampFieldX(losX + 42.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 0};
    state.defense[1] = PlayerEntity{clampFieldX(losX + 68.0f), midY - 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 1};
    state.defense[2] = PlayerEntity{clampFieldX(losX + 68.0f), midY + 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 2};

    state.ball.carrierIndex = 0;
    state.ball.targetReceiver = -1;
    state.ball.inFlight = false;
    state.ball.flightTimer = 0.0f;
    state.ball.x = state.offense[0].x;
    state.ball.y = state.offense[0].y;
    state.ball.vx = 0.0f;
    state.ball.vy = 0.0f;
}

inline void startNewDrive(GameState& state, float startYards = 20.0f) {
    state.down = 1;
    state.lineOfScrimmageYards = std::clamp(startYards, 5.0f, 95.0f);
    state.firstDownLineYards = std::min(100.0f, state.lineOfScrimmageYards + kFirstDownYards);
    state.turboMeter = 100.0f;
    setupPreSnapFormation(state);
}

inline void selectArchetype(GameState& state, ArchetypeId id) {
    state.selectedArchetype = id;
}

inline void cycleArchetype(GameState& state, int delta) {
    const int count = static_cast<int>(ArchetypeId::Count);
    int idx = (static_cast<int>(state.selectedArchetype) + delta) % count;
    if (idx < 0) idx += count;
    state.selectedArchetype = static_cast<ArchetypeId>(idx);
}

inline void initTournament(GameState& state, int seed = 0) {
    auto& t = state.tournament;
    t.currentRound = 0;
    t.runSeed = seed;
    t.wins = 0;
    t.losses = 0;
    t.eliminated = false;
    t.champion = false;
    t.scoutingBossPreview = false;

    const int bossOffset = ((seed % kBossTeamCount) + kBossTeamCount) % kBossTeamCount;
    t.bossTeamId = kFirstBossTeam + bossOffset;

    t.round1Slots[0] = -1; // Player team
    for (int i = 1; i < 15; ++i) {
        t.round1Slots[static_cast<size_t>(i)] = (seed + i - 1) % kRegularTeamCount;
    }
    t.round1Slots[15] = t.bossTeamId; // Boss seeded in opposite bracket half

    t.round2Slots.fill(-2);
    t.round3Slots.fill(-2);
    t.round4Slots.fill(-2);
}

inline int getCurrentOpponentId(const GameState& state) {
    const auto& t = state.tournament;
    switch (t.currentRound) {
        case 0: return t.round1Slots[1];
        case 1: return t.round2Slots[1];
        case 2: return t.round3Slots[1];
        case 3: return t.round4Slots[1];
        default: return t.bossTeamId;
    }
}

inline int getScoutedTeamId(const GameState& state) {
    if (state.tournament.scoutingBossPreview) {
        return state.tournament.bossTeamId;
    }
    return getCurrentOpponentId(state);
}

inline const char* getRoundLabel(int roundIndex) {
    switch (roundIndex) {
        case 0: return "ROUND 1 - ROUND OF 16";
        case 1: return "ROUND 2 - QUARTERFINAL";
        case 2: return "ROUND 3 - SEMIFINAL";
        case 3: return "ROUND 4 - BOSS FINAL";
        default: return "TOURNAMENT";
    }
}

inline void startCurrentRoundMatch(GameState& state) {
    state.scoreOffense = 0;
    state.scoreDefense = 0;
    state.signatureCooldown = 0.0f;
    state.signatureActiveTimer = 0.0f;
    state.lastOutcome = PlayOutcome::None;
    startNewDrive(state, 20.0f);
}

inline void advanceTournamentAfterWin(GameState& state) {
    auto& t = state.tournament;
    if (t.eliminated || t.champion) return;

    t.wins += 1;
    t.scoutingBossPreview = false;

    if (t.currentRound == 0) {
        t.round2Slots[0] = -1;
        for (int m = 1; m < 8; ++m) {
            const int a = t.round1Slots[static_cast<size_t>(m * 2)];
            const int b = t.round1Slots[static_cast<size_t>(m * 2 + 1)];
            if (a == t.bossTeamId || b == t.bossTeamId) {
                t.round2Slots[static_cast<size_t>(m)] = t.bossTeamId;
            } else {
                t.round2Slots[static_cast<size_t>(m)] = ((m + t.runSeed) % 2 == 0) ? a : b;
            }
        }
        t.currentRound = 1;
        state.phase = GamePhase::Bracket;
        return;
    }

    if (t.currentRound == 1) {
        t.round3Slots[0] = -1;
        for (int m = 1; m < 4; ++m) {
            const int a = t.round2Slots[static_cast<size_t>(m * 2)];
            const int b = t.round2Slots[static_cast<size_t>(m * 2 + 1)];
            if (a == t.bossTeamId || b == t.bossTeamId) {
                t.round3Slots[static_cast<size_t>(m)] = t.bossTeamId;
            } else {
                t.round3Slots[static_cast<size_t>(m)] = ((m + t.runSeed) % 2 == 0) ? a : b;
            }
        }
        t.currentRound = 2;
        state.phase = GamePhase::Bracket;
        return;
    }

    if (t.currentRound == 2) {
        t.round4Slots[0] = -1;
        const int a = t.round3Slots[2];
        const int b = t.round3Slots[3];
        t.round4Slots[1] = (a == t.bossTeamId || b == t.bossTeamId) ? t.bossTeamId : b;
        t.currentRound = 3;
        state.phase = GamePhase::Bracket;
        return;
    }

    t.champion = true;
}

inline void recordTournamentLoss(GameState& state) {
    state.tournament.losses += 1;
    state.tournament.eliminated = true;
}

inline void confirmDraftAndStart(GameState& state, int seed = 0) {
    initTournament(state, seed);
    state.scoreOffense = 0;
    state.scoreDefense = 0;
    state.signatureCooldown = 0.0f;
    state.signatureActiveTimer = 0.0f;
    state.lastOutcome = PlayOutcome::None;
    state.phase = GamePhase::Bracket;
}

inline bool activateSignature(GameState& state) {
    if (state.phase != GamePhase::LivePlay || state.signatureCooldown > 0.0f) {
        return false;
    }
    const auto& spec = getArchetypeSpec(state.selectedArchetype);
    state.signatureActiveTimer = spec.signatureDuration;
    state.signatureCooldown = spec.signatureCooldown;
    state.screenShakeTimer = 0.18f;

    // Enforcer Shockwave Hit: immediately knocks back nearby defenders
    if (state.selectedArchetype == ArchetypeId::Enforcer) {
        const auto& captain = state.offense[state.controlledOffenseIndex];
        const float shockRadius = spec.tackleRadius * 2.6f;
        for (auto& def : state.defense) {
            const float dx = def.x - captain.x;
            const float dy = def.y - captain.y;
            const float dist = std::hypot(dx, dy);
            if (dist < shockRadius && dist > 0.001f) {
                const float push = 95.0f * spec.tackleForce;
                def.x = clampFieldX(def.x + (dx / dist) * push);
                def.y = clampFieldY(def.y + (dy / dist) * push);
                def.stunTimer = 1.25f;
            }
        }
    }
    // Speedster Afterburner: instant turbo refill boost
    if (state.selectedArchetype == ArchetypeId::Speedster) {
        state.turboMeter = std::min(100.0f, state.turboMeter + 45.0f);
    }
    return true;
}

inline bool throwPassToReceiver(GameState& state, int receiverIndex) {
    if (state.phase != GamePhase::LivePlay || state.ball.inFlight || state.ball.carrierIndex != 0) {
        return false;
    }
    if (receiverIndex < 1 || receiverIndex >= static_cast<int>(state.offense.size())) {
        return false;
    }

    const auto& spec = getArchetypeSpec(state.selectedArchetype);
    const auto& qb = state.offense[0];
    const auto& wr = state.offense[receiverIndex];

    float passSpeed = spec.passSpeed;
    if (state.selectedArchetype == ArchetypeId::Sharpshooter && state.signatureActiveTimer > 0.0f) {
        passSpeed *= 1.35f;
    }

    // Lead the receiver based on flight time and route velocity
    const float wrVx = (std::abs(wr.vx) > 1.0f || std::abs(wr.vy) > 1.0f) ? wr.vx : 275.0f;
    const float wrVy = (std::abs(wr.vx) > 1.0f || std::abs(wr.vy) > 1.0f) ? wr.vy : 0.0f;
    const float rawDist = std::hypot(wr.x - qb.x, wr.y - qb.y);
    const float leadTime = rawDist / passSpeed;
    const float targetX = clampFieldX(wr.x + wrVx * leadTime);
    const float targetY = clampFieldY(wr.y + wrVy * leadTime);
    const float dx = targetX - qb.x;
    const float dy = targetY - qb.y;
    const float dist = std::hypot(dx, dy);
    if (dist < 1.0f) return false;

    state.ball.carrierIndex = -1;
    state.ball.targetReceiver = receiverIndex;
    state.ball.inFlight = true;
    state.ball.flightTimer = 0.0f;
    state.ball.maxFlightTime = std::clamp(dist / passSpeed + 0.35f, 0.5f, 2.0f);
    state.ball.x = qb.x;
    state.ball.y = qb.y;
    state.ball.vx = (dx / dist) * passSpeed;
    state.ball.vy = (dy / dist) * passSpeed;
    return true;
}

inline void finishPlay(GameState& state, PlayOutcome outcome, float spotYards) {
    state.lastOutcome = outcome;
    state.phase = GamePhase::PlayOver;
    state.playOverTimer = 1.45f;
    state.ball.inFlight = false;

    if (outcome == PlayOutcome::Touchdown) {
        state.scoreOffense += 7;
        state.screenShakeTimer = 0.35f;
        return;
    }

    if (outcome == PlayOutcome::Incomplete) {
        state.down += 1;
        if (state.down > kMaxDowns) {
            state.lastOutcome = PlayOutcome::TurnoverOnDowns;
            state.scoreDefense += 3;
        }
        return;
    }

    // Tackled at spotYards
    state.lineOfScrimmageYards = std::clamp(spotYards, 1.0f, 99.0f);
    if (state.lineOfScrimmageYards >= state.firstDownLineYards) {
        state.down = 1;
        state.firstDownLineYards = std::min(100.0f, state.lineOfScrimmageYards + kFirstDownYards);
        state.lastOutcome = PlayOutcome::FirstDown;
    } else {
        state.down += 1;
        if (state.down > kMaxDowns) {
            state.lastOutcome = PlayOutcome::TurnoverOnDowns;
            state.scoreDefense += 3;
        }
    }
}

inline void stepGame(GameState& state, const InputState& input, float dt) {
    if (dt <= 0.0f) return;
    if (dt > 0.05f) dt = 0.05f;

    if (state.screenShakeTimer > 0.0f) {
        state.screenShakeTimer = std::max(0.0f, state.screenShakeTimer - dt);
    }

    if (input.backToDraftPressed && state.phase != GamePhase::Draft) {
        state.phase = GamePhase::Draft;
        return;
    }

    if (state.phase == GamePhase::Draft) {
        if (input.navLeftPressed) cycleArchetype(state, -1);
        if (input.navRightPressed) cycleArchetype(state, +1);
        if (input.actionAPressed) {
            confirmDraftAndStart(state, state.tournament.runSeed);
        }
        return;
    }

    if (state.phase == GamePhase::Bracket) {
        if (input.actionYPressed || input.navLeftPressed || input.navRightPressed) {
            state.tournament.scoutingBossPreview = !state.tournament.scoutingBossPreview;
        }
        if (input.actionAPressed) {
            state.tournament.scoutingBossPreview = false;
            startCurrentRoundMatch(state);
        }
        return;
    }

    if (state.phase == GamePhase::PreSnap) {
        if (input.actionAPressed) {
            state.phase = GamePhase::LivePlay;
            state.playElapsed = 0.0f;
        }
        return;
    }

    if (state.phase == GamePhase::PlayOver) {
        state.playOverTimer -= dt;
        if (state.playOverTimer <= 0.0f || input.actionAPressed) {
            if (state.scoreOffense >= kMatchTargetScore) {
                advanceTournamentAfterWin(state);
                state.phase = GamePhase::MatchOver;
            } else if (state.scoreDefense >= kMatchTargetScore) {
                recordTournamentLoss(state);
                state.phase = GamePhase::MatchOver;
            } else if (state.lastOutcome == PlayOutcome::Touchdown ||
                       state.lastOutcome == PlayOutcome::TurnoverOnDowns) {
                startNewDrive(state, 20.0f);
            } else {
                setupPreSnapFormation(state);
            }
        }
        return;
    }

    if (state.phase == GamePhase::MatchOver) {
        if (input.actionAPressed) {
            if (state.tournament.eliminated || state.tournament.champion) {
                state.tournament.runSeed += 1;
                state.phase = GamePhase::Draft;
            } else {
                state.phase = GamePhase::Bracket;
            }
        }
        return;
    }

    // LivePlay
    state.playElapsed += dt;
    const auto& spec = getArchetypeSpec(state.selectedArchetype);

    if (state.signatureCooldown > 0.0f) {
        state.signatureCooldown = std::max(0.0f, state.signatureCooldown - dt);
    }
    if (state.signatureActiveTimer > 0.0f) {
        state.signatureActiveTimer = std::max(0.0f, state.signatureActiveTimer - dt);
    }

    if (input.actionYPressed) {
        activateSignature(state);
    }

    // Passing controls when QB holds the ball
    if (!state.ball.inFlight && state.ball.carrierIndex == 0) {
        if (input.actionXPressed) {
            throwPassToReceiver(state, 1);
        } else if (input.actionBPressed) {
            throwPassToReceiver(state, 2);
        } else if (input.actionAPressed && state.playElapsed > 0.12f) {
            // A passes to whichever receiver is further downfield
            const int bestWr = (state.offense[1].x >= state.offense[2].x) ? 1 : 2;
            throwPassToReceiver(state, bestWr);
        }
    }

    // Move controlled offensive player
    float mx = input.moveX;
    float my = input.moveY;
    const float mlen = std::hypot(mx, my);
    if (mlen > 1.0f) {
        mx /= mlen;
        my /= mlen;
    }

    const bool usingTurbo = input.turboHeld && state.turboMeter > 1.0f && mlen > 0.1f;
    if (usingTurbo) {
        state.turboMeter = std::max(0.0f, state.turboMeter - 36.0f * dt);
    } else {
        state.turboMeter = std::min(100.0f, state.turboMeter + 22.0f * dt);
    }

    float moveSpeed = usingTurbo ? spec.turboSpeed : spec.baseSpeed;
    if (state.signatureActiveTimer > 0.0f) {
        if (state.selectedArchetype == ArchetypeId::Speedster) {
            moveSpeed *= 1.32f;
        } else if (state.selectedArchetype == ArchetypeId::Playmaker) {
            moveSpeed *= 1.18f;
        }
    }

    auto& ctrl = state.offense[state.controlledOffenseIndex];
    ctrl.vx = mx * moveSpeed;
    ctrl.vy = my * moveSpeed;
    ctrl.x = clampFieldX(ctrl.x + ctrl.vx * dt);
    ctrl.y = clampFieldY(ctrl.y + ctrl.vy * dt);

    // AI route running for non-controlled receivers
    float wrSpeed = 275.0f;
    if (state.selectedArchetype == ArchetypeId::Playmaker && state.signatureActiveTimer > 0.0f) {
        wrSpeed *= 1.25f;
    }
    for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
        if (i == state.controlledOffenseIndex) continue;
        auto& wr = state.offense[i];
        float dirX = 1.0f;
        float dirY = (i == 1) ? (state.playElapsed > 1.1f ? 0.35f : -0.15f)
                              : (state.playElapsed > 1.1f ? -0.35f : 0.15f);
        const float n = std::hypot(dirX, dirY);
        dirX /= n;
        dirY /= n;
        wr.vx = dirX * wrSpeed;
        wr.vy = dirY * wrSpeed;
        wr.x = clampFieldX(wr.x + wr.vx * dt);
        wr.y = clampFieldY(wr.y + wr.vy * dt);
    }

    // Update ball
    if (state.ball.inFlight) {
        state.ball.flightTimer += dt;
        state.ball.x += state.ball.vx * dt;
        state.ball.y += state.ball.vy * dt;

        float catchRadius = spec.catchRadius;
        if (state.selectedArchetype == ArchetypeId::Playmaker && state.signatureActiveTimer > 0.0f) {
            catchRadius *= 1.35f;
        }

        // Check catch by receivers
        for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
            const float d = std::hypot(state.ball.x - state.offense[i].x,
                                       state.ball.y - state.offense[i].y);
            if (d <= catchRadius) {
                state.ball.inFlight = false;
                state.ball.carrierIndex = i;
                state.controlledOffenseIndex = i;
                break;
            }
        }

        if (state.ball.inFlight) {
            const bool outOfBounds = (state.ball.x <= kFieldLeftX || state.ball.x >= kFieldRightX ||
                                      state.ball.y <= kFieldTopY || state.ball.y >= kFieldBottomY);
            if (outOfBounds || state.ball.flightTimer >= state.ball.maxFlightTime) {
                finishPlay(state, PlayOutcome::Incomplete, state.lineOfScrimmageYards);
                return;
            }
        }
    } else if (state.ball.carrierIndex >= 0) {
        const auto& carrier = state.offense[state.ball.carrierIndex];
        state.ball.x = carrier.x;
        state.ball.y = carrier.y;
    }

    // Check touchdown
    if (!state.ball.inFlight && state.ball.carrierIndex >= 0) {
        const auto& carrier = state.offense[state.ball.carrierIndex];
        if (carrier.x >= kGoalRightX) {
            finishPlay(state, PlayOutcome::Touchdown, 100.0f);
            return;
        }
    }

    // Defense AI pursuit & coverage (driven by opponent TeamSpec)
    const auto& opp = getTeamSpec(getCurrentOpponentId(state));
    const float defBaseSpeed = opp.defenseSpeed;
    for (int i = 0; i < static_cast<int>(state.defense.size()); ++i) {
        auto& def = state.defense[i];
        if (def.stunTimer > 0.0f) {
            def.stunTimer = std::max(0.0f, def.stunTimer - dt);
            continue;
        }

        float tx = state.ball.x;
        float ty = state.ball.y;
        // If ball is still with QB and i > 0, cover assigned WR until QB crosses LOS
        if (!state.ball.inFlight && state.ball.carrierIndex == 0 && i > 0 &&
            state.offense[0].x < yardToX(state.lineOfScrimmageYards)) {
            tx = state.offense[i].x + opp.coverageOffset;
            ty = state.offense[i].y;
        }

        const float speed = (i == 0) ? (defBaseSpeed * opp.rushMultiplier) : defBaseSpeed;
        const float dx = tx - def.x;
        const float dy = ty - def.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 1.0f) {
            def.vx = (dx / dist) * speed;
            def.vy = (dy / dist) * speed;
            def.x = clampFieldX(def.x + def.vx * dt);
            def.y = clampFieldY(def.y + def.vy * dt);
        }

        // Check tackle on ball carrier
        if (!state.ball.inFlight && state.ball.carrierIndex >= 0) {
            const auto& carrier = state.offense[state.ball.carrierIndex];
            const float tackleDist = std::hypot(def.x - carrier.x, def.y - carrier.y);
            const bool evadeActive = (state.selectedArchetype == ArchetypeId::Speedster &&
                                      state.signatureActiveTimer > 0.0f);
            if (!evadeActive && tackleDist <= opp.tackleRadius) {
                state.screenShakeTimer = 0.22f;
                finishPlay(state, PlayOutcome::Tackled, xToYard(carrier.x));
                return;
            }
        }
    }
}

} // namespace blitz
