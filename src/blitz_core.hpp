#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>

#include "achievements.hpp"

namespace blitz {

inline constexpr float kScreenWidth = 1280.0f;
inline constexpr float kScreenHeight = 720.0f;

// 10-foot TV title-safe area (5% overscan margin on 1280x720 for Xbox XR-046)
inline constexpr int kTvSafeMarginX = 64;
inline constexpr int kTvSafeMarginY = 36;
inline constexpr int kTvSafeLeft = kTvSafeMarginX;
inline constexpr int kTvSafeRight = static_cast<int>(kScreenWidth) - kTvSafeMarginX;
inline constexpr int kTvSafeTop = kTvSafeMarginY;
inline constexpr int kTvSafeBottom = static_cast<int>(kScreenHeight) - kTvSafeMarginY;

struct SafeRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

inline bool isInsideSafeZone(int x, int y, int w, int h) {
    if (w < 0 || h < 0) return false;
    return x >= kTvSafeLeft &&
           y >= kTvSafeTop &&
           (x + w) <= kTvSafeRight &&
           (y + h) <= kTvSafeBottom;
}

inline SafeRect clampToSafeZone(int x, int y, int w, int h) {
    const int maxW = kTvSafeRight - kTvSafeLeft;
    const int maxH = kTvSafeBottom - kTvSafeTop;
    const int clampedW = std::clamp(w, 0, maxW);
    const int clampedH = std::clamp(h, 0, maxH);
    const int clampedX = std::clamp(x, kTvSafeLeft, kTvSafeRight - clampedW);
    const int clampedY = std::clamp(y, kTvSafeTop, kTvSafeBottom - clampedH);
    return SafeRect{clampedX, clampedY, clampedW, clampedH};
}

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
inline constexpr int kPlayersPerSide = 5;
inline constexpr int kMaxLocalPlayers = 4;
inline constexpr float kWallZoneMargin = 46.0f;
inline constexpr int kTotalRounds = 4;
inline constexpr int kMatchTargetScore = 14;

enum class LocalPlayMode : uint8_t {
    Solo = 0,
    CouchCoOp = 1,
    CouchVersus = 2
};

enum class ArchetypeId : uint8_t {
    Speedster = 0,
    Enforcer = 1,
    Sharpshooter = 2,
    Playmaker = 3,
    BlitzViper = 4,
    IronLegend = 5,
    Count = 6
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
    int unlockCost;
};

inline constexpr std::array<ArchetypeSpec, 6> kArchetypes{{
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
        56, 189, 248,
        0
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
        239, 68, 68,
        0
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
        250, 204, 21,
        0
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
        74, 222, 128,
        0
    },
    {
        ArchetypeId::BlitzViper,
        "BLITZ VIPER",
        "WR / KR",
        "SONIC JUKE",
        "HYPER SPEED + TURBO REFILL",
        365.0f,
        555.0f,
        740.0f,
        30.0f,
        0.90f,
        40.0f,
        4.8f,
        1.8f,
        236, 72, 153,
        25
    },
    {
        ArchetypeId::IronLegend,
        "IRON LEGEND",
        "QB / LB",
        "TITAN PULSE",
        "SHOCKWAVE + LASER SPIRAL",
        310.0f,
        485.0f,
        880.0f,
        40.0f,
        1.50f,
        36.0f,
        5.0f,
        1.8f,
        245, 158, 11,
        40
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
    LockerRoom,
    Bracket,
    RelicDraft,
    CursePact,
    Halftime,
    PreSnap,
    LivePlay,
    PlayOver,
    MatchOver,
    Title,
    Paused
};

enum class SfxId : uint8_t {
    MenuMove = 0,
    MenuConfirm = 1,
    Whistle = 2,
    Hit = 3,
    CrowdCheer = 4,
    PassThrow = 5,
    Catch = 6,
    TouchdownHorn = 7,
    LateralPitch = 8,
    GamebreakerChime = 9,
    FirstDownStinger = 10,
    FourthDownStinger = 11,
    TurnoverStinger = 12,
    Count = 13
};

struct SafeZoneRect {
    int x = 0;
    int y = 0;
    int w = 1280;
    int h = 720;
};

inline SafeZoneRect computeSafeZoneRect(int screenW, int screenH, int safeZonePct) {
    const int clampedPct = std::clamp(safeZonePct, 0, 12);
    const int insetX = (screenW * clampedPct) / 100;
    const int insetY = (screenH * clampedPct) / 100;
    return SafeZoneRect{
        insetX,
        insetY,
        std::max(1, screenW - 2 * insetX),
        std::max(1, screenH - 2 * insetY)
    };
}

inline void applyRadialDeadzone(float rawX, float rawY, float deadzone, float& outX, float& outY) {
    const float dz = std::clamp(deadzone, 0.05f, 0.60f);
    const float mag = std::hypot(rawX, rawY);
    if (mag <= dz || mag <= 1e-6f) {
        outX = 0.0f;
        outY = 0.0f;
        return;
    }
    const float clampedMag = std::min(1.0f, mag);
    const float rescaled = (clampedMag - dz) / (1.0f - dz);
    outX = (rawX / mag) * rescaled;
    outY = (rawY / mag) * rescaled;
}

enum class StadiumId : uint8_t {
    NeonTurf = 0,
    MidnightDome = 1,
    VolcanoBowl = 2,
    IceColiseum = 3,
    Count = 4
};

struct StadiumSpec {
    StadiumId id;
    const char* name;
    const char* perkDesc;
    int unlockCost;
    uint8_t turfR;
    uint8_t turfG;
    uint8_t turfB;
    uint8_t ezLeftR;
    uint8_t ezLeftG;
    uint8_t ezLeftB;
    uint8_t ezRightR;
    uint8_t ezRightG;
    uint8_t ezRightB;
    uint8_t lineR;
    uint8_t lineG;
    uint8_t lineB;
    float turboRegenMult;
    float passSpeedMult;
};

inline constexpr std::array<StadiumSpec, 4> kStadiums{{
    {
        StadiumId::NeonTurf,
        "NEON TURF",
        "CLASSIC ARENA (STANDARD RULES)",
        0,
        20, 83, 45,
        30, 58, 138,
        127, 29, 29,
        134, 239, 172,
        1.0f, 1.0f
    },
    {
        StadiumId::MidnightDome,
        "MIDNIGHT DOME",
        "+10 PCT TURBO REGEN +5 PCT PASS",
        20,
        17, 24, 39,
        49, 46, 129,
        88, 28, 135,
        56, 189, 248,
        1.10f, 1.05f
    },
    {
        StadiumId::VolcanoBowl,
        "VOLCANO BOWL",
        "+20 PCT TURBO REGEN",
        30,
        45, 24, 16,
        154, 52, 18,
        127, 29, 29,
        251, 146, 60,
        1.20f, 1.0f
    },
    {
        StadiumId::IceColiseum,
        "ICE COLISEUM",
        "+15 PCT PASS VELOCITY",
        35,
        15, 41, 66,
        14, 116, 144,
        30, 64, 175,
        186, 230, 253,
        1.0f, 1.15f
    }
}};

inline const StadiumSpec& getStadiumSpec(StadiumId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kStadiums.size()) {
        return kStadiums[0];
    }
    return kStadiums[idx];
}

enum class AchievementId : uint8_t {
    Boomshakalaka = 0,
    NoFlagsAllowed = 1,
    TripleSportChampion = 2,
    Count = 3
};

inline constexpr int kBoomshakalakaTarget = 10;
inline constexpr int kNoFlagsAllowedTarget = 50;
inline constexpr uint8_t kTripleSportBossMask = 0x07;

struct AchievementSpec {
    AchievementId id;
    const char* name;
    const char* desc;
    int targetCount;
};

inline constexpr std::array<AchievementSpec, 3> kAchievements{{
    {
        AchievementId::Boomshakalaka,
        "BOOMSHAKALAKA",
        "REACH 10 ON-FIRE STREAKS (2+ PLAY COMBOS)",
        kBoomshakalakaTarget
    },
    {
        AchievementId::NoFlagsAllowed,
        "NO FLAGS ALLOWED",
        "DELIVER 50 LATE HITS AFTER THE WHISTLE",
        kNoFlagsAllowedTarget
    },
    {
        AchievementId::TripleSportChampion,
        "TRIPLE-SPORT CHAMPION",
        "DEFEAT ALL 3 SPORT BOSSES IN FINALS",
        3
    }
}};

inline const AchievementSpec& getAchievementSpec(AchievementId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kAchievements.size()) {
        return kAchievements[0];
    }
    return kAchievements[idx];
}

enum class LockerCategory : uint8_t {
    Captains = 0,
    Stadiums = 1,
    StartingRelics = 2,
    Achievements = 3,
    Count = 4
};

enum class RelicId : uint8_t {
    PermanentOnFire = 0,
    ExplosiveTackles = 1,
    MagneticBall = 2,
    TeleportPass = 3,
    GiantGoalposts = 4,
    BumperWalls = 5,
    RocketArm = 6,
    GreasedPig = 7,
    FourthDownAssassin = 8,
    Blitzkrieg = 9,
    IceInVeins = 10,
    ChainMover = 11,
    Count = 12
};

struct RelicSpec {
    RelicId id;
    const char* name;
    const char* shortTag;
    const char* hudBadge;
    const char* descLine1;
    const char* descLine2;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<RelicSpec, 12> kRelics{{
    {
        RelicId::PermanentOnFire,
        "PERMANENT ON FIRE",
        "SPEED + TURBO",
        "FIRE",
        "+18 MOVE SPEED",
        "MAX TURBO ALWAYS ON",
        249, 115, 22
    },
    {
        RelicId::ExplosiveTackles,
        "EXPLOSIVE TACKLES",
        "BLAST + STUN",
        "BLST",
        "BLAST ON CONTACT (1/PLAY)",
        "+50 SIG SHOCKWAVE",
        239, 68, 68
    },
    {
        RelicId::MagneticBall,
        "MAGNETIC BALL",
        "CATCH + HOMING",
        "MAG",
        "+65 CATCH RADIUS",
        "PASSES CURVE TO WR",
        56, 189, 248
    },
    {
        RelicId::TeleportPass,
        "TELEPORT PASS",
        "INSTANT WARP",
        "WARP",
        "PASSES WARP TO WR",
        "ZERO FLIGHT TIME",
        168, 85, 247
    },
    {
        RelicId::GiantGoalposts,
        "GIANT GOALPOSTS",
        "90YD GOAL + PTS",
        "90YD",
        "TD AT 90 YARD LINE",
        "+2 BONUS TD POINTS",
        250, 204, 21
    },
    {
        RelicId::BumperWalls,
        "BUMPER WALLS",
        "PINBALL TURF",
        "BMPR",
        "PASSES BOUNCE SIDELINES",
        "CARRIER WALL BOOST",
        74, 222, 128
    },
    {
        RelicId::RocketArm,
        "ROCKET ARM",
        "LASER PASS +35%",
        "RCKT",
        "+35 PCT PASS VELOCITY",
        "FLAT ARC + 25YD +10 GB",
        251, 146, 60
    },
    {
        RelicId::GreasedPig,
        "GREASED PIG",
        "BREAK TACKLES",
        "SLIP",
        "SLIP 1ST TACKLE/PLAY",
        "+20 PCT STIFF & SPIN",
        244, 114, 182
    },
    {
        RelicId::FourthDownAssassin,
        "4TH-DOWN ASSASSIN",
        "CLUTCH 4TH DOWN",
        "4TH",
        "4TH DN: +30 PCT SPD",
        "+25 PCT CAT + 2 TD PTS",
        192, 132, 252
    },
    {
        RelicId::Blitzkrieg,
        "BLITZKRIEG",
        "DEFENSE FURY",
        "BLTZ",
        "DEF +25 PCT SPD + RAD",
        "BIG HIT FUMBLE + STUN",
        245, 158, 11
    },
    {
        RelicId::IceInVeins,
        "ICE IN VEINS",
        "CLUTCH METER",
        "ICE",
        "2X GAMEBREAKER GAIN",
        "+20 PCT CLUTCH SPD/GB+",
        125, 211, 252
    },
    {
        RelicId::ChainMover,
        "CHAIN MOVER",
        "1ST DOWN ENGINE",
        "20YD",
        "20YD 1ST DOWNS (-10YD)",
        "1ST DN: MAX TURBO +1PT",
        34, 197, 94
    }
}};

inline const RelicSpec& getRelicSpec(RelicId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kRelics.size()) {
        return kRelics[0];
    }
    return kRelics[idx];
}

enum class DuoRelicId : uint8_t {
    ShockwaveBlitz = 0,  // ExplosiveTackles + MagneticBall
    WarpInferno = 1,     // PermanentOnFire + TeleportPass
    PinballFortress = 2, // GiantGoalposts + BumperWalls
    CryoCannon = 3,      // RocketArm + IceInVeins
    PhantomChain = 4,    // GreasedPig + ChainMover
    ThunderBlitz = 5,    // Blitzkrieg + ExplosiveTackles
    ClutchReaper = 6,    // FourthDownAssassin + PermanentOnFire
    Count = 7
};

struct DuoRelicSpec {
    DuoRelicId id;
    RelicId first;
    RelicId second;
    const char* name;
    const char* hudBadge;
    const char* desc;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<DuoRelicSpec, 7> kDuoRelics{{
    {
        DuoRelicId::ShockwaveBlitz,
        RelicId::ExplosiveTackles,
        RelicId::MagneticBall,
        "SHOCKWAVE BLITZ",
        "SHOCKWAVE",
        "190PX BLAST + MAGNET CATCH",
        244, 63, 94
    },
    {
        DuoRelicId::WarpInferno,
        RelicId::PermanentOnFire,
        RelicId::TeleportPass,
        "WARP INFERNO",
        "WARPFIRE",
        "TELEPORT IGNITES +30 SPD",
        245, 158, 11
    },
    {
        DuoRelicId::PinballFortress,
        RelicId::GiantGoalposts,
        RelicId::BumperWalls,
        "PINBALL FORTRESS",
        "PINBALL",
        "FAST SIG + 10PT TDS",
        34, 211, 238
    },
    {
        DuoRelicId::CryoCannon,
        RelicId::RocketArm,
        RelicId::IceInVeins,
        "CRYO CANNON",
        "CRYO",
        "FROST NOVA ON CATCH +15% PAS",
        103, 232, 249
    },
    {
        DuoRelicId::PhantomChain,
        RelicId::GreasedPig,
        RelicId::ChainMover,
        "PHANTOM CHAIN",
        "PHANTOM",
        "2 SLIPS/PLAY + SURGE +2 PT 1ST",
        244, 114, 182
    },
    {
        DuoRelicId::ThunderBlitz,
        RelicId::Blitzkrieg,
        RelicId::ExplosiveTackles,
        "THUNDER BLITZ",
        "THUNDER",
        "DEF SHOCKWAVE + 2X BLASTS",
        251, 146, 60
    },
    {
        DuoRelicId::ClutchReaper,
        RelicId::FourthDownAssassin,
        RelicId::PermanentOnFire,
        "CLUTCH REAPER",
        "REAPER",
        "3RD/4TH DN OVERDRIVE +2 TD PT",
        192, 132, 252
    }
}};

inline const DuoRelicSpec& getDuoRelicSpec(DuoRelicId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kDuoRelics.size()) {
        return kDuoRelics[0];
    }
    return kDuoRelics[idx];
}

inline constexpr float kHalftimeChaosDuration = 30.0f;

enum class HalftimeChaosId : uint8_t {
    None = 0,
    GoldenBall = 1,
    LowGravity = 2,
    BumperTurf = 3,
    Count = 4
};

struct HalftimeChaosSpec {
    HalftimeChaosId id;
    const char* name;
    const char* tag;
    const char* desc;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<HalftimeChaosSpec, 4> kHalftimeChaosSpecs{{
    {HalftimeChaosId::None, "NONE", "", "", 148, 163, 184},
    {HalftimeChaosId::GoldenBall, "GOLDEN BALL 2X PTS", "2X TD POINTS", "TOUCHDOWNS SCORE DOUBLE FOR 30S", 250, 204, 21},
    {HalftimeChaosId::LowGravity, "LOW GRAVITY", "FLOATY + SPEED", "LONG PASS HANGTIME + 20 PCT SPEED", 56, 189, 248},
    {HalftimeChaosId::BumperTurf, "BUMPER TURF", "PINBALL CHAOS", "SIDELINE BOUNCE + DEF KNOCKBACK", 74, 222, 128}
}};

inline const HalftimeChaosSpec& getHalftimeChaosSpec(HalftimeChaosId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kHalftimeChaosSpecs.size()) {
        return kHalftimeChaosSpecs[0];
    }
    return kHalftimeChaosSpecs[idx];
}

enum class CurseId : uint8_t {
    GlassCannon = 0,
    SuddenDeath = 1,
    BloodPact = 2,
    Count = 3
};

struct CurseSpec {
    CurseId id;
    const char* name;
    const char* rewardLine;
    const char* riskLine;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<CurseSpec, 3> kCurseSpecs{{
    {
        CurseId::GlassCannon,
        "2X SCORE / NO TURBO REGEN",
        "REWARD: 2X TOUCHDOWN POINTS",
        "CURSE: TURBO NEVER REGENERATES",
        244, 63, 94
    },
    {
        CurseId::SuddenDeath,
        "SUDDEN DEATH OVERTIME",
        "REWARD: +25 PCT SPEED + 1-SCORE WIN",
        "CURSE: ANY DEF SCORE ENDS MATCH",
        245, 158, 11
    },
    {
        CurseId::BloodPact,
        "BLITZ FRENZY PACT",
        "REWARD: +30 PCT PASS + 3 TD PTS",
        "CURSE: DEFENSE +35 PCT FASTER",
        168, 85, 247
    }
}};

inline const CurseSpec& getCurseSpec(CurseId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kCurseSpecs.size()) {
        return kCurseSpecs[0];
    }
    return kCurseSpecs[idx];
}

enum class PlayOutcome : uint8_t {
    None = 0,
    Touchdown,
    FirstDown,
    Tackled,
    Incomplete,
    TurnoverOnDowns,
    FumbleTurnover
};

enum class OffensePlayId : uint8_t {
    DaBomb = 0,
    HailMary,
    QbSweep,
    SlantBlitz,
    ScreenPass,
    JetSweep,
    CornerPost,
    GoalLineDive,
    Count
};

struct OffensePlaySpec {
    OffensePlayId id;
    const char* name;
    const char* tag;
    const char* formation;
    const char* desc;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline const std::array<OffensePlaySpec, static_cast<size_t>(OffensePlayId::Count)>& getOffensePlayTable() {
    static const std::array<OffensePlaySpec, static_cast<size_t>(OffensePlayId::Count)> table{{
        {OffensePlayId::DaBomb,       "DA BOMB",        "DEEP",   "PRO SET",   "POST + CORNER + DRAG",  249, 115, 22},
        {OffensePlayId::HailMary,     "HAIL MARY",      "BOMB",   "TRIPS",     "ALL STREAK TO ENDZONE", 250, 204, 21},
        {OffensePlayId::QbSweep,      "QB SWEEP",       "RUN",    "SHOTGUN",   "WIDE CLEAROUT + BLOCK",  74, 222, 128},
        {OffensePlayId::SlantBlitz,   "SLANT BLITZ",    "QUICK",  "PRO SET",   "FAST SLANTS + SEAM",     56, 189, 248},
        {OffensePlayId::ScreenPass,   "SCREEN PASS",    "SCREEN", "SHOTGUN",   "RB SCREEN + WALL BLOCK", 34, 211, 238},
        {OffensePlayId::JetSweep,     "JET SWEEP",      "SPEED",  "TRIPS",     "WR1 JET + BACKSIDE",    244, 114, 182},
        {OffensePlayId::CornerPost,   "CORNER POST",    "FLOOD",  "TRIPS",     "TRIPS FLOOD + CORNER",  168,  85, 247},
        {OffensePlayId::GoalLineDive, "GOAL LINE DIVE", "POWER",  "GOAL-LINE", "BUNCH POWER + TE SEAM", 251, 146, 60},
    }};
    return table;
}

inline const OffensePlaySpec& getOffensePlaySpec(OffensePlayId id) {
    const auto idx = static_cast<size_t>(id);
    const auto& t = getOffensePlayTable();
    return t[idx < t.size() ? idx : 0];
}

enum class DefensePlayId : uint8_t {
    ManBlitz = 0,
    Cover2Zone,
    AllOutRush,
    SpyContain,
    Count
};

struct DefensePlaySpec {
    DefensePlayId id;
    const char* name;
    const char* tag;
    const char* desc;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline const std::array<DefensePlaySpec, static_cast<size_t>(DefensePlayId::Count)>& getDefensePlayTable() {
    static const std::array<DefensePlaySpec, static_cast<size_t>(DefensePlayId::Count)> table{{
        {DefensePlayId::ManBlitz,   "MAN BLITZ",   "BLITZ", "TIGHT MAN + 1 RUSHER",   239, 68, 68},
        {DefensePlayId::Cover2Zone, "COVER 2",     "ZONE",  "2 DEEP SAFETIES",        56, 189, 248},
        {DefensePlayId::AllOutRush, "ALL-OUT RUSH","HEAVY", "3 RUSHERS AT QB",        249, 115, 22},
        {DefensePlayId::SpyContain, "SPY CONTAIN", "SPY",   "CONTAIN QB SCRAMBLES",   168, 85, 247},
    }};
    return table;
}

inline const DefensePlaySpec& getDefensePlaySpec(DefensePlayId id) {
    const auto idx = static_cast<size_t>(id);
    const auto& t = getDefensePlayTable();
    return t[idx < t.size() ? idx : 0];
}

inline void getReceiverRouteDir(OffensePlayId play, int receiverIdx, float elapsed, float& outDirX, float& outDirY) {
    float dirX = 1.0f;
    float dirY = 0.0f;
    switch (play) {
        case OffensePlayId::DaBomb:
            if (receiverIdx == 1) {
                dirY = (elapsed > 1.0f) ? 0.42f : -0.10f; // WR1 deep post
            } else if (receiverIdx == 2) {
                dirY = (elapsed > 1.0f) ? 0.48f : -0.22f; // WR2 deep corner/out
            } else if (receiverIdx == 3) {
                dirX = (elapsed > 0.55f) ? 0.72f : 0.90f;
                dirY = (elapsed > 0.55f) ? 0.68f : 0.0f; // TE drag across middle
            } else {
                dirX = (elapsed > 0.50f) ? 0.92f : 0.35f;
                dirY = (elapsed > 0.50f) ? 0.25f : 0.65f; // RB wheel
            }
            break;
        case OffensePlayId::HailMary:
            if (receiverIdx == 1) {
                dirY = (elapsed > 1.35f) ? 0.22f : -0.05f;
            } else if (receiverIdx == 2) {
                dirY = (elapsed > 1.35f) ? -0.22f : 0.05f;
            } else if (receiverIdx == 3) {
                dirY = (elapsed > 1.25f) ? -0.12f : 0.12f;
            } else {
                dirX = (elapsed > 0.65f) ? 0.95f : 0.25f;
                dirY = (elapsed > 0.65f) ? -0.20f : -0.50f;
            }
            break;
        case OffensePlayId::QbSweep:
            if (receiverIdx == 1) {
                dirY = -0.18f; // Clear out top
            } else if (receiverIdx == 2) {
                dirX = 0.85f;
                dirY = -0.35f; // Crackback / clear
            } else if (receiverIdx == 3) {
                dirX = (elapsed > 0.45f) ? 0.88f : 0.65f;
                dirY = (elapsed > 0.45f) ? 0.35f : 0.55f; // Lead block / flat
            } else {
                dirX = 0.60f;
                dirY = (elapsed > 0.5f) ? 0.55f : 0.80f; // RB lead outside
            }
            break;
        case OffensePlayId::ScreenPass:
            if (receiverIdx == 1) {
                dirY = -0.12f; // WR1 deep decoy
            } else if (receiverIdx == 2) {
                dirX = 0.85f;
                dirY = -0.30f; // WR2 slant clear
            } else if (receiverIdx == 3) {
                dirX = 0.78f;
                dirY = 0.52f; // TE lead screen wall
            } else {
                dirX = (elapsed > 0.50f) ? 0.92f : 0.15f;
                dirY = (elapsed > 0.50f) ? 0.28f : 0.95f; // RB flat screen
            }
            break;
        case OffensePlayId::JetSweep:
            if (receiverIdx == 1) {
                dirX = (elapsed > 0.40f) ? 0.92f : 0.35f;
                dirY = (elapsed > 0.40f) ? 0.25f : 0.88f; // WR1 jet motion across
            } else if (receiverIdx == 2) {
                dirY = -0.15f; // WR2 clear top
            } else if (receiverIdx == 3) {
                dirX = 0.88f;
                dirY = 0.35f; // TE seal edge
            } else {
                dirX = 0.70f;
                dirY = -0.55f; // RB fake opposite
            }
            break;
        case OffensePlayId::CornerPost:
            if (receiverIdx == 1) {
                dirY = (elapsed > 0.70f) ? -0.62f : 0.0f; // WR1 sharp corner
            } else if (receiverIdx == 2) {
                dirY = (elapsed > 0.65f) ? 0.55f : -0.05f; // WR2 deep post
            } else if (receiverIdx == 3) {
                dirX = (elapsed > 0.45f) ? 0.85f : 0.95f;
                dirY = (elapsed > 0.45f) ? -0.52f : 0.0f; // TE out route
            } else {
                dirX = 0.82f;
                dirY = 0.52f; // RB checkdown flat
            }
            break;
        case OffensePlayId::GoalLineDive:
            if (receiverIdx == 1) {
                dirY = (elapsed > 0.45f) ? -0.45f : 0.10f; // WR1 fade
            } else if (receiverIdx == 2) {
                dirY = (elapsed > 0.45f) ? 0.45f : -0.10f; // WR2 fade
            } else if (receiverIdx == 3) {
                dirY = 0.0f; // TE straight seam
            } else {
                dirX = 0.99f;
                dirY = (elapsed > 0.35f) ? 0.12f : 0.0f; // RB downhill dive
            }
            break;
        case OffensePlayId::SlantBlitz:
        default:
            if (receiverIdx == 1) {
                dirY = (elapsed > 0.35f) ? 0.65f : 0.05f; // Quick slant in
            } else if (receiverIdx == 2) {
                dirY = (elapsed > 0.35f) ? -0.65f : -0.05f; // Quick slant in
            } else if (receiverIdx == 3) {
                dirY = (elapsed > 0.65f) ? -0.18f : 0.05f; // TE seam
            } else {
                dirX = (elapsed > 0.40f) ? 0.80f : 0.20f;
                dirY = (elapsed > 0.40f) ? 0.45f : 0.85f; // RB swing
            }
            break;
    }
    const float n = std::hypot(dirX, dirY);
    if (n > 1e-5f) {
        outDirX = dirX / n;
        outDirY = dirY / n;
    } else {
        outDirX = 1.0f;
        outDirY = 0.0f;
    }
}

struct InputState {
    float moveX = 0.0f;
    float moveY = 0.0f;
    bool turboHeld = false;
    bool actionAPressed = false;  // Draft confirm / Snap / Pass downfield / Dive & Diving Catch
    bool actionXPressed = false;  // Pass WR1 / Stiff-Arm / Diving Catch / Locker Room
    bool actionBPressed = false;  // Pass WR2 / Wall-Juke or Spin Move / Back
    bool actionYPressed = false;  // Signature ability / Achievements
    bool actionLBPressed = false; // Pass TE3 / Hurdle
    bool actionRBPressed = false; // Lateral Pitch Pass
    bool navLeftPressed = false;
    bool navRightPressed = false;
    bool navUpPressed = false;
    bool navDownPressed = false;
    bool backToDraftPressed = false;
    bool pausePressed = false;
    bool bulletPassRequested = false;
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
    float z = 0.0f; // Airborne height for hurdles/dives
};

struct BallState {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float launchX = 0.0f;
    float z = 0.0f;
    float vz = 0.0f;
    bool isBulletPass = false;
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

inline constexpr std::array<int, 12> kStartingRelicCosts{{
    30, // PermanentOnFire
    30, // ExplosiveTackles
    25, // MagneticBall
    35, // TeleportPass
    30, // GiantGoalposts
    25, // BumperWalls
    30, // RocketArm
    30, // GreasedPig
    25, // FourthDownAssassin
    30, // Blitzkrieg
    35, // IceInVeins
    35  // ChainMover
}};

inline int getStartingRelicCost(RelicId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kStartingRelicCosts.size()) return 30;
    return kStartingRelicCosts[idx];
}

struct MetaProfile {
    int trophyTokens = 0;
    int totalTokensEarned = 0;
    std::array<bool, static_cast<size_t>(ArchetypeId::Count)> unlockedCaptains{true, true, true, true, false, false};
    std::array<bool, static_cast<size_t>(StadiumId::Count)> unlockedStadiums{true, false, false, false};
    std::array<bool, static_cast<size_t>(RelicId::Count)> unlockedStartingRelics{};
    StadiumId selectedStadium = StadiumId::NeonTurf;
    int equippedStartingRelic = -1;

    int onFireStreaks = 0;
    int lateHits = 0;
    uint8_t defeatedBossMask = 0; // bit 0=Gridiron Titans (6), bit 1=Monstar Five (7), bit 2=Iron Strikers (8)
    std::array<bool, static_cast<size_t>(AchievementId::Count)> unlockedAchievements{};

    // U1: Audio, Controller & HUD Safe-Zone Settings
    int sfxVolume = 80;         // 0..100
    bool rumbleEnabled = true;
    float stickDeadzone = 0.20f; // 0.10..0.40
    int hudSafeZonePct = 5;     // 0..10%
    bool tutorialEnabled = true;
    int quarterLengthSeconds = 60; // 60, 90, or 120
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

    int controlledOffenseIndex = 0; // 0 = QB/Captain, 1 = WR1, 2 = WR2, 3 = TE, 4 = RB
    std::array<PlayerEntity, kPlayersPerSide> offense{};
    std::array<PlayerEntity, kPlayersPerSide> defense{};
    BallState ball{};

    // Wave 3: Between-Match Relics & Duo Synergies
    std::array<bool, static_cast<size_t>(RelicId::Count)> ownedRelics{};
    std::array<bool, static_cast<size_t>(DuoRelicId::Count)> ownedDuos{};
    std::array<RelicId, 3> relicChoices{};
    int relicChoiceCount = 0;
    int selectedRelicChoice = 0;
    int lastUnlockedDuo = -1;
    bool explosiveTackleUsedThisPlay = false;
    int explosiveTackleCountThisPlay = 0;
    int greasedSlipsUsedThisPlay = 0;
    float phantomSurgeTimer = 0.0f;
    float warpInfernoTimer = 0.0f;

    // Wave 4: Halftime Chaos Modifiers & Curse / Risk-Reward Pacts
    bool halftimeTriggered = false;
    HalftimeChaosId activeHalftimeChaos = HalftimeChaosId::None;
    float halftimeChaosTimer = 0.0f;

    std::array<bool, static_cast<size_t>(CurseId::Count)> ownedCurses{};
    std::array<CurseId, 2> curseChoices{};
    int curseChoiceCount = 0;
    int selectedCurseChoice = 0;
    bool cursePactOfferedThisRound = false;

    // Wave 5: Locker Room Meta-Shop, Currency & Persistent Achievements
    MetaProfile meta{};
    bool metaDirty = false;
    int lastTokensAwarded = 0;
    int onFireCombo = 0;
    bool onFireActive = false;
    LockerCategory lockerCategory = LockerCategory::Captains;
    int lockerCursor = 0;
    float lateHitFlashTimer = 0.0f;

    // Wave 6: 5v5 No-Penalty Blitz Rules & Street Turbo Moves
    float spinTimer = 0.0f;
    float wallJukeTimer = 0.0f;
    float wallJukeDirX = 0.75f;
    float wallJukeDirY = 0.0f;
    float hurdleTimer = 0.0f;
    bool hurdleBonusAwarded = false;
    float stiffArmTimer = 0.0f;
    float diveTimer = 0.0f;
    float diveRecoveryTimer = 0.0f;
    float diveDirX = 1.0f;
    float diveDirY = 0.0f;
    float moveCooldown = 0.0f;
    bool wallRunActive = false;
    bool divingCatchActive = false;
    int lateHitsThisPlay = 0;
    float playOverTotalElapsed = 0.0f;
    std::string calloutBanner{};
    float calloutTimer = 0.0f;

    // Xbox XR/TCR Certification & UWP Lifecycle State
    bool controllerConnected = false;
    bool hadControllerEver = false;
    bool controllerDisconnectedPause = false;
    bool suspended = false;
    uint64_t suspendCount = 0;

    // U1: Title / Pause / GameOver Menus + Audio & Rumble Event Queue
    GamePhase pausedFromPhase = GamePhase::PreSnap;
    GamePhase lockerReturnPhase = GamePhase::Draft;
    int titleCursor = 0;
    bool titleSettingsOpen = false;
    int titleSettingsCursor = 0;
    int pauseCursor = 0;
    int gameOverCursor = 0;
    bool quitRequested = false;

    uint32_t pendingSfxMask = 0;
    uint16_t pendingRumbleLow = 0;
    uint16_t pendingRumbleHigh = 0;
    uint32_t pendingRumbleMs = 0;

    // Achievements Step 1: JSON Save Store & Toast Banner
    AchievementStore achievementStore{};

    // Playtest v1 UX: Playbook & Tutorial
    OffensePlayId selectedOffensePlay = OffensePlayId::DaBomb;
    DefensePlayId selectedDefensePlay = DefensePlayId::ManBlitz;
    bool tutorialDismissedThisRun = false;

    // Playtest v1 Core Loop: Timed Quarters, Playable Defense & Anti-Spam AI
    int quarter = 1;
    float quarterClockSeconds = 60.0f;
    bool playerOnOffense = true;
    int controlledDefenseIndex = 0;
    OffensePlayId lastOffensePlay = OffensePlayId::Count;
    int offensePlayRepeatCount = 0;
    OffensePlayId aiSelectedOffensePlay = OffensePlayId::DaBomb;
    float aiThrowTimer = 0.0f;

    // Visuals & Juice: Dynamic Arcade Camera & Impact VFX
    float camFocusX = 640.0f;
    float camFocusY = 360.0f;
    float camZoom = 1.0f;
    float hitStopTimer = 0.0f;
    float impactX = 640.0f;
    float impactY = 360.0f;
    float impactVfxTimer = 0.0f;

    // NFL Street Gamebreaker Meter & Trench Blocking
    float gamebreakerMeter = 0.0f; // 0..100
    float gamebreakerTimer = 0.0f; // >0 when active
    bool gamebreakerShieldUsed = false;

    // 2-4 Player Local Couch Co-Op / Versus & Audibles
    LocalPlayMode localPlayMode = LocalPlayMode::Solo;
    int localPlayerCount = 1; // 1..4
    std::array<bool, kMaxLocalPlayers> slotConnected{true, false, false, false};
    std::array<int, kMaxLocalPlayers> localOffenseSlot{-1, -1, -1, -1};
    std::array<int, kMaxLocalPlayers> localDefenseSlot{-1, -1, -1, -1};
    uint32_t pendingRumbleSlotMask = 1u;
    bool audibleCalledThisPlay = false;

    // 3D Ball Arc, DB Interception Jump & 2-Point Conversion PAT
    float defJumpTimer = 0.0f;
    float defJumpCooldown = 0.0f;
    bool lastPlayWasInterception = false;
    bool patChoiceAvailable = false;
    bool patAttemptActive = false;
    bool patForOffense = true;
};

inline void addGamebreakerMeter(GameState& state, float amount) {
    if (state.gamebreakerTimer > 0.0f) return;
    if (static_cast<size_t>(RelicId::IceInVeins) < state.ownedRelics.size() &&
        state.ownedRelics[static_cast<size_t>(RelicId::IceInVeins)]) {
        amount *= 2.0f;
    }
    state.gamebreakerMeter = std::clamp(state.gamebreakerMeter + amount, 0.0f, 100.0f);
}

inline void emitSfx(GameState& state, SfxId id) {
    state.pendingSfxMask |= (1u << static_cast<uint8_t>(id));
}

inline void emitRumble(GameState& state, uint16_t lowFreq, uint16_t highFreq, uint32_t durationMs) {
    if (!state.meta.rumbleEnabled || durationMs == 0) return;
    if (lowFreq > state.pendingRumbleLow) state.pendingRumbleLow = lowFreq;
    if (highFreq > state.pendingRumbleHigh) state.pendingRumbleHigh = highFreq;
    if (durationMs > state.pendingRumbleMs) state.pendingRumbleMs = durationMs;
}

inline bool isCaptainUnlocked(const MetaProfile& meta, ArchetypeId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < meta.unlockedCaptains.size() && meta.unlockedCaptains[idx];
}

inline bool isStadiumUnlocked(const MetaProfile& meta, StadiumId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < meta.unlockedStadiums.size() && meta.unlockedStadiums[idx];
}

inline bool isStartingRelicUnlocked(const MetaProfile& meta, RelicId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < meta.unlockedStartingRelics.size() && meta.unlockedStartingRelics[idx];
}

inline bool hasAchievement(const MetaProfile& meta, AchievementId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < meta.unlockedAchievements.size() && meta.unlockedAchievements[idx];
}

inline int countUnlockedAchievements(const MetaProfile& meta) {
    int c = 0;
    for (bool unlocked : meta.unlockedAchievements) {
        if (unlocked) ++c;
    }
    return c;
}

inline int countDefeatedBosses(const MetaProfile& meta) {
    int c = 0;
    for (int i = 0; i < kBossTeamCount; ++i) {
        if ((meta.defeatedBossMask & (1u << i)) != 0) ++c;
    }
    return c;
}

inline bool evaluateAchievements(GameState& state) {
    bool newlyUnlocked = false;
    if (state.meta.onFireStreaks >= kBoomshakalakaTarget &&
        !state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::Boomshakalaka)]) {
        state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::Boomshakalaka)] = true;
        newlyUnlocked = true;
    }
    if (state.meta.lateHits >= kNoFlagsAllowedTarget &&
        !state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::NoFlagsAllowed)]) {
        state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::NoFlagsAllowed)] = true;
        newlyUnlocked = true;
    }
    if ((state.meta.defeatedBossMask & kTripleSportBossMask) == kTripleSportBossMask &&
        !state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::TripleSportChampion)]) {
        state.meta.unlockedAchievements[static_cast<size_t>(AchievementId::TripleSportChampion)] = true;
        newlyUnlocked = true;
    }
    if (newlyUnlocked) {
        state.metaDirty = true;
    }
    return newlyUnlocked;
}

inline int getLockerCategoryItemCount(LockerCategory cat) {
    switch (cat) {
        case LockerCategory::Captains: return static_cast<int>(ArchetypeId::Count);
        case LockerCategory::Stadiums: return static_cast<int>(StadiumId::Count);
        case LockerCategory::StartingRelics: return static_cast<int>(RelicId::Count);
        case LockerCategory::Achievements: return static_cast<int>(AchievementId::Count);
        default: return 1;
    }
}

inline void cycleLockerCategory(GameState& state, int delta) {
    const int count = static_cast<int>(LockerCategory::Count);
    int idx = (static_cast<int>(state.lockerCategory) + delta) % count;
    if (idx < 0) idx += count;
    state.lockerCategory = static_cast<LockerCategory>(idx);
    state.lockerCursor = 0;
}

inline void cycleLockerCursor(GameState& state, int delta) {
    const int count = getLockerCategoryItemCount(state.lockerCategory);
    if (count <= 0) return;
    int idx = (state.lockerCursor + delta) % count;
    if (idx < 0) idx += count;
    state.lockerCursor = idx;
}

inline bool activateLockerSelection(GameState& state) {
    const int itemCount = getLockerCategoryItemCount(state.lockerCategory);
    if (itemCount <= 0) return false;
    const int idx = std::clamp(state.lockerCursor, 0, itemCount - 1);

    if (state.lockerCategory == LockerCategory::Captains) {
        const auto capId = static_cast<ArchetypeId>(idx);
        const auto& spec = getArchetypeSpec(capId);
        if (isCaptainUnlocked(state.meta, capId)) {
            state.selectedArchetype = capId;
            return true;
        }
        if (state.meta.trophyTokens >= spec.unlockCost) {
            state.meta.trophyTokens -= spec.unlockCost;
            state.meta.unlockedCaptains[static_cast<size_t>(capId)] = true;
            state.selectedArchetype = capId;
            state.metaDirty = true;
            return true;
        }
        return false;
    }

    if (state.lockerCategory == LockerCategory::Stadiums) {
        const auto stadId = static_cast<StadiumId>(idx);
        const auto& spec = getStadiumSpec(stadId);
        if (isStadiumUnlocked(state.meta, stadId)) {
            state.meta.selectedStadium = stadId;
            state.metaDirty = true;
            return true;
        }
        if (state.meta.trophyTokens >= spec.unlockCost) {
            state.meta.trophyTokens -= spec.unlockCost;
            state.meta.unlockedStadiums[static_cast<size_t>(stadId)] = true;
            state.meta.selectedStadium = stadId;
            state.metaDirty = true;
            return true;
        }
        return false;
    }

    if (state.lockerCategory == LockerCategory::StartingRelics) {
        const auto relicId = static_cast<RelicId>(idx);
        const int cost = getStartingRelicCost(relicId);
        if (isStartingRelicUnlocked(state.meta, relicId)) {
            state.meta.equippedStartingRelic =
                (state.meta.equippedStartingRelic == idx) ? -1 : idx;
            state.metaDirty = true;
            return true;
        }
        if (state.meta.trophyTokens >= cost) {
            state.meta.trophyTokens -= cost;
            state.meta.unlockedStartingRelics[static_cast<size_t>(relicId)] = true;
            state.meta.equippedStartingRelic = idx;
            state.metaDirty = true;
            return true;
        }
        return false;
    }

    return false;
}

inline std::string serializeMetaProfile(const MetaProfile& meta) {
    std::ostringstream oss;
    oss << "version=1\n";
    oss << "trophy_tokens=" << meta.trophyTokens << "\n";
    oss << "total_tokens_earned=" << meta.totalTokensEarned << "\n";
    oss << "unlocked_captains=";
    for (bool b : meta.unlockedCaptains) oss << (b ? '1' : '0');
    oss << "\n";
    oss << "unlocked_stadiums=";
    for (bool b : meta.unlockedStadiums) oss << (b ? '1' : '0');
    oss << "\n";
    oss << "unlocked_relics=";
    for (bool b : meta.unlockedStartingRelics) oss << (b ? '1' : '0');
    oss << "\n";
    oss << "selected_stadium=" << static_cast<int>(meta.selectedStadium) << "\n";
    oss << "equipped_starting_relic=" << meta.equippedStartingRelic << "\n";
    oss << "on_fire_streaks=" << meta.onFireStreaks << "\n";
    oss << "late_hits=" << meta.lateHits << "\n";
    oss << "defeated_boss_mask=" << static_cast<int>(meta.defeatedBossMask) << "\n";
    oss << "unlocked_achievements=";
    for (bool b : meta.unlockedAchievements) oss << (b ? '1' : '0');
    oss << "\n";
    oss << "sfx_volume=" << std::clamp(meta.sfxVolume, 0, 100) << "\n";
    oss << "rumble_enabled=" << (meta.rumbleEnabled ? 1 : 0) << "\n";
    oss << "stick_deadzone_pct=" << static_cast<int>(std::round(std::clamp(meta.stickDeadzone, 0.10f, 0.40f) * 100.0f)) << "\n";
    oss << "hud_safe_zone_pct=" << std::clamp(meta.hudSafeZonePct, 0, 10) << "\n";
    oss << "tutorial_enabled=" << (meta.tutorialEnabled ? 1 : 0) << "\n";
    oss << "quarter_length_sec=" << std::clamp(meta.quarterLengthSeconds, 60, 120) << "\n";
    return oss.str();
}

inline bool deserializeMetaProfile(const std::string& data, MetaProfile& outMeta) {
    MetaProfile parsed{};
    bool sawAnyField = false;
    std::istringstream iss(data);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);
        sawAnyField = true;

        try {
            if (key == "trophy_tokens") {
                parsed.trophyTokens = std::max(0, std::stoi(val));
            } else if (key == "total_tokens_earned") {
                parsed.totalTokensEarned = std::max(0, std::stoi(val));
            } else if (key == "unlocked_captains") {
                for (size_t i = 0; i < parsed.unlockedCaptains.size() && i < val.size(); ++i) {
                    if (i < 4) {
                        parsed.unlockedCaptains[i] = true; // Base captains always unlocked
                    } else {
                        parsed.unlockedCaptains[i] = (val[i] == '1');
                    }
                }
            } else if (key == "unlocked_stadiums") {
                for (size_t i = 0; i < parsed.unlockedStadiums.size() && i < val.size(); ++i) {
                    if (i == 0) {
                        parsed.unlockedStadiums[i] = true; // Neon Turf always unlocked
                    } else {
                        parsed.unlockedStadiums[i] = (val[i] == '1');
                    }
                }
            } else if (key == "unlocked_relics") {
                for (size_t i = 0; i < parsed.unlockedStartingRelics.size() && i < val.size(); ++i) {
                    parsed.unlockedStartingRelics[i] = (val[i] == '1');
                }
            } else if (key == "selected_stadium") {
                const int s = std::clamp(std::stoi(val), 0, static_cast<int>(StadiumId::Count) - 1);
                parsed.selectedStadium = static_cast<StadiumId>(s);
            } else if (key == "equipped_starting_relic") {
                const int r = std::stoi(val);
                parsed.equippedStartingRelic = (r >= 0 && r < static_cast<int>(RelicId::Count)) ? r : -1;
            } else if (key == "on_fire_streaks") {
                parsed.onFireStreaks = std::max(0, std::stoi(val));
            } else if (key == "late_hits") {
                parsed.lateHits = std::max(0, std::stoi(val));
            } else if (key == "defeated_boss_mask") {
                parsed.defeatedBossMask = static_cast<uint8_t>(std::stoi(val) & kTripleSportBossMask);
            } else if (key == "unlocked_achievements") {
                for (size_t i = 0; i < parsed.unlockedAchievements.size() && i < val.size(); ++i) {
                    parsed.unlockedAchievements[i] = (val[i] == '1');
                }
            } else if (key == "sfx_volume") {
                parsed.sfxVolume = std::clamp(std::stoi(val), 0, 100);
            } else if (key == "rumble_enabled") {
                parsed.rumbleEnabled = (std::stoi(val) != 0);
            } else if (key == "stick_deadzone_pct") {
                const int pct = std::clamp(std::stoi(val), 10, 40);
                parsed.stickDeadzone = static_cast<float>(pct) / 100.0f;
            } else if (key == "hud_safe_zone_pct") {
                parsed.hudSafeZonePct = std::clamp(std::stoi(val), 0, 10);
            } else if (key == "tutorial_enabled") {
                parsed.tutorialEnabled = (std::stoi(val) != 0);
            } else if (key == "quarter_length_sec") {
                const int q = std::stoi(val);
                parsed.quarterLengthSeconds = (q >= 120) ? 120 : ((q >= 90) ? 90 : 60);
            }
        } catch (...) {
            // Ignore malformed numeric fields while keeping valid ones
        }
    }

    if (!sawAnyField) return false;
    if (!isStadiumUnlocked(parsed, parsed.selectedStadium)) {
        parsed.selectedStadium = StadiumId::NeonTurf;
    }
    if (parsed.equippedStartingRelic >= 0 &&
        !isStartingRelicUnlocked(parsed, static_cast<RelicId>(parsed.equippedStartingRelic))) {
        parsed.equippedStartingRelic = -1;
    }
    if (parsed.onFireStreaks >= kBoomshakalakaTarget) {
        parsed.unlockedAchievements[static_cast<size_t>(AchievementId::Boomshakalaka)] = true;
    }
    if (parsed.lateHits >= kNoFlagsAllowedTarget) {
        parsed.unlockedAchievements[static_cast<size_t>(AchievementId::NoFlagsAllowed)] = true;
    }
    if ((parsed.defeatedBossMask & kTripleSportBossMask) == kTripleSportBossMask) {
        parsed.unlockedAchievements[static_cast<size_t>(AchievementId::TripleSportChampion)] = true;
    }
    outMeta = parsed;
    return true;
}

inline bool saveMetaProfileToFile(const MetaProfile& meta, const std::string& filePath) {
    if (filePath.empty()) return false;
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) return false;
    out << serializeMetaProfile(meta);
    return out.good();
}

inline bool loadMetaProfileFromFile(const std::string& filePath, MetaProfile& outMeta) {
    if (filePath.empty()) return false;
    std::ifstream in(filePath);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    return deserializeMetaProfile(ss.str(), outMeta);
}

inline bool hasRelic(const GameState& state, RelicId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < state.ownedRelics.size() && state.ownedRelics[idx];
}

inline bool hasDuoRelic(const GameState& state, DuoRelicId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < state.ownedDuos.size() && state.ownedDuos[idx];
}

inline int countOwnedRelics(const GameState& state) {
    int c = 0;
    for (bool owned : state.ownedRelics) {
        if (owned) ++c;
    }
    return c;
}

inline int countOwnedDuos(const GameState& state) {
    int c = 0;
    for (bool owned : state.ownedDuos) {
        if (owned) ++c;
    }
    return c;
}

inline int findDuoPartner(const GameState& state, RelicId candidate) {
    for (const auto& duo : kDuoRelics) {
        if (hasDuoRelic(state, duo.id)) continue;
        if (duo.first == candidate && hasRelic(state, duo.second)) {
            return static_cast<int>(duo.id);
        }
        if (duo.second == candidate && hasRelic(state, duo.first)) {
            return static_cast<int>(duo.id);
        }
    }
    return -1;
}

inline void generateRelicChoices(GameState& state) {
    std::array<RelicId, static_cast<size_t>(RelicId::Count)> pool{};
    int poolCount = 0;
    for (size_t i = 0; i < static_cast<size_t>(RelicId::Count); ++i) {
        const auto id = static_cast<RelicId>(i);
        if (!hasRelic(state, id)) {
            pool[static_cast<size_t>(poolCount++)] = id;
        }
    }

    state.relicChoiceCount = 0;
    state.selectedRelicChoice = 0;
    if (poolCount == 0) return;

    const int offset = ((state.tournament.runSeed * 3 + state.tournament.currentRound * 5) % poolCount + poolCount) % poolCount;
    const int pickCount = std::min(3, poolCount);
    const int step = (poolCount > 4) ? 5 : 2;
    for (int i = 0; i < pickCount; ++i) {
        const int idx = (offset + i * step) % poolCount;
        // Avoid duplicates if poolCount and step=2 collide
        RelicId chosen = pool[static_cast<size_t>(idx)];
        bool dup = false;
        for (int j = 0; j < state.relicChoiceCount; ++j) {
            if (state.relicChoices[static_cast<size_t>(j)] == chosen) {
                dup = true;
                break;
            }
        }
        if (dup) {
            for (int k = 0; k < poolCount; ++k) {
                const RelicId alt = pool[static_cast<size_t>((idx + k) % poolCount)];
                bool altDup = false;
                for (int j = 0; j < state.relicChoiceCount; ++j) {
                    if (state.relicChoices[static_cast<size_t>(j)] == alt) {
                        altDup = true;
                        break;
                    }
                }
                if (!altDup) {
                    chosen = alt;
                    break;
                }
            }
        }
        state.relicChoices[static_cast<size_t>(state.relicChoiceCount++)] = chosen;
    }
}

inline void cycleRelicChoice(GameState& state, int delta) {
    if (state.relicChoiceCount <= 0) return;
    int idx = (state.selectedRelicChoice + delta) % state.relicChoiceCount;
    if (idx < 0) idx += state.relicChoiceCount;
    state.selectedRelicChoice = idx;
}

inline void grantRelic(GameState& state, RelicId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= state.ownedRelics.size()) return;
    state.ownedRelics[idx] = true;
    state.lastUnlockedDuo = -1;

    if (id == RelicId::ChainMover && state.playerOnOffense) {
        state.firstDownLineYards = std::min(
            state.firstDownLineYards,
            std::min(100.0f, state.lineOfScrimmageYards + 20.0f));
    }

    for (const auto& duo : kDuoRelics) {
        const auto dIdx = static_cast<size_t>(duo.id);
        if (!state.ownedDuos[dIdx] && hasRelic(state, duo.first) && hasRelic(state, duo.second)) {
            state.ownedDuos[dIdx] = true;
            state.lastUnlockedDuo = static_cast<int>(duo.id);
        }
    }
}

inline float getEffectiveFirstDownYards(const GameState& state) {
    if (state.playerOnOffense && hasRelic(state, RelicId::ChainMover)) {
        return 20.0f;
    }
    return kFirstDownYards;
}

inline bool isIceInVeinsClutchActive(const GameState& state) {
    if (!hasRelic(state, RelicId::IceInVeins)) return false;
    const bool tiedOrBehind = state.playerOnOffense
        ? (state.scoreOffense <= state.scoreDefense)
        : (state.scoreDefense <= state.scoreOffense);
    return tiedOrBehind || (state.quarter >= 4);
}

inline bool hasCurse(const GameState& state, CurseId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < state.ownedCurses.size() && state.ownedCurses[idx];
}

inline int countOwnedCurses(const GameState& state) {
    int c = 0;
    for (bool owned : state.ownedCurses) {
        if (owned) ++c;
    }
    return c;
}

inline void generateCurseChoices(GameState& state) {
    std::array<CurseId, static_cast<size_t>(CurseId::Count)> pool{};
    int poolCount = 0;
    for (size_t i = 0; i < static_cast<size_t>(CurseId::Count); ++i) {
        const auto id = static_cast<CurseId>(i);
        if (!hasCurse(state, id)) {
            pool[static_cast<size_t>(poolCount++)] = id;
        }
    }

    state.curseChoiceCount = 0;
    state.selectedCurseChoice = 0;
    if (poolCount == 0) return;

    const int offset = ((state.tournament.runSeed + state.tournament.currentRound * 2) % poolCount + poolCount) % poolCount;
    const int pickCount = std::min(2, poolCount);
    for (int i = 0; i < pickCount; ++i) {
        const int idx = (offset + i) % poolCount;
        state.curseChoices[static_cast<size_t>(state.curseChoiceCount++)] = pool[static_cast<size_t>(idx)];
    }
}

inline void cycleCurseChoice(GameState& state, int delta) {
    if (state.curseChoiceCount <= 0) return;
    int idx = (state.selectedCurseChoice + delta) % state.curseChoiceCount;
    if (idx < 0) idx += state.curseChoiceCount;
    state.selectedCurseChoice = idx;
}

inline void grantCurse(GameState& state, CurseId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= state.ownedCurses.size()) return;
    state.ownedCurses[idx] = true;
}

inline int getMatchTargetScore(const GameState& state) {
    return hasCurse(state, CurseId::SuddenDeath) ? 1 : kMatchTargetScore;
}

inline bool isHalftimeChaosActive(const GameState& state, HalftimeChaosId id) {
    return state.activeHalftimeChaos == id && state.halftimeChaosTimer > 0.0f;
}

inline void activateHalftimeChaos(GameState& state, HalftimeChaosId id, float duration = kHalftimeChaosDuration) {
    state.halftimeTriggered = true;
    state.activeHalftimeChaos = id;
    state.halftimeChaosTimer = (id == HalftimeChaosId::None) ? 0.0f : duration;
}

inline HalftimeChaosId rollHalftimeChaos(const GameState& state) {
    const int raw = state.tournament.runSeed + state.tournament.currentRound * 3 +
                    state.scoreOffense + state.scoreDefense;
    const int idx = ((raw % 3) + 3) % 3;
    return static_cast<HalftimeChaosId>(idx + 1);
}

inline void triggerHalftimeChaos(GameState& state) {
    activateHalftimeChaos(state, rollHalftimeChaos(state), kHalftimeChaosDuration);
    state.screenShakeTimer = 0.25f;
    state.phase = GamePhase::Halftime;
}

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

inline void showCallout(GameState& state, const char* msg, float duration = 1.1f) {
    state.calloutBanner = msg ? msg : "";
    state.calloutTimer = duration;
}

inline bool isNearSidelineWall(const PlayerEntity& p) {
    return (p.y <= kFieldTopY + kWallZoneMargin) || (p.y >= kFieldBottomY - kWallZoneMargin);
}

inline bool isCarrierPastScrimmageOrReceiver(const GameState& state) {
    if (state.ball.inFlight || state.ball.carrierIndex < 0) return false;
    if (state.ball.carrierIndex > 0) return true;
    return state.offense[0].x >= yardToX(state.lineOfScrimmageYards);
}

inline void resetStreetMoveState(GameState& state) {
    state.spinTimer = 0.0f;
    state.wallJukeTimer = 0.0f;
    state.wallJukeDirX = 0.75f;
    state.wallJukeDirY = 0.0f;
    state.hurdleTimer = 0.0f;
    state.hurdleBonusAwarded = false;
    state.stiffArmTimer = 0.0f;
    state.diveTimer = 0.0f;
    state.diveRecoveryTimer = 0.0f;
    state.diveDirX = 1.0f;
    state.diveDirY = 0.0f;
    state.moveCooldown = 0.0f;
    state.wallRunActive = false;
    state.divingCatchActive = false;
    for (auto& off : state.offense) off.z = 0.0f;
    for (auto& def : state.defense) def.z = 0.0f;
}

inline void setupPreSnapFormation(GameState& state) {
    state.phase = GamePhase::PreSnap;
    state.playElapsed = 0.0f;
    state.controlledOffenseIndex = 0;
    state.explosiveTackleUsedThisPlay = false;
    state.explosiveTackleCountThisPlay = 0;
    state.greasedSlipsUsedThisPlay = 0;
    state.phantomSurgeTimer = 0.0f;
    state.warpInfernoTimer = 0.0f;
    state.lateHitsThisPlay = 0;
    state.playOverTotalElapsed = 0.0f;
    state.audibleCalledThisPlay = false;
    state.defJumpTimer = 0.0f;
    state.defJumpCooldown = 0.0f;
    state.lastPlayWasInterception = false;
    resetStreetMoveState(state);
    const float losX = yardToX(state.lineOfScrimmageYards);
    const float midY = (kFieldTopY + kFieldBottomY) * 0.5f;

    // 5v5 Offense: 0 = Captain/QB, 1 = WR1 (top), 2 = WR2 (bottom), 3 = TE/Slot, 4 = RB
    if (state.selectedOffensePlay == OffensePlayId::QbSweep ||
        state.selectedOffensePlay == OffensePlayId::ScreenPass) {
        // SHOTGUN formation: deeper QB, RB offset in flat
        state.offense[0] = PlayerEntity{clampFieldX(losX - 62.0f), midY + 12.0f, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0, 0.0f};
        state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 145.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1, 0.0f};
        state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 130.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2, 0.0f};
        state.offense[3] = PlayerEntity{clampFieldX(losX - 18.0f), midY + 52.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 3, 0.0f};
        state.offense[4] = PlayerEntity{clampFieldX(losX - 48.0f), midY + 86.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 4, 0.0f};
    } else if (state.selectedOffensePlay == OffensePlayId::HailMary ||
               state.selectedOffensePlay == OffensePlayId::JetSweep ||
               state.selectedOffensePlay == OffensePlayId::CornerPost) {
        // TRIPS formation: WR1, WR2/Slot, TE stacked to overload top/seam
        state.offense[0] = PlayerEntity{clampFieldX(losX - 50.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0, 0.0f};
        state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 148.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1, 0.0f};
        state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 138.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2, 0.0f};
        state.offense[3] = PlayerEntity{clampFieldX(losX - 18.0f), midY - 82.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 3, 0.0f};
        state.offense[4] = PlayerEntity{clampFieldX(losX - 30.0f), midY - 38.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 4, 0.0f};
    } else if (state.selectedOffensePlay == OffensePlayId::GoalLineDive) {
        // GOAL-LINE tight power bunch
        state.offense[0] = PlayerEntity{clampFieldX(losX - 34.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0, 0.0f};
        state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 92.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1, 0.0f};
        state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 92.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2, 0.0f};
        state.offense[3] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 38.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 3, 0.0f};
        state.offense[4] = PlayerEntity{clampFieldX(losX - 54.0f), midY + 26.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 4, 0.0f};
    } else if (state.selectedOffensePlay == OffensePlayId::SlantBlitz) {
        state.offense[0] = PlayerEntity{clampFieldX(losX - 42.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0, 0.0f};
        state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 125.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1, 0.0f};
        state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 125.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2, 0.0f};
        state.offense[3] = PlayerEntity{clampFieldX(losX - 16.0f), midY - 56.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 3, 0.0f};
        state.offense[4] = PlayerEntity{clampFieldX(losX - 30.0f), midY + 56.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 4, 0.0f};
    } else {
        state.offense[0] = PlayerEntity{clampFieldX(losX - 48.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, true, true, 0, 0.0f};
        state.offense[1] = PlayerEntity{clampFieldX(losX - 14.0f), midY - 140.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 1, 0.0f};
        state.offense[2] = PlayerEntity{clampFieldX(losX - 14.0f), midY + 140.0f, 0.0f, 0.0f, 15.0f, 0.0f, true, false, 2, 0.0f};
        state.offense[3] = PlayerEntity{clampFieldX(losX - 18.0f), midY - 68.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 3, 0.0f};
        state.offense[4] = PlayerEntity{clampFieldX(losX - 32.0f), midY + 68.0f, 0.0f, 0.0f, 16.0f, 0.0f, true, false, 4, 0.0f};
    }

    // 5v5 Defense: 0 = Rush LB, 1 = CB1, 2 = CB2, 3 = Free Safety, 4 = Strong LB
    const bool isVersusMode = (state.localPlayMode == LocalPlayMode::CouchVersus && state.localPlayerCount >= 2);
    const DefensePlayId activeDefPlay = (state.playerOnOffense && !isVersusMode) ? DefensePlayId::ManBlitz : state.selectedDefensePlay;
    if (activeDefPlay == DefensePlayId::Cover2Zone) {
        state.defense[0] = PlayerEntity{clampFieldX(losX + 46.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 0, 0.0f};
        state.defense[1] = PlayerEntity{clampFieldX(losX + 78.0f), midY - 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 1, 0.0f};
        state.defense[2] = PlayerEntity{clampFieldX(losX + 78.0f), midY + 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 2, 0.0f};
        state.defense[3] = PlayerEntity{clampFieldX(losX + 148.0f), midY - 72.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 3, 0.0f};
        state.defense[4] = PlayerEntity{clampFieldX(losX + 148.0f), midY + 72.0f, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 4, 0.0f};
    } else if (activeDefPlay == DefensePlayId::AllOutRush) {
        state.defense[0] = PlayerEntity{clampFieldX(losX + 34.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 0, 0.0f};
        state.defense[1] = PlayerEntity{clampFieldX(losX + 54.0f), midY - 120.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 1, 0.0f};
        state.defense[2] = PlayerEntity{clampFieldX(losX + 54.0f), midY + 120.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 2, 0.0f};
        state.defense[3] = PlayerEntity{clampFieldX(losX + 42.0f), midY - 52.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 3, 0.0f};
        state.defense[4] = PlayerEntity{clampFieldX(losX + 42.0f), midY + 52.0f, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 4, 0.0f};
    } else if (activeDefPlay == DefensePlayId::SpyContain) {
        state.defense[0] = PlayerEntity{clampFieldX(losX + 44.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 0, 0.0f};
        state.defense[1] = PlayerEntity{clampFieldX(losX + 70.0f), midY - 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 1, 0.0f};
        state.defense[2] = PlayerEntity{clampFieldX(losX + 70.0f), midY + 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 2, 0.0f};
        state.defense[3] = PlayerEntity{clampFieldX(losX + 120.0f), midY, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 3, 0.0f};
        state.defense[4] = PlayerEntity{clampFieldX(losX + 54.0f), midY + 84.0f, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 4, 0.0f};
    } else {
        state.defense[0] = PlayerEntity{clampFieldX(losX + 42.0f), midY, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 0, 0.0f};
        state.defense[1] = PlayerEntity{clampFieldX(losX + 68.0f), midY - 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 1, 0.0f};
        state.defense[2] = PlayerEntity{clampFieldX(losX + 68.0f), midY + 135.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 2, 0.0f};
        state.defense[3] = PlayerEntity{clampFieldX(losX + 125.0f), midY - 58.0f, 0.0f, 0.0f, 16.0f, 0.0f, false, false, 3, 0.0f};
        state.defense[4] = PlayerEntity{clampFieldX(losX + 58.0f), midY + 68.0f, 0.0f, 0.0f, 17.0f, 0.0f, false, false, 4, 0.0f};
    }
    state.controlledDefenseIndex = 0;
    state.aiSelectedOffensePlay = static_cast<OffensePlayId>((state.down + state.quarter) % static_cast<int>(OffensePlayId::Count));
    state.aiThrowTimer = 1.25f;

    state.ball.carrierIndex = 0;
    state.ball.targetReceiver = -1;
    state.ball.inFlight = false;
    state.ball.flightTimer = 0.0f;
    state.ball.x = state.offense[0].x;
    state.ball.y = state.offense[0].y;
    state.ball.vx = 0.0f;
    state.ball.vy = 0.0f;
    state.ball.z = 0.0f;
    state.ball.vz = 0.0f;
    state.ball.isBulletPass = false;
    state.camFocusX = std::clamp(state.ball.x + 80.0f, 320.0f, 960.0f);
    state.camFocusY = 360.0f;
    state.camZoom = 1.12f;
    state.hitStopTimer = 0.0f;
    state.impactVfxTimer = 0.0f;
}

inline void startNewDrive(GameState& state, float startYards = 20.0f) {
    state.down = 1;
    state.lineOfScrimmageYards = std::clamp(startYards, 5.0f, 95.0f);
    state.firstDownLineYards = std::min(100.0f, state.lineOfScrimmageYards + getEffectiveFirstDownYards(state));
    state.turboMeter = 100.0f;
    setupPreSnapFormation(state);
}

inline void selectArchetype(GameState& state, ArchetypeId id) {
    if (isCaptainUnlocked(state.meta, id)) {
        state.selectedArchetype = id;
    }
}

inline void cycleArchetype(GameState& state, int delta) {
    const int count = static_cast<int>(ArchetypeId::Count);
    const int step = (delta >= 0) ? 1 : -1;
    int idx = static_cast<int>(state.selectedArchetype);
    for (int i = 0; i < count; ++i) {
        idx = (idx + step) % count;
        if (idx < 0) idx += count;
        const auto cand = static_cast<ArchetypeId>(idx);
        if (isCaptainUnlocked(state.meta, cand)) {
            state.selectedArchetype = cand;
            return;
        }
    }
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
    state.quarter = 1;
    state.quarterClockSeconds = static_cast<float>(state.meta.quarterLengthSeconds);
    state.playerOnOffense = true;
    state.lastOffensePlay = OffensePlayId::Count;
    state.offensePlayRepeatCount = 0;
    state.signatureCooldown = 0.0f;
    state.signatureActiveTimer = 0.0f;
    state.gamebreakerMeter = 0.0f;
    state.gamebreakerTimer = 0.0f;
    state.gamebreakerShieldUsed = false;
    state.lastOutcome = PlayOutcome::None;
    state.halftimeTriggered = false;
    state.activeHalftimeChaos = HalftimeChaosId::None;
    state.halftimeChaosTimer = 0.0f;
    state.onFireCombo = 0;
    state.onFireActive = false;
    state.lateHitFlashTimer = 0.0f;
    state.calloutBanner.clear();
    state.calloutTimer = 0.0f;
    startNewDrive(state, 20.0f);
}

inline void advanceTournamentAfterWin(GameState& state) {
    auto& t = state.tournament;
    if (t.eliminated || t.champion) return;

    t.wins += 1;
    t.scoutingBossPreview = false;
    state.cursePactOfferedThisRound = false;

    int tokenReward = 10;
    if (t.currentRound == kTotalRounds - 1) {
        tokenReward += 25;
    }
    state.meta.trophyTokens += tokenReward;
    state.meta.totalTokensEarned += tokenReward;
    state.lastTokensAwarded = tokenReward;
    state.metaDirty = true;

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
    recordFootballTournamentWin(state.achievementStore);
    const int bossBit = t.bossTeamId - kFirstBossTeam;
    if (bossBit >= 0 && bossBit < kBossTeamCount) {
        state.meta.defeatedBossMask |= static_cast<uint8_t>(1u << bossBit);
        evaluateAchievements(state);
    }
}

inline void recordTournamentLoss(GameState& state) {
    state.tournament.losses += 1;
    state.tournament.eliminated = true;
    constexpr int consolationTokens = 3;
    state.meta.trophyTokens += consolationTokens;
    state.meta.totalTokensEarned += consolationTokens;
    state.lastTokensAwarded = consolationTokens;
    state.metaDirty = true;
}

inline void confirmDraftAndStart(GameState& state, int seed = 0) {
    if (!isCaptainUnlocked(state.meta, state.selectedArchetype)) {
        state.selectedArchetype = ArchetypeId::Speedster;
    }
    initTournament(state, seed);
    state.scoreOffense = 0;
    state.scoreDefense = 0;
    state.quarter = 1;
    state.quarterClockSeconds = static_cast<float>(state.meta.quarterLengthSeconds);
    state.playerOnOffense = true;
    state.lastOffensePlay = OffensePlayId::Count;
    state.offensePlayRepeatCount = 0;
    state.signatureCooldown = 0.0f;
    state.signatureActiveTimer = 0.0f;
    state.gamebreakerMeter = 0.0f;
    state.gamebreakerTimer = 0.0f;
    state.gamebreakerShieldUsed = false;
    state.lastOutcome = PlayOutcome::None;
    state.ownedRelics.fill(false);
    state.ownedDuos.fill(false);
    state.relicChoiceCount = 0;
    state.selectedRelicChoice = 0;
    state.lastUnlockedDuo = -1;
    state.explosiveTackleUsedThisPlay = false;
    state.explosiveTackleCountThisPlay = 0;
    state.greasedSlipsUsedThisPlay = 0;
    state.phantomSurgeTimer = 0.0f;
    state.warpInfernoTimer = 0.0f;
    state.halftimeTriggered = false;
    state.activeHalftimeChaos = HalftimeChaosId::None;
    state.halftimeChaosTimer = 0.0f;
    state.ownedCurses.fill(false);
    state.curseChoiceCount = 0;
    state.selectedCurseChoice = 0;
    state.cursePactOfferedThisRound = false;
    state.lastTokensAwarded = 0;
    state.onFireCombo = 0;
    state.onFireActive = false;
    state.lateHitFlashTimer = 0.0f;
    state.calloutBanner.clear();
    state.calloutTimer = 0.0f;
    resetStreetMoveState(state);

    if (state.meta.equippedStartingRelic >= 0 &&
        state.meta.equippedStartingRelic < static_cast<int>(RelicId::Count)) {
        const auto startRelic = static_cast<RelicId>(state.meta.equippedStartingRelic);
        if (isStartingRelicUnlocked(state.meta, startRelic)) {
            grantRelic(state, startRelic);
        }
    }

    state.phase = GamePhase::Bracket;
}

inline void applyShockwaveToRoster(std::array<PlayerEntity, kPlayersPerSide>& roster,
                                   float originX, float originY, float radius,
                                   float pushDist, float stunSec, int excludeIdx = -1) {
    for (int i = 0; i < static_cast<int>(roster.size()); ++i) {
        if (i == excludeIdx) continue;
        auto& p = roster[static_cast<size_t>(i)];
        const float dx = p.x - originX;
        const float dy = p.y - originY;
        const float dist = std::hypot(dx, dy);
        if (dist < radius && dist > 0.001f) {
            p.x = clampFieldX(p.x + (dx / dist) * pushDist);
            p.y = clampFieldY(p.y + (dy / dist) * pushDist);
            p.stunTimer = std::max(p.stunTimer, stunSec);
        }
    }
}

inline void triggerShockwaveBlast(GameState& state, float originX, float originY, float radius, float pushDist, float stunSec) {
    applyShockwaveToRoster(state.defense, originX, originY, radius, pushDist, stunSec);
}

inline void triggerOffenseShockwaveBlast(GameState& state, float originX, float originY,
                                         float radius, float pushDist, float stunSec,
                                         int excludeIdx = -1) {
    applyShockwaveToRoster(state.offense, originX, originY, radius, pushDist, stunSec, excludeIdx);
}

inline float computePassGravity(const GameState& state, bool isBullet) {
    float baseGravity = isHalftimeChaosActive(state, HalftimeChaosId::LowGravity) ? 340.0f : 560.0f;
    if (state.playerOnOffense && hasRelic(state, RelicId::RocketArm)) {
        baseGravity *= 0.80f;
    }
    return isBullet ? (baseGravity * 0.50f) : baseGravity;
}

inline bool activateGamebreaker(GameState& state) {
    if (state.phase != GamePhase::LivePlay || state.gamebreakerMeter < 100.0f || state.gamebreakerTimer > 0.0f) {
        return false;
    }
    state.gamebreakerMeter = 0.0f;
    state.gamebreakerTimer = hasRelic(state, RelicId::IceInVeins) ? 10.0f : 8.0f;
    state.gamebreakerShieldUsed = false;
    state.turboMeter = 100.0f;
    state.screenShakeTimer = 0.25f;
    showCallout(state, "GAMEBREAKER! 2X PTS!", 1.8f);
    emitSfx(state, SfxId::GamebreakerChime);
    emitSfx(state, SfxId::CrowdCheer);
    emitRumble(state, 0xD000, 0xFFFF, 280);
    return true;
}

inline bool triggerLateralPitch(GameState& state) {
    if (state.phase != GamePhase::LivePlay || state.ball.inFlight || state.ball.carrierIndex < 0) {
        return false;
    }
    const auto& carrier = state.offense[state.ball.carrierIndex];
    int bestMate = -1;
    float bestDist = 1e9f;
    for (int i = 0; i < kPlayersPerSide; ++i) {
        if (i == state.ball.carrierIndex) continue;
        if (state.offense[i].x <= carrier.x + 12.0f) {
            const float d = std::hypot(state.offense[i].x - carrier.x, state.offense[i].y - carrier.y);
            if (d < bestDist) {
                bestDist = d;
                bestMate = i;
            }
        }
    }
    if (bestMate < 0) return false;
    const auto& target = state.offense[bestMate];
    const float dx = target.x - carrier.x;
    const float dy = target.y - carrier.y;
    const float dist = std::max(1.0f, std::hypot(dx, dy));
    state.ball.inFlight = true;
    state.ball.carrierIndex = -1;
    state.ball.targetReceiver = bestMate;
    state.ball.flightTimer = 0.0f;
    state.ball.maxFlightTime = std::clamp(dist / 520.0f + 0.30f, 0.35f, 0.90f);
    state.ball.vx = (dx / dist) * 520.0f;
    state.ball.vy = (dy / dist) * 520.0f;
    showCallout(state, "LATERAL PITCH!", 1.1f);
    emitSfx(state, SfxId::LateralPitch);
    return true;
}

inline bool activateSignature(GameState& state) {
    if (state.phase != GamePhase::LivePlay || state.signatureCooldown > 0.0f) {
        return false;
    }
    const auto& spec = getArchetypeSpec(state.selectedArchetype);
    state.signatureActiveTimer = spec.signatureDuration;
    state.signatureCooldown = spec.signatureCooldown;
    state.screenShakeTimer = 0.18f;

    // Enforcer / IronLegend Shockwave Hit (or any captain with Explosive Tackles): knocks back nearby defenders
    if (state.selectedArchetype == ArchetypeId::Enforcer ||
        state.selectedArchetype == ArchetypeId::IronLegend ||
        hasRelic(state, RelicId::ExplosiveTackles)) {
        const auto& captain = state.offense[state.controlledOffenseIndex];
        float shockRadius = spec.tackleRadius * 2.6f;
        if (hasRelic(state, RelicId::ExplosiveTackles)) {
            shockRadius *= 1.5f;
        }
        if (hasDuoRelic(state, DuoRelicId::ShockwaveBlitz)) {
            shockRadius = std::max(shockRadius, 190.0f);
        }
        const float push = 95.0f * spec.tackleForce;
        triggerShockwaveBlast(state, captain.x, captain.y, shockRadius, push, 1.25f);
        emitSfx(state, SfxId::Hit);
        emitRumble(state, 0xFFFF, 0xC000, 260);
    }
    // Speedster / BlitzViper: instant turbo refill boost
    if (state.selectedArchetype == ArchetypeId::Speedster ||
        state.selectedArchetype == ArchetypeId::BlitzViper) {
        state.turboMeter = std::min(100.0f, state.turboMeter + 45.0f);
    }
    return true;
}

inline bool throwPassToReceiver(GameState& state, int receiverIndex, bool isBullet = false) {
    if (state.phase != GamePhase::LivePlay || state.ball.inFlight || state.ball.carrierIndex != 0) {
        return false;
    }
    if (receiverIndex < 1 || receiverIndex >= static_cast<int>(state.offense.size())) {
        return false;
    }

    const auto& spec = getArchetypeSpec(state.selectedArchetype);
    const auto& qb = state.offense[0];
    const auto& wr = state.offense[receiverIndex];

    // Teleport Pass relic: instant warp completion to target receiver
    state.ball.launchX = qb.x;
    state.ball.isBulletPass = isBullet;
    if (hasRelic(state, RelicId::TeleportPass)) {
        state.ball.inFlight = false;
        state.ball.carrierIndex = receiverIndex;
        state.ball.targetReceiver = receiverIndex;
        state.controlledOffenseIndex = receiverIndex;
        state.ball.x = wr.x;
        state.ball.y = wr.y;
        state.ball.vx = 0.0f;
        state.ball.vy = 0.0f;
        state.ball.z = 0.0f;
        state.ball.vz = 0.0f;
        state.screenShakeTimer = 0.14f;
        if (hasDuoRelic(state, DuoRelicId::WarpInferno)) {
            state.warpInfernoTimer = 2.2f;
            state.turboMeter = 100.0f;
        }
        if ((wr.x - state.ball.launchX) >= 35.0f * kPixelsPerYard) {
            showCallout(state, "FROM DOWNTOWN!", 1.3f);
        }
        emitSfx(state, SfxId::PassThrow);
        emitSfx(state, SfxId::Catch);
        return true;
    }

    float passSpeed = spec.passSpeed * getStadiumSpec(state.meta.selectedStadium).passSpeedMult;
    if (isBullet) {
        passSpeed *= 1.38f;
    }
    if (state.playerOnOffense && hasRelic(state, RelicId::RocketArm)) {
        passSpeed *= 1.35f;
    }
    if (state.playerOnOffense && hasDuoRelic(state, DuoRelicId::CryoCannon)) {
        passSpeed *= 1.15f;
    }
    if (state.playerOnOffense && hasRelic(state, RelicId::FourthDownAssassin) && state.down == kMaxDowns) {
        passSpeed *= 1.25f;
    }
    if ((state.selectedArchetype == ArchetypeId::Sharpshooter ||
         state.selectedArchetype == ArchetypeId::IronLegend) &&
        state.signatureActiveTimer > 0.0f) {
        passSpeed *= 1.35f;
    }
    if (hasCurse(state, CurseId::BloodPact)) {
        passSpeed *= 1.30f;
    }
    if (isHalftimeChaosActive(state, HalftimeChaosId::LowGravity)) {
        passSpeed *= 0.82f;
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
    const float maxFlight = isHalftimeChaosActive(state, HalftimeChaosId::LowGravity)
        ? std::clamp(dist / passSpeed + 0.85f, 0.8f, 3.0f)
        : std::clamp(dist / passSpeed + 0.35f, 0.5f, 2.0f);
    state.ball.maxFlightTime = maxFlight;
    state.ball.x = qb.x;
    state.ball.y = qb.y;
    state.ball.vx = (dx / dist) * passSpeed;
    state.ball.vy = (dy / dist) * passSpeed;
    const float gravity = computePassGravity(state, isBullet);
    const float estFlight = dist / passSpeed;
    state.ball.z = 16.0f;
    state.ball.vz = isBullet
        ? std::clamp(0.5f * gravity * estFlight * 1.05f, 40.0f, 130.0f)
        : std::clamp(0.5f * gravity * estFlight, 145.0f, 360.0f);
    emitSfx(state, SfxId::PassThrow);
    return true;
}

inline void recordOnFirePlaySuccess(GameState& state) {
    state.onFireCombo += 1;
    if (!state.onFireActive && state.onFireCombo >= 2) {
        state.onFireActive = true;
        state.meta.onFireStreaks += 1;
        state.metaDirty = true;
        if (state.calloutTimer <= 0.0f) {
            showCallout(state, "HE'S ON FIRE!", 1.4f);
        }
        evaluateAchievements(state);
        recordFootballOnFireStreak(state.achievementStore);
    }
}

inline void resetOnFireStreak(GameState& state) {
    state.onFireCombo = 0;
    state.onFireActive = false;
}

inline bool spendStreetTurbo(GameState& state, float cost) {
    const bool onFire = hasRelic(state, RelicId::PermanentOnFire);
    const bool noTurboRegen = hasCurse(state, CurseId::GlassCannon);
    if (onFire && !noTurboRegen) {
        state.turboMeter = 100.0f;
        return true;
    }
    if (state.turboMeter < cost) {
        return false;
    }
    state.turboMeter = std::max(0.0f, state.turboMeter - cost);
    return true;
}

inline bool shouldTackleForceFumble(const GameState& state, const TeamSpec& opp, float tackleDist) {
    if (state.diveRecoveryTimer > 0.0f) {
        return true;
    }
    if (hasRelic(state, RelicId::MagneticBall)) {
        return false;
    }
    if (state.turboMeter <= 8.0f) {
        return true;
    }
    if ((opp.tendency == TeamTendency::BallHawk || opp.isBoss) &&
        tackleDist <= opp.tackleRadius * 0.52f) {
        return true;
    }
    return false;
}

inline bool triggerWallJukeOrSpin(GameState& state) {
    if (state.phase != GamePhase::LivePlay || !isCarrierPastScrimmageOrReceiver(state) ||
        state.moveCooldown > 0.0f) {
        return false;
    }
    auto& ctrl = state.offense[state.controlledOffenseIndex];
    if (isNearSidelineWall(ctrl)) {
        if (!spendStreetTurbo(state, 14.0f)) return false;
        const float midY = (kFieldTopY + kFieldBottomY) * 0.5f;
        state.wallJukeTimer = 0.34f;
        state.moveCooldown = 0.42f;
        state.wallJukeDirX = 0.78f;
        state.wallJukeDirY = (ctrl.y < midY) ? 0.85f : -0.85f;
        const float norm = std::hypot(state.wallJukeDirX, state.wallJukeDirY);
        state.wallJukeDirX /= norm;
        state.wallJukeDirY /= norm;
        triggerShockwaveBlast(state, ctrl.x, ctrl.y, 64.0f, 48.0f, 0.55f);
        state.screenShakeTimer = 0.10f;
        showCallout(state, "WALL-JUKE!");
        return true;
    }
    if (!spendStreetTurbo(state, 12.0f)) return false;
    state.spinTimer = 0.34f;
    state.moveCooldown = 0.42f;
    const float spinStun = hasRelic(state, RelicId::Blitzkrieg) ? 1.00f : 0.50f;
    triggerShockwaveBlast(state, ctrl.x, ctrl.y, 50.0f, 40.0f, spinStun);
    if (hasRelic(state, RelicId::Blitzkrieg)) {
        addGamebreakerMeter(state, 8.0f);
    }
    showCallout(state, "SPIN MOVE!");
    return true;
}

inline bool triggerHurdle(GameState& state) {
    if (state.phase != GamePhase::LivePlay || !isCarrierPastScrimmageOrReceiver(state) ||
        state.moveCooldown > 0.0f) {
        return false;
    }
    if (!spendStreetTurbo(state, 14.0f)) return false;
    state.hurdleTimer = 0.42f;
    state.hurdleBonusAwarded = false;
    state.moveCooldown = 0.52f;
    showCallout(state, "HURDLE!");
    return true;
}

inline bool triggerStiffArm(GameState& state) {
    if (state.phase != GamePhase::LivePlay || !isCarrierPastScrimmageOrReceiver(state) ||
        state.moveCooldown > 0.0f) {
        return false;
    }
    if (!spendStreetTurbo(state, 12.0f)) return false;
    const auto& spec = getArchetypeSpec(state.selectedArchetype);
    const auto& ctrl = state.offense[state.controlledOffenseIndex];
    state.stiffArmTimer = 0.36f;
    state.moveCooldown = 0.48f;

    bool shovedAny = false;
    const float greaseMult = hasRelic(state, RelicId::GreasedPig) ? 1.20f : 1.0f;
    const float push = 72.0f * (0.80f + 0.35f * spec.tackleForce) * greaseMult;
    const float stiffStun = hasRelic(state, RelicId::Blitzkrieg) ? 1.40f : 0.90f;
    for (auto& def : state.defense) {
        const float dx = def.x - ctrl.x;
        const float dy = def.y - ctrl.y;
        const float dist = std::hypot(dx, dy);
        if (dist <= 60.0f && dist > 0.001f) {
            def.x = clampFieldX(def.x + (dx / dist) * push);
            def.y = clampFieldY(def.y + (dy / dist) * push);
            def.stunTimer = std::max(def.stunTimer, stiffStun);
            shovedAny = true;
        }
    }
    if (shovedAny) {
        state.turboMeter = std::min(100.0f, state.turboMeter + 6.0f);
        if (hasRelic(state, RelicId::Blitzkrieg)) {
            addGamebreakerMeter(state, 8.0f);
        }
        state.screenShakeTimer = 0.10f;
    }
    showCallout(state, "STIFF-ARM!");
    return true;
}

inline bool triggerDiveOrDivingCatch(GameState& state, const InputState& input) {
    if (state.phase != GamePhase::LivePlay || state.moveCooldown > 0.0f) {
        return false;
    }
    if (state.ball.inFlight) {
        int diveIdx = state.ball.targetReceiver;
        if (diveIdx < 1 || diveIdx >= kPlayersPerSide) {
            float bestDist = 1e9f;
            for (int i = 1; i < kPlayersPerSide; ++i) {
                const float d = std::hypot(state.ball.x - state.offense[i].x,
                                           state.ball.y - state.offense[i].y);
                if (d < bestDist) {
                    bestDist = d;
                    diveIdx = i;
                }
            }
        }
        if (diveIdx < 1 || diveIdx >= kPlayersPerSide) return false;
        if (!spendStreetTurbo(state, 10.0f)) return false;

        state.controlledOffenseIndex = diveIdx;
        state.divingCatchActive = true;
        state.diveTimer = 0.32f;
        state.moveCooldown = 0.45f;
        const auto& wr = state.offense[diveIdx];
        const float dx = state.ball.x - wr.x;
        const float dy = state.ball.y - wr.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 1.0f) {
            state.diveDirX = dx / dist;
            state.diveDirY = dy / dist;
        } else {
            state.diveDirX = 1.0f;
            state.diveDirY = 0.0f;
        }
        showCallout(state, "DIVING CATCH!");
        return true;
    }

    if (!isCarrierPastScrimmageOrReceiver(state)) {
        return false;
    }
    if (!spendStreetTurbo(state, 10.0f)) return false;
    state.divingCatchActive = false;
    state.diveTimer = 0.30f;
    state.moveCooldown = 0.55f;
    const float mlen = std::hypot(input.moveX, input.moveY);
    if (mlen > 0.1f) {
        state.diveDirX = input.moveX / mlen;
        state.diveDirY = input.moveY / mlen;
    } else {
        state.diveDirX = 1.0f;
        state.diveDirY = 0.0f;
    }
    showCallout(state, "DIVE!");
    return true;
}

inline void startBlitzPatAttempt(GameState& state) {
    if (state.phase != GamePhase::PlayOver || state.lastOutcome != PlayOutcome::Touchdown || !state.patChoiceAvailable) {
        return;
    }
    if (state.patForOffense) {
        state.scoreOffense = std::max(0, state.scoreOffense - 1);
    } else {
        state.scoreDefense = std::max(0, state.scoreDefense - 1);
    }
    state.patChoiceAvailable = false;
    state.patAttemptActive = true;
    state.playerOnOffense = state.patForOffense;
    state.down = 1;
    state.lineOfScrimmageYards = 95.0f;
    state.firstDownLineYards = 100.0f;
    state.turboMeter = 100.0f;
    setupPreSnapFormation(state);
    showCallout(state, "2-PT BLITZ! 5YD LINE", 1.5f);
    emitSfx(state, SfxId::MenuConfirm);
}

inline void finishPlay(GameState& state, PlayOutcome outcome, float spotYards) {
    state.lastOutcome = outcome;
    state.phase = GamePhase::PlayOver;
    state.playOverTimer = 1.45f;
    state.playOverTotalElapsed = 0.0f;
    state.lateHitsThisPlay = 0;
    state.ball.inFlight = false;
    state.ball.z = 0.0f;
    state.ball.vz = 0.0f;
    state.lateHitFlashTimer = 0.0f;
    state.patChoiceAvailable = false;
    resetStreetMoveState(state);

    if (state.patAttemptActive) {
        state.patAttemptActive = false;
        if (outcome == PlayOutcome::Touchdown) {
            if (state.patForOffense) {
                state.scoreOffense += 2;
                addGamebreakerMeter(state, 15.0f);
                showCallout(state, "2-PT CONVERSION! +2", 1.5f);
            } else {
                state.scoreDefense += 2;
                showCallout(state, "CPU 2-PT GOOD! +2", 1.5f);
            }
            state.screenShakeTimer = 0.30f;
            state.hitStopTimer = 0.06f;
            emitSfx(state, SfxId::TouchdownHorn);
            emitSfx(state, SfxId::CrowdCheer);
        } else {
            state.lastOutcome = PlayOutcome::TurnoverOnDowns;
            showCallout(state, "2-PT STOPPED!", 1.4f);
            emitSfx(state, SfxId::FourthDownStinger);
            emitSfx(state, SfxId::Whistle);
        }
        return;
    }

    if (outcome == PlayOutcome::Touchdown) {
        int pts = 7;
        if (hasRelic(state, RelicId::GiantGoalposts)) {
            pts += 2;
        }
        if (hasDuoRelic(state, DuoRelicId::PinballFortress)) {
            pts += 1;
        }
        if (state.playerOnOffense && hasRelic(state, RelicId::FourthDownAssassin) && state.down == kMaxDowns) {
            pts += 2;
            addGamebreakerMeter(state, 15.0f);
        }
        if (state.playerOnOffense && hasDuoRelic(state, DuoRelicId::ClutchReaper) && state.down >= 3) {
            pts += 2;
        }
        if (hasCurse(state, CurseId::BloodPact)) {
            pts += 3;
        }
        if (hasCurse(state, CurseId::GlassCannon)) {
            pts *= 2;
        }
        if (isHalftimeChaosActive(state, HalftimeChaosId::GoldenBall)) {
            pts *= 2;
        }
        if (state.gamebreakerTimer > 0.0f && state.playerOnOffense) {
            pts *= 2;
        }
        if (state.playerOnOffense) {
            addGamebreakerMeter(state, 25.0f);
            state.scoreOffense += pts;
            recordOnFirePlaySuccess(state);
            recordFootballTouchdown(state.achievementStore);
            showCallout(state, "TOUCHDOWN!", 1.4f);
        } else {
            state.scoreDefense += pts;
            showCallout(state, "CPU TOUCHDOWN!", 1.4f);
        }
        state.patForOffense = state.playerOnOffense;
        const bool isVersusMode = (state.localPlayMode == LocalPlayMode::CouchVersus && state.localPlayerCount >= 2);
        const int targetScore = getMatchTargetScore(state);
        state.patChoiceAvailable = ((state.playerOnOffense || isVersusMode) &&
                                    state.scoreOffense < targetScore &&
                                    state.scoreDefense < targetScore);
        state.screenShakeTimer = 0.35f;
        state.hitStopTimer = 0.07f;
        state.impactX = state.ball.x;
        state.impactY = state.ball.y;
        state.impactVfxTimer = 0.40f;
        emitSfx(state, SfxId::TouchdownHorn);
        emitSfx(state, SfxId::CrowdCheer);
        emitRumble(state, 0x9000, 0xFFFF, 320);
        return;
    }

    if (outcome == PlayOutcome::FumbleTurnover) {
        if (state.playerOnOffense) {
            resetOnFireStreak(state);
            state.scoreDefense += 3;
            showCallout(state, state.lastPlayWasInterception ? "INTERCEPTED! TURNOVER!" : "FUMBLE! TURNOVER!", 1.4f);
        } else {
            state.scoreOffense += 3;
            addGamebreakerMeter(state, 20.0f);
            showCallout(state, state.lastPlayWasInterception ? "INTERCEPTED! +3" : "FORCED FUMBLE! +3", 1.4f);
        }
        state.screenShakeTimer = 0.35f;
        state.hitStopTimer = 0.08f;
        state.impactX = state.ball.x;
        state.impactY = state.ball.y;
        state.impactVfxTimer = 0.42f;
        emitSfx(state, SfxId::TurnoverStinger);
        emitSfx(state, SfxId::Whistle);
        emitSfx(state, SfxId::Hit);
        emitRumble(state, 0xE000, 0xB000, 240);
        return;
    }

    if (outcome == PlayOutcome::Incomplete) {
        if (state.playerOnOffense) {
            resetOnFireStreak(state);
        }
        state.down += 1;
        if (state.down > kMaxDowns) {
            state.lastOutcome = PlayOutcome::TurnoverOnDowns;
            if (state.playerOnOffense) {
                state.scoreDefense += 3;
            } else {
                state.scoreOffense += 3;
                showCallout(state, "4TH DOWN STOP! +3", 1.3f);
            }
            emitSfx(state, SfxId::FourthDownStinger);
            emitSfx(state, SfxId::TurnoverStinger);
        }
        emitSfx(state, SfxId::Whistle);
        return;
    }

    if (outcome == PlayOutcome::FirstDown) {
        recordOnFirePlaySuccess(state);
        state.down = 1;
        state.lineOfScrimmageYards = std::clamp(spotYards, 1.0f, 99.0f);
        state.firstDownLineYards = std::min(100.0f, state.lineOfScrimmageYards + getEffectiveFirstDownYards(state));
        if (state.playerOnOffense && hasRelic(state, RelicId::ChainMover)) {
            state.turboMeter = 100.0f;
            state.scoreOffense += 1;
            addGamebreakerMeter(state, 10.0f);
            if (hasDuoRelic(state, DuoRelicId::PhantomChain)) {
                state.scoreOffense += 1;
            }
        }
        showCallout(state, "FIRST DOWN!", 1.2f);
        emitSfx(state, SfxId::FirstDownStinger);
        emitSfx(state, SfxId::Whistle);
        emitSfx(state, SfxId::CrowdCheer);
        emitSfx(state, SfxId::Hit);
        emitRumble(state, 0xB000, 0x7000, 180);
        return;
    }

    // Tackled at spotYards
    state.lineOfScrimmageYards = std::clamp(spotYards, 1.0f, 99.0f);
    if (state.lineOfScrimmageYards >= state.firstDownLineYards) {
        state.down = 1;
        state.firstDownLineYards = std::min(100.0f, state.lineOfScrimmageYards + getEffectiveFirstDownYards(state));
        state.lastOutcome = PlayOutcome::FirstDown;
        if (state.playerOnOffense) {
            recordOnFirePlaySuccess(state);
            addGamebreakerMeter(state, 20.0f);
            if (hasRelic(state, RelicId::ChainMover)) {
                state.turboMeter = 100.0f;
                state.scoreOffense += 1;
                addGamebreakerMeter(state, 10.0f);
                if (hasDuoRelic(state, DuoRelicId::PhantomChain)) {
                    state.scoreOffense += 1;
                }
            }
        }
        showCallout(state, "FIRST DOWN!", 1.2f);
        emitSfx(state, SfxId::FirstDownStinger);
        emitSfx(state, SfxId::CrowdCheer);
    } else {
        if (state.playerOnOffense) {
            resetOnFireStreak(state);
        }
        state.down += 1;
        if (state.down > kMaxDowns) {
            state.lastOutcome = PlayOutcome::TurnoverOnDowns;
            if (state.playerOnOffense) {
                state.scoreDefense += 3;
            } else {
                state.scoreOffense += 3;
                showCallout(state, "4TH DOWN STOP! +3", 1.3f);
            }
            emitSfx(state, SfxId::FourthDownStinger);
            emitSfx(state, SfxId::TurnoverStinger);
        }
    }
    emitSfx(state, SfxId::Whistle);
    emitSfx(state, SfxId::Hit);
    emitRumble(state, 0xB000, 0x7000, 180);
    state.impactX = state.ball.x;
    state.impactY = state.ball.y;
    state.impactVfxTimer = 0.32f;
}

inline void adjustSettingRow(GameState& state, int rowIndex, int delta, bool confirmToggle) {
    bool changed = false;
    if (rowIndex == 0 && delta != 0) {
        const int next = std::clamp(state.meta.sfxVolume + delta * 10, 0, 100);
        changed = (next != state.meta.sfxVolume);
        state.meta.sfxVolume = next;
    } else if (rowIndex == 1 && (delta != 0 || confirmToggle)) {
        state.meta.rumbleEnabled = !state.meta.rumbleEnabled;
        changed = true;
    } else if (rowIndex == 2 && delta != 0) {
        const float next = std::clamp(
            std::round((state.meta.stickDeadzone + static_cast<float>(delta) * 0.05f) * 20.0f) / 20.0f,
            0.10f, 0.40f);
        changed = (std::fabs(next - state.meta.stickDeadzone) > 1e-4f);
        state.meta.stickDeadzone = next;
    } else if (rowIndex == 3 && delta != 0) {
        const int next = std::clamp(state.meta.hudSafeZonePct + delta, 0, 10);
        changed = (next != state.meta.hudSafeZonePct);
        state.meta.hudSafeZonePct = next;
    } else if (rowIndex == 4 && (delta != 0 || confirmToggle)) {
        state.meta.tutorialEnabled = !state.meta.tutorialEnabled;
        changed = true;
    }
    if (changed) {
        state.metaDirty = true;
        emitSfx(state, SfxId::MenuMove);
    }
}

inline bool isPausablePhase(GamePhase phase) {
    return phase == GamePhase::Bracket ||
           phase == GamePhase::RelicDraft ||
           phase == GamePhase::CursePact ||
           phase == GamePhase::Halftime ||
           phase == GamePhase::PreSnap ||
           phase == GamePhase::LivePlay ||
           phase == GamePhase::PlayOver;
}

inline void syncLocalSlotAssignments(GameState& state) {
    state.localPlayerCount = std::clamp(state.localPlayerCount, 1, kMaxLocalPlayers);
    state.localOffenseSlot.fill(-1);
    state.localDefenseSlot.fill(-1);

    if (state.localPlayMode == LocalPlayMode::Solo || state.localPlayerCount <= 1) {
        if (state.playerOnOffense) {
            state.localOffenseSlot[0] = std::clamp(state.controlledOffenseIndex, 0, kPlayersPerSide - 1);
        } else {
            state.localDefenseSlot[0] = std::clamp(state.controlledDefenseIndex, 0, kPlayersPerSide - 1);
        }
        return;
    }

    if (state.localPlayMode == LocalPlayMode::CouchCoOp) {
        if (state.playerOnOffense) {
            const int primary = std::clamp(state.controlledOffenseIndex, 0, kPlayersPerSide - 1);
            state.localOffenseSlot[0] = primary;
            constexpr std::array<int, 5> kCoOpOrder{4, 1, 2, 3, 0};
            int slotIdx = 1;
            for (int candidate : kCoOpOrder) {
                if (slotIdx >= state.localPlayerCount) break;
                if (candidate == primary) continue;
                state.localOffenseSlot[static_cast<size_t>(slotIdx++)] = candidate;
            }
        } else {
            const int primary = std::clamp(state.controlledDefenseIndex, 0, kPlayersPerSide - 1);
            state.localDefenseSlot[0] = primary;
            int slotIdx = 1;
            for (int candidate = 0; candidate < kPlayersPerSide && slotIdx < state.localPlayerCount; ++candidate) {
                if (candidate == primary) continue;
                state.localDefenseSlot[static_cast<size_t>(slotIdx++)] = candidate;
            }
        }
        return;
    }

    // CouchVersus: even slots (0,2) = Team A, odd slots (1,3) = Team B
    const bool teamAOffense = state.playerOnOffense;
    const int primaryOff = std::clamp(state.controlledOffenseIndex, 0, kPlayersPerSide - 1);
    const int primaryDef = std::clamp(state.controlledDefenseIndex, 0, kPlayersPerSide - 1);
    bool offPrimaryUsed = false;
    bool defPrimaryUsed = false;
    int nextOffMate = 1;
    int nextDefMate = 0;
    for (int s = 0; s < state.localPlayerCount; ++s) {
        const bool isTeamA = ((s % 2) == 0);
        const bool onOffenseSide = (isTeamA == teamAOffense);
        if (onOffenseSide) {
            if (!offPrimaryUsed) {
                state.localOffenseSlot[static_cast<size_t>(s)] = primaryOff;
                offPrimaryUsed = true;
            } else {
                while (nextOffMate == primaryOff && nextOffMate < kPlayersPerSide) ++nextOffMate;
                if (nextOffMate < kPlayersPerSide) {
                    state.localOffenseSlot[static_cast<size_t>(s)] = nextOffMate++;
                }
            }
        } else {
            if (!defPrimaryUsed) {
                state.localDefenseSlot[static_cast<size_t>(s)] = primaryDef;
                defPrimaryUsed = true;
            } else {
                while (nextDefMate == primaryDef && nextDefMate < kPlayersPerSide) ++nextDefMate;
                if (nextDefMate < kPlayersPerSide) {
                    state.localDefenseSlot[static_cast<size_t>(s)] = nextDefMate++;
                }
            }
        }
    }
}

inline int getPrimaryOffenseSlot(const GameState& state) {
    for (int s = 0; s < state.localPlayerCount; ++s) {
        if (state.localOffenseSlot[static_cast<size_t>(s)] == state.controlledOffenseIndex) {
            return s;
        }
    }
    return 0;
}

inline int getPrimaryDefenseSlot(const GameState& state) {
    for (int s = 0; s < state.localPlayerCount; ++s) {
        if (state.localDefenseSlot[static_cast<size_t>(s)] == state.controlledDefenseIndex) {
            return s;
        }
    }
    return 0;
}

inline void cycleLocalPlayMode(GameState& state, int delta, int connectedCount = 1) {
    const int cur = static_cast<int>(state.localPlayMode);
    const int next = (cur + ((delta >= 0) ? 1 : 2)) % 3;
    state.localPlayMode = static_cast<LocalPlayMode>(next);
    if (state.localPlayMode == LocalPlayMode::Solo) {
        state.localPlayerCount = 1;
    } else {
        state.localPlayerCount = std::clamp(std::max(state.localPlayerCount, std::max(2, connectedCount)), 2, kMaxLocalPlayers);
    }
    syncLocalSlotAssignments(state);
    emitSfx(state, SfxId::MenuMove);
}

inline void cycleLocalPlayerCount(GameState& state, int delta) {
    if (state.localPlayMode == LocalPlayMode::Solo) {
        state.localPlayMode = LocalPlayMode::CouchCoOp;
        state.localPlayerCount = 2;
    } else {
        const int cur = std::clamp(state.localPlayerCount, 2, kMaxLocalPlayers);
        state.localPlayerCount = 2 + ((cur - 2 + ((delta >= 0) ? 1 : 2)) % 3);
    }
    syncLocalSlotAssignments(state);
    emitSfx(state, SfxId::MenuMove);
}

inline bool triggerPreSnapAudible(GameState& state, bool forOffense) {
    if (state.phase != GamePhase::PreSnap) return false;
    if (forOffense) {
        switch (state.selectedOffensePlay) {
            case OffensePlayId::DaBomb:       state.selectedOffensePlay = OffensePlayId::SlantBlitz; break;
            case OffensePlayId::SlantBlitz:   state.selectedOffensePlay = OffensePlayId::DaBomb; break;
            case OffensePlayId::HailMary:     state.selectedOffensePlay = OffensePlayId::QbSweep; break;
            case OffensePlayId::QbSweep:      state.selectedOffensePlay = OffensePlayId::HailMary; break;
            case OffensePlayId::ScreenPass:   state.selectedOffensePlay = OffensePlayId::JetSweep; break;
            case OffensePlayId::JetSweep:     state.selectedOffensePlay = OffensePlayId::ScreenPass; break;
            case OffensePlayId::CornerPost:   state.selectedOffensePlay = OffensePlayId::GoalLineDive; break;
            case OffensePlayId::GoalLineDive: state.selectedOffensePlay = OffensePlayId::CornerPost; break;
            default:                          state.selectedOffensePlay = OffensePlayId::DaBomb; break;
        }
    } else {
        switch (state.selectedDefensePlay) {
            case DefensePlayId::ManBlitz:   state.selectedDefensePlay = DefensePlayId::AllOutRush; break;
            case DefensePlayId::AllOutRush: state.selectedDefensePlay = DefensePlayId::ManBlitz; break;
            case DefensePlayId::Cover2Zone: state.selectedDefensePlay = DefensePlayId::SpyContain; break;
            case DefensePlayId::SpyContain: state.selectedDefensePlay = DefensePlayId::Cover2Zone; break;
            default:                        state.selectedDefensePlay = DefensePlayId::ManBlitz; break;
        }
    }
    setupPreSnapFormation(state);
    state.audibleCalledThisPlay = true;
    showCallout(state, forOffense ? "OFFENSE AUDIBLE!" : "DEFENSE AUDIBLE!", 1.0f);
    emitSfx(state, SfxId::MenuConfirm);
    return true;
}

inline void onControllerConnected(GameState& state, int slot = 0) {
    if (slot >= 0 && slot < kMaxLocalPlayers) {
        state.slotConnected[static_cast<size_t>(slot)] = true;
    }
    state.controllerConnected = true;
    state.hadControllerEver = true;
    int connected = 0;
    for (bool c : state.slotConnected) {
        if (c) ++connected;
    }
    if (connected >= 2 && state.localPlayMode == LocalPlayMode::Solo) {
        state.localPlayMode = LocalPlayMode::CouchCoOp;
        state.localPlayerCount = std::clamp(connected, 2, kMaxLocalPlayers);
    } else if (state.localPlayMode != LocalPlayMode::Solo && connected > state.localPlayerCount) {
        state.localPlayerCount = std::clamp(connected, 2, kMaxLocalPlayers);
    }
    syncLocalSlotAssignments(state);
}

inline void onControllerDisconnected(GameState& state, int slot = 0) {
    if (slot >= 0 && slot < kMaxLocalPlayers) {
        state.slotConnected[static_cast<size_t>(slot)] = false;
    }
    bool anyConnected = false;
    for (bool c : state.slotConnected) {
        if (c) {
            anyConnected = true;
            break;
        }
    }
    state.controllerConnected = anyConnected;
    if (state.hadControllerEver && (slot == 0 || !anyConnected)) {
        state.controllerDisconnectedPause = true;
    }
}

inline void onAppSuspend(GameState& state, const std::string& metaSavePath) {
    state.suspended = true;
    ++state.suspendCount;
    if (!metaSavePath.empty()) {
        if (saveMetaProfileToFile(state.meta, metaSavePath)) {
            state.metaDirty = false;
        }
    }
}

inline void onAppResume(GameState& state) {
    state.suspended = false;
}

inline void stepGame(GameState& state, const std::array<InputState, kMaxLocalPlayers>& rawInputs, float dt) {
    if (!std::isfinite(dt) || dt <= 0.0f) return;
    if (dt > 0.05f) dt = 0.05f;
    if (state.suspended) return;

    std::array<InputState, kMaxLocalPlayers> inputs = rawInputs;
    for (auto& inp : inputs) {
        if (!std::isfinite(inp.moveX)) inp.moveX = 0.0f;
        if (!std::isfinite(inp.moveY)) inp.moveY = 0.0f;
        inp.moveX = std::clamp(inp.moveX, -1.0f, 1.0f);
        inp.moveY = std::clamp(inp.moveY, -1.0f, 1.0f);
    }
    const InputState& input = inputs[0];
    syncLocalSlotAssignments(state);

    if (state.controllerDisconnectedPause) {
        if (state.controllerConnected && input.actionAPressed) {
            state.controllerDisconnectedPause = false;
        } else if (!state.controllerConnected && input.actionBPressed) {
            state.controllerDisconnectedPause = false;
        }
        return;
    }

    if (state.phase == GamePhase::Title) {
        if (state.titleSettingsOpen) {
            if (input.navUpPressed) {
                state.titleSettingsCursor = (state.titleSettingsCursor + 5) % 6;
                emitSfx(state, SfxId::MenuMove);
            }
            if (input.navDownPressed) {
                state.titleSettingsCursor = (state.titleSettingsCursor + 1) % 6;
                emitSfx(state, SfxId::MenuMove);
            }
            const int delta = (input.navRightPressed ? 1 : 0) - (input.navLeftPressed ? 1 : 0);
            if (state.titleSettingsCursor < 5) {
                adjustSettingRow(state, state.titleSettingsCursor, delta, input.actionAPressed);
            } else if (input.actionAPressed) {
                state.titleSettingsOpen = false;
                emitSfx(state, SfxId::MenuConfirm);
            }
            if (input.actionBPressed || input.pausePressed) {
                state.titleSettingsOpen = false;
                emitSfx(state, SfxId::MenuConfirm);
            }
            return;
        }

        if (input.navUpPressed) {
            state.titleCursor = (state.titleCursor + 3) % 4;
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navDownPressed) {
            state.titleCursor = (state.titleCursor + 1) % 4;
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navLeftPressed || input.navRightPressed || input.actionRBPressed) {
            int connected = 0;
            for (bool c : state.slotConnected) {
                if (c) ++connected;
            }
            const int dir = input.navLeftPressed ? -1 : 1;
            cycleLocalPlayMode(state, dir, connected);
        }
        if (input.actionXPressed && state.localPlayMode != LocalPlayMode::Solo) {
            cycleLocalPlayerCount(state, 1);
        }
        if (input.actionAPressed) {
            emitSfx(state, SfxId::MenuConfirm);
            if (state.titleCursor == 0) {
                state.phase = GamePhase::Draft;
            } else if (state.titleCursor == 1) {
                state.lockerCategory = LockerCategory::Captains;
                state.lockerCursor = 0;
                state.lockerReturnPhase = GamePhase::Title;
                state.phase = GamePhase::LockerRoom;
            } else if (state.titleCursor == 2) {
                state.titleSettingsOpen = true;
                state.titleSettingsCursor = 0;
            } else if (state.titleCursor == 3) {
                state.quitRequested = true;
            }
        } else if (input.pausePressed) {
            state.quitRequested = true;
        }
        return;
    }

    if (state.phase == GamePhase::Paused) {
        if (input.pausePressed || input.actionBPressed) {
            state.phase = state.pausedFromPhase;
            emitSfx(state, SfxId::MenuConfirm);
            return;
        }
        if (input.navUpPressed) {
            state.pauseCursor = (state.pauseCursor + 6) % 7;
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navDownPressed) {
            state.pauseCursor = (state.pauseCursor + 1) % 7;
            emitSfx(state, SfxId::MenuMove);
        }
        const int delta = (input.navRightPressed ? 1 : 0) - (input.navLeftPressed ? 1 : 0);
        if (state.pauseCursor == 0 && input.actionAPressed) {
            state.phase = state.pausedFromPhase;
            emitSfx(state, SfxId::MenuConfirm);
        } else if (state.pauseCursor >= 1 && state.pauseCursor <= 5) {
            adjustSettingRow(state, state.pauseCursor - 1, delta, input.actionAPressed);
        } else if (state.pauseCursor == 6 && input.actionAPressed) {
            state.titleCursor = 0;
            state.titleSettingsOpen = false;
            state.phase = GamePhase::Title;
            emitSfx(state, SfxId::MenuConfirm);
        }
        return;
    }

    if (input.pausePressed && isPausablePhase(state.phase)) {
        state.pausedFromPhase = state.phase;
        state.pauseCursor = 0;
        state.phase = GamePhase::Paused;
        emitSfx(state, SfxId::MenuConfirm);
        return;
    }

    if (state.screenShakeTimer > 0.0f) {
        state.screenShakeTimer = std::max(0.0f, state.screenShakeTimer - dt);
    }
    if (state.lateHitFlashTimer > 0.0f) {
        state.lateHitFlashTimer = std::max(0.0f, state.lateHitFlashTimer - dt);
    }
    if (state.calloutTimer > 0.0f) {
        state.calloutTimer = std::max(0.0f, state.calloutTimer - dt);
        if (state.calloutTimer <= 0.0f) {
            state.calloutBanner.clear();
        }
    }
    if (state.impactVfxTimer > 0.0f) {
        state.impactVfxTimer = std::max(0.0f, state.impactVfxTimer - dt);
    }
    if (state.gamebreakerTimer > 0.0f) {
        state.gamebreakerTimer = std::max(0.0f, state.gamebreakerTimer - dt);
    }
    if (state.hitStopTimer > 0.0f) {
        state.hitStopTimer = std::max(0.0f, state.hitStopTimer - dt);
    }

    // Smooth dynamic arcade camera tracking
    {
        float targetZoom = 1.04f;
        float targetX = std::clamp(state.ball.x + (state.playerOnOffense ? 70.0f : -40.0f), 260.0f, 1020.0f);
        float targetY = std::clamp(state.ball.y, 210.0f, 510.0f);
        if (state.phase == GamePhase::PreSnap) {
            targetZoom = 1.12f;
            targetX = std::clamp(yardToX(state.lineOfScrimmageYards) + 40.0f, 280.0f, 1000.0f);
            targetY = 360.0f;
        } else if (state.ball.inFlight) {
            targetZoom = 1.00f;
        } else if (state.phase == GamePhase::PlayOver) {
            targetZoom = (state.lastOutcome == PlayOutcome::Touchdown) ? 1.16f : 1.08f;
        }
        const float camLerp = std::min(1.0f, dt * 6.5f);
        state.camFocusX += (targetX - state.camFocusX) * camLerp;
        state.camFocusY += (targetY - state.camFocusY) * camLerp;
        state.camZoom += (targetZoom - state.camZoom) * camLerp;
    }
    stepAchievementToasts(state.achievementStore, dt);

    if (input.backToDraftPressed && state.phase != GamePhase::Draft) {
        state.phase = GamePhase::Draft;
        return;
    }

    if (state.phase == GamePhase::Draft) {
        if (input.navLeftPressed) {
            cycleArchetype(state, -1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navRightPressed) {
            cycleArchetype(state, +1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.actionXPressed) {
            state.lockerCategory = LockerCategory::Captains;
            state.lockerCursor = 0;
            state.lockerReturnPhase = GamePhase::Draft;
            state.phase = GamePhase::LockerRoom;
            emitSfx(state, SfxId::MenuConfirm);
            return;
        }
        if (input.actionYPressed) {
            state.lockerCategory = LockerCategory::Achievements;
            state.lockerCursor = 0;
            state.lockerReturnPhase = GamePhase::Draft;
            state.phase = GamePhase::LockerRoom;
            emitSfx(state, SfxId::MenuConfirm);
            return;
        }
        if (input.actionAPressed) {
            confirmDraftAndStart(state, state.tournament.runSeed);
            emitSfx(state, SfxId::MenuConfirm);
        } else if (input.pausePressed) {
            state.titleCursor = 0;
            state.titleSettingsOpen = false;
            state.phase = GamePhase::Title;
            emitSfx(state, SfxId::MenuConfirm);
        }
        return;
    }

    if (state.phase == GamePhase::LockerRoom) {
        if (input.navUpPressed) {
            cycleLockerCategory(state, -1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navDownPressed || input.actionYPressed) {
            cycleLockerCategory(state, +1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navLeftPressed) {
            cycleLockerCursor(state, -1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.navRightPressed) {
            cycleLockerCursor(state, +1);
            emitSfx(state, SfxId::MenuMove);
        }
        if (input.actionAPressed) {
            activateLockerSelection(state);
            emitSfx(state, SfxId::MenuConfirm);
        } else if (input.actionBPressed || input.pausePressed) {
            state.phase = state.lockerReturnPhase;
            emitSfx(state, SfxId::MenuConfirm);
        }
        return;
    }

    if (state.phase == GamePhase::Bracket) {
        if (input.actionYPressed || input.navLeftPressed || input.navRightPressed) {
            state.tournament.scoutingBossPreview = !state.tournament.scoutingBossPreview;
        }
        if (input.actionXPressed && !state.cursePactOfferedThisRound) {
            generateCurseChoices(state);
            if (state.curseChoiceCount > 0) {
                state.phase = GamePhase::CursePact;
                return;
            }
        }
        if (input.actionAPressed) {
            state.tournament.scoutingBossPreview = false;
            startCurrentRoundMatch(state);
        }
        return;
    }

    if (state.phase == GamePhase::CursePact) {
        if (input.navLeftPressed) cycleCurseChoice(state, -1);
        if (input.navRightPressed) cycleCurseChoice(state, +1);
        if (input.actionAPressed) {
            if (state.curseChoiceCount > 0) {
                const int pickIdx = std::clamp(state.selectedCurseChoice, 0, state.curseChoiceCount - 1);
                grantCurse(state, state.curseChoices[static_cast<size_t>(pickIdx)]);
            }
            state.cursePactOfferedThisRound = true;
            state.phase = GamePhase::Bracket;
        } else if (input.actionBPressed) {
            state.cursePactOfferedThisRound = true;
            state.phase = GamePhase::Bracket;
        }
        return;
    }

    if (state.phase == GamePhase::Halftime) {
        if (input.actionAPressed) {
            if (state.lastOutcome == PlayOutcome::Touchdown ||
                state.lastOutcome == PlayOutcome::TurnoverOnDowns ||
                state.lastOutcome == PlayOutcome::FumbleTurnover) {
                startNewDrive(state, 20.0f);
            } else {
                setupPreSnapFormation(state);
            }
        }
        return;
    }

    if (state.phase == GamePhase::PreSnap) {
        const bool isVersus = (state.localPlayMode == LocalPlayMode::CouchVersus && state.localPlayerCount >= 2);
        const int offSlot = getPrimaryOffenseSlot(state);
        const int defSlot = getPrimaryDefenseSlot(state);
        const InputState& offIn = inputs[static_cast<size_t>(offSlot)];
        const InputState& defIn = inputs[static_cast<size_t>(defSlot)];

        if (state.playerOnOffense || isVersus) {
            if (offIn.navLeftPressed || offIn.navUpPressed) {
                const int cnt = static_cast<int>(OffensePlayId::Count);
                const int next = (static_cast<int>(state.selectedOffensePlay) + cnt - 1) % cnt;
                state.selectedOffensePlay = static_cast<OffensePlayId>(next);
                setupPreSnapFormation(state);
                emitSfx(state, SfxId::MenuMove);
            }
            if (offIn.navRightPressed || offIn.navDownPressed) {
                const int cnt = static_cast<int>(OffensePlayId::Count);
                const int next = (static_cast<int>(state.selectedOffensePlay) + 1) % cnt;
                state.selectedOffensePlay = static_cast<OffensePlayId>(next);
                setupPreSnapFormation(state);
                emitSfx(state, SfxId::MenuMove);
            }
            if (offIn.actionRBPressed) {
                triggerPreSnapAudible(state, true);
            }
        }
        if (!state.playerOnOffense || isVersus) {
            if (defIn.navLeftPressed || defIn.navUpPressed) {
                const int cnt = static_cast<int>(DefensePlayId::Count);
                const int next = (static_cast<int>(state.selectedDefensePlay) + cnt - 1) % cnt;
                state.selectedDefensePlay = static_cast<DefensePlayId>(next);
                setupPreSnapFormation(state);
                emitSfx(state, SfxId::MenuMove);
            }
            if (defIn.navRightPressed || defIn.navDownPressed) {
                const int cnt = static_cast<int>(DefensePlayId::Count);
                const int next = (static_cast<int>(state.selectedDefensePlay) + 1) % cnt;
                state.selectedDefensePlay = static_cast<DefensePlayId>(next);
                setupPreSnapFormation(state);
                emitSfx(state, SfxId::MenuMove);
            }
            if (defIn.actionRBPressed) {
                triggerPreSnapAudible(state, false);
            }
        }
        if (offIn.actionYPressed || (!state.playerOnOffense && defIn.actionYPressed)) {
            state.tutorialDismissedThisRun = !state.tutorialDismissedThisRun;
            emitSfx(state, SfxId::MenuMove);
        }
        if (offIn.actionLBPressed || (!state.playerOnOffense && defIn.actionLBPressed)) {
            state.meta.quarterLengthSeconds = (state.meta.quarterLengthSeconds == 60) ? 90
                : ((state.meta.quarterLengthSeconds == 90) ? 120 : 60);
            if (state.quarter == 1 && state.quarterClockSeconds > 0.0f) {
                state.quarterClockSeconds = static_cast<float>(state.meta.quarterLengthSeconds);
            }
            state.metaDirty = true;
            emitSfx(state, SfxId::MenuMove);
        }
        const bool snapPressed = (state.playerOnOffense || isVersus) ? offIn.actionAPressed : defIn.actionAPressed;
        if (snapPressed) {
            if (state.playerOnOffense || isVersus) {
                if (state.selectedOffensePlay == state.lastOffensePlay) {
                    state.offensePlayRepeatCount += 1;
                } else {
                    state.lastOffensePlay = state.selectedOffensePlay;
                    state.offensePlayRepeatCount = 1;
                }
                if (state.offensePlayRepeatCount >= 2 && !isVersus) {
                    showCallout(state, "AI ADAPTED! COVERAGE TIGHTENED", 1.3f);
                }
            }
            state.phase = GamePhase::LivePlay;
            state.playElapsed = 0.0f;
            emitSfx(state, SfxId::Whistle);
        }
        return;
    }

    if (state.phase == GamePhase::PlayOver) {
        const InputState& scorerIn = inputs[static_cast<size_t>(getPrimaryOffenseSlot(state))];
        if (state.patChoiceAvailable &&
            (scorerIn.actionXPressed || scorerIn.actionLBPressed)) {
            startBlitzPatAttempt(state);
            return;
        }
        state.playOverTimer -= dt;
        state.playOverTotalElapsed += dt;

        // Post-whistle unlimited late hits (No Flags Allowed): all local slots can chase & lunge
        for (int s = 0; s < state.localPlayerCount; ++s) {
            const InputState& sIn = inputs[static_cast<size_t>(s)];
            const float moveMag = std::hypot(sIn.moveX, sIn.moveY);
            const bool lungeHit = sIn.actionXPressed || sIn.actionBPressed ||
                                  sIn.actionYPressed || sIn.actionLBPressed;
            if (moveMag <= 0.1f && !lungeHit) continue;
            const int offIdx = state.localOffenseSlot[static_cast<size_t>(s)];
            const int defIdx = state.localDefenseSlot[static_cast<size_t>(s)];
            const bool actingOnOffense = (offIdx >= 0);
            PlayerEntity& actor = actingOnOffense
                ? state.offense[static_cast<size_t>(offIdx)]
                : state.defense[static_cast<size_t>(defIdx >= 0 ? defIdx : state.controlledDefenseIndex)];
            auto& targets = actingOnOffense ? state.defense : state.offense;
            const auto& spec = getArchetypeSpec(state.selectedArchetype);
            if (moveMag > 0.1f) {
                const float norm = (moveMag > 1.0f) ? moveMag : 1.0f;
                const float lateSpeed = spec.baseSpeed * 0.95f;
                actor.x = clampFieldX(actor.x + (sIn.moveX / norm) * lateSpeed * dt);
                actor.y = clampFieldY(actor.y + (sIn.moveY / norm) * lateSpeed * dt);
            }
            const float hitRadius = lungeHit ? 68.0f : 44.0f;
            for (auto& target : targets) {
                if (!lungeHit && target.stunTimer > 0.0f) continue;
                const float dx = target.x - actor.x;
                const float dy = target.y - actor.y;
                const float dist = std::hypot(dx, dy);
                if (dist <= hitRadius) {
                    const float nx = (dist > 0.001f) ? (dx / dist) : 1.0f;
                    const float ny = (dist > 0.001f) ? (dy / dist) : 0.0f;
                    target.x = clampFieldX(target.x + nx * 85.0f);
                    target.y = clampFieldY(target.y + ny * 85.0f);
                    target.stunTimer = 1.1f;
                    state.screenShakeTimer = 0.16f;
                    state.lateHitFlashTimer = 0.65f;
                    state.lateHitsThisPlay += 1;
                    if (state.playOverTotalElapsed < 3.5f) {
                        state.playOverTimer = std::max(state.playOverTimer, 0.65f);
                    }
                    state.meta.lateHits += 1;
                    state.metaDirty = true;
                    evaluateAchievements(state);
                    emitSfx(state, SfxId::Hit);
                    emitRumble(state, 0xD000, 0x9000, 160);
                    recordFootballLateHit(state.achievementStore);
                }
            }
        }

        if (state.playOverTimer <= 0.0f || input.actionAPressed) {
            state.patChoiceAvailable = false;
            const int targetScore = getMatchTargetScore(state);
            if (state.scoreOffense >= targetScore) {
                advanceTournamentAfterWin(state);
                state.gameOverCursor = 0;
                state.phase = GamePhase::MatchOver;
                emitSfx(state, SfxId::CrowdCheer);
            } else if (state.scoreDefense >= targetScore) {
                recordTournamentLoss(state);
                state.gameOverCursor = 0;
                state.phase = GamePhase::MatchOver;
                emitSfx(state, SfxId::Whistle);
            } else if (state.quarter > 4 && state.scoreOffense != state.scoreDefense) {
                if (state.scoreOffense > state.scoreDefense) {
                    advanceTournamentAfterWin(state);
                    emitSfx(state, SfxId::CrowdCheer);
                } else {
                    recordTournamentLoss(state);
                    emitSfx(state, SfxId::Whistle);
                }
                state.gameOverCursor = 0;
                state.phase = GamePhase::MatchOver;
            } else if (!state.halftimeTriggered &&
                       (state.scoreOffense >= targetScore / 2 ||
                        state.scoreDefense >= targetScore / 2 ||
                        state.quarter >= 3)) {
                triggerHalftimeChaos(state);
                emitSfx(state, SfxId::Whistle);
            } else if (state.lastOutcome == PlayOutcome::Touchdown ||
                       state.lastOutcome == PlayOutcome::TurnoverOnDowns ||
                       state.lastOutcome == PlayOutcome::FumbleTurnover) {
                state.playerOnOffense = !state.playerOnOffense;
                startNewDrive(state, 20.0f);
            } else {
                setupPreSnapFormation(state);
            }
        }
        return;
    }

    if (state.phase == GamePhase::MatchOver) {
        if (state.tournament.eliminated || state.tournament.champion) {
            if (input.navUpPressed) {
                state.gameOverCursor = (state.gameOverCursor + 2) % 3;
                emitSfx(state, SfxId::MenuMove);
            }
            if (input.navDownPressed) {
                state.gameOverCursor = (state.gameOverCursor + 1) % 3;
                emitSfx(state, SfxId::MenuMove);
            }
            if (input.actionAPressed) {
                emitSfx(state, SfxId::MenuConfirm);
                if (state.gameOverCursor == 0) {
                    state.tournament.runSeed += 1;
                    state.phase = GamePhase::Draft;
                } else if (state.gameOverCursor == 1) {
                    state.tournament.runSeed += 1;
                    state.lockerCategory = LockerCategory::Captains;
                    state.lockerCursor = 0;
                    state.lockerReturnPhase = GamePhase::Draft;
                    state.phase = GamePhase::LockerRoom;
                } else {
                    state.tournament.runSeed += 1;
                    state.titleCursor = 0;
                    state.titleSettingsOpen = false;
                    state.phase = GamePhase::Title;
                }
            }
            return;
        }
        if (input.actionAPressed) {
            emitSfx(state, SfxId::MenuConfirm);
            generateRelicChoices(state);
            if (state.relicChoiceCount > 0) {
                state.phase = GamePhase::RelicDraft;
            } else {
                state.phase = GamePhase::Bracket;
            }
        }
        return;
    }

    if (state.phase == GamePhase::RelicDraft) {
        if (input.navLeftPressed) cycleRelicChoice(state, -1);
        if (input.navRightPressed) cycleRelicChoice(state, +1);
        if (input.actionAPressed) {
            if (state.relicChoiceCount > 0) {
                const int pickIdx = std::clamp(state.selectedRelicChoice, 0, state.relicChoiceCount - 1);
                grantRelic(state, state.relicChoices[static_cast<size_t>(pickIdx)]);
            }
            state.phase = GamePhase::Bracket;
        }
        return;
    }

    // LivePlay
    state.playElapsed += dt;
    if (state.quarterClockSeconds > 0.0f) {
        state.quarterClockSeconds = std::max(0.0f, state.quarterClockSeconds - dt);
        if (state.quarterClockSeconds <= 0.0f) {
            if (state.quarter == 2 && !state.halftimeTriggered) {
                state.quarter = 3;
                state.quarterClockSeconds = static_cast<float>(state.meta.quarterLengthSeconds);
                triggerHalftimeChaos(state);
                emitSfx(state, SfxId::Whistle);
                return;
            } else if (state.quarter < 4) {
                state.quarter += 1;
                state.quarterClockSeconds = static_cast<float>(state.meta.quarterLengthSeconds);
                showCallout(state, (state.quarter == 2) ? "2ND QUARTER!" :
                                   ((state.quarter == 3) ? "3RD QUARTER!" : "4TH QUARTER!"), 1.3f);
            } else if (state.scoreOffense == state.scoreDefense) {
                state.quarter += 1;
                state.quarterClockSeconds = 30.0f;
                showCallout(state, "OVERTIME!", 1.5f);
            } else {
                state.quarter = 5;
                finishPlay(state, PlayOutcome::Tackled, state.lineOfScrimmageYards);
                return;
            }
        }
    }
    if (state.halftimeChaosTimer > 0.0f) {
        state.halftimeChaosTimer = std::max(0.0f, state.halftimeChaosTimer - dt);
        if (state.halftimeChaosTimer <= 0.0f) {
            state.activeHalftimeChaos = HalftimeChaosId::None;
        }
    }
    const auto& spec = getArchetypeSpec(state.selectedArchetype);

    const float sigCoolRate = hasDuoRelic(state, DuoRelicId::PinballFortress) ? 1.30f : 1.0f;
    if (state.signatureCooldown > 0.0f) {
        state.signatureCooldown = std::max(0.0f, state.signatureCooldown - dt * sigCoolRate);
    }
    if (state.signatureActiveTimer > 0.0f) {
        state.signatureActiveTimer = std::max(0.0f, state.signatureActiveTimer - dt);
    }
    if (state.warpInfernoTimer > 0.0f) {
        state.warpInfernoTimer = std::max(0.0f, state.warpInfernoTimer - dt);
    }
    if (state.phantomSurgeTimer > 0.0f) {
        state.phantomSurgeTimer = std::max(0.0f, state.phantomSurgeTimer - dt);
    }
    if (state.moveCooldown > 0.0f) {
        state.moveCooldown = std::max(0.0f, state.moveCooldown - dt);
    }
    if (state.spinTimer > 0.0f) {
        state.spinTimer = std::max(0.0f, state.spinTimer - dt);
    }
    if (state.wallJukeTimer > 0.0f) {
        state.wallJukeTimer = std::max(0.0f, state.wallJukeTimer - dt);
    }
    if (state.hurdleTimer > 0.0f) {
        state.hurdleTimer = std::max(0.0f, state.hurdleTimer - dt);
    }
    if (state.stiffArmTimer > 0.0f) {
        state.stiffArmTimer = std::max(0.0f, state.stiffArmTimer - dt);
    }
    if (state.diveRecoveryTimer > 0.0f) {
        state.diveRecoveryTimer = std::max(0.0f, state.diveRecoveryTimer - dt);
    }
    if (state.defJumpCooldown > 0.0f) {
        state.defJumpCooldown = std::max(0.0f, state.defJumpCooldown - dt);
    }
    if (state.defJumpTimer > 0.0f) {
        state.defJumpTimer = std::max(0.0f, state.defJumpTimer - dt);
        const float jp = 1.0f - (state.defJumpTimer / 0.34f);
        const int cdIdx = std::clamp(state.controlledDefenseIndex, 0, kPlayersPerSide - 1);
        for (int i = 0; i < kPlayersPerSide; ++i) {
            state.defense[static_cast<size_t>(i)].z = (i == cdIdx && state.defJumpTimer > 0.0f)
                ? (std::sin(jp * 3.14159265f) * 38.0f)
                : 0.0f;
        }
    } else {
        for (auto& d : state.defense) {
            d.z = 0.0f;
        }
    }
    if (state.diveTimer > 0.0f) {
        state.diveTimer = std::max(0.0f, state.diveTimer - dt);
        if (state.diveTimer <= 0.0f) {
            if (!state.divingCatchActive) {
                state.diveRecoveryTimer = 0.24f;
            }
            state.divingCatchActive = false;
        }
    }

    const bool isVersus = (state.localPlayMode == LocalPlayMode::CouchVersus && state.localPlayerCount >= 2);
    const int offSlot = getPrimaryOffenseSlot(state);
    const int defSlot = getPrimaryDefenseSlot(state);
    const InputState& offIn = inputs[static_cast<size_t>(offSlot)];
    const InputState& defIn = inputs[static_cast<size_t>(defSlot)];

    if (!state.playerOnOffense && !isVersus) {
        // Playable Defense mode (1P or Co-Op Defense): human(s) control defender(s), AI runs offense
        if (defIn.actionBPressed || defIn.actionLBPressed) {
            int bestIdx = state.controlledDefenseIndex;
            float bestD = 1e9f;
            for (int i = 0; i < static_cast<int>(state.defense.size()); ++i) {
                const float d = std::hypot(state.defense[i].x - state.ball.x, state.defense[i].y - state.ball.y);
                if (d < bestD) {
                    bestD = d;
                    bestIdx = i;
                }
            }
            state.controlledDefenseIndex = bestIdx;
            syncLocalSlotAssignments(state);
            emitSfx(state, SfxId::MenuMove);
        }
        if (defIn.actionXPressed && state.moveCooldown <= 0.0f) {
            // Defense Bull-Rush / Swim Move burst
            state.diveTimer = 0.16f;
            state.moveCooldown = 0.55f;
            const auto& cd = state.defense[state.controlledDefenseIndex];
            const float dx = state.ball.x - cd.x;
            const float dy = state.ball.y - cd.y;
            const float d = std::max(1.0f, std::hypot(dx, dy));
            state.diveDirX = dx / d;
            state.diveDirY = dy / d;
            addGamebreakerMeter(state, 8.0f);
            emitSfx(state, SfxId::Hit);
        }
        if ((defIn.actionAPressed || defIn.actionYPressed) && state.ball.inFlight && state.defJumpCooldown <= 0.0f) {
            state.defJumpTimer = 0.34f;
            state.defJumpCooldown = 0.50f;
            showCallout(state, "DB LEAP!", 0.7f);
            emitSfx(state, SfxId::MenuMove);
        } else if (defIn.actionAPressed && !state.ball.inFlight && state.moveCooldown <= 0.0f) {
            state.diveTimer = 0.24f;
            state.moveCooldown = 0.45f;
            const auto& cd = state.defense[state.controlledDefenseIndex];
            const float dx = state.ball.x - cd.x;
            const float dy = state.ball.y - cd.y;
            const float m = std::hypot(defIn.moveX, defIn.moveY);
            if (m > 0.15f) {
                state.diveDirX = defIn.moveX / m;
                state.diveDirY = defIn.moveY / m;
            } else if (std::hypot(dx, dy) > 1.0f) {
                const float d = std::hypot(dx, dy);
                state.diveDirX = dx / d;
                state.diveDirY = dy / d;
            } else {
                state.diveDirX = -1.0f;
                state.diveDirY = 0.0f;
            }
            emitSfx(state, SfxId::Hit);
        }

        // Move all human-controlled defenders (supports 1P and 2-4P Couch Co-Op Defense)
        std::array<bool, kPlayersPerSide> humanDefControlled{};
        const float defBlitzMult = hasRelic(state, RelicId::Blitzkrieg) ? 1.25f : 1.0f;
        const float defFourthMult = (hasRelic(state, RelicId::FourthDownAssassin) && state.down == kMaxDowns) ? 1.25f : 1.0f;
        const float defIceMult = isIceInVeinsClutchActive(state) ? 1.20f : 1.0f;
        for (int s = 0; s < state.localPlayerCount; ++s) {
            const int dIdx = state.localDefenseSlot[static_cast<size_t>(s)];
            if (dIdx < 0 || dIdx >= kPlayersPerSide) continue;
            humanDefControlled[static_cast<size_t>(dIdx)] = true;
            const InputState& dIn = inputs[static_cast<size_t>(s)];
            auto& pDef = state.defense[static_cast<size_t>(dIdx)];
            float mx = dIn.moveX;
            float my = dIn.moveY;
            const float ml = std::hypot(mx, my);
            if (ml > 1.0f) { mx /= ml; my /= ml; }
            const bool isPrimary = (dIdx == state.controlledDefenseIndex);
            const bool usingTurbo = dIn.turboHeld && (!isPrimary || state.turboMeter > 1.0f) && ml > 0.1f;
            if (isPrimary) {
                if (usingTurbo) {
                    state.turboMeter = std::max(0.0f, state.turboMeter - 32.0f * dt);
                } else {
                    const float defRegenMult = isIceInVeinsClutchActive(state) ? 1.25f : 1.0f;
                    state.turboMeter = std::min(100.0f, state.turboMeter + 24.0f * defRegenMult * dt);
                }
            }
            if (isPrimary && state.diveTimer > 0.0f) {
                const float dSpd = spec.turboSpeed * 1.35f * defBlitzMult * defFourthMult * defIceMult;
                pDef.vx = state.diveDirX * dSpd;
                pDef.vy = state.diveDirY * dSpd;
            } else {
                const float spd = (usingTurbo ? spec.turboSpeed : spec.baseSpeed) * defBlitzMult * defFourthMult * defIceMult;
                pDef.vx = mx * spd;
                pDef.vy = my * spd;
            }
            pDef.x = clampFieldX(pDef.x + pDef.vx * dt);
            pDef.y = clampFieldY(pDef.y + pDef.vy * dt);
        }

        // AI Offense: routes + QB pocket / throw / scramble
        const float aiWrSpeed = 265.0f;
        for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
            auto& wr = state.offense[i];
            float dirX = 1.0f, dirY = 0.0f;
            getReceiverRouteDir(state.aiSelectedOffensePlay, i, state.playElapsed, dirX, dirY);
            wr.vx = dirX * aiWrSpeed;
            wr.vy = dirY * aiWrSpeed;
            wr.x = clampFieldX(wr.x + wr.vx * dt);
            wr.y = clampFieldY(wr.y + wr.vy * dt);
        }

        if (!state.ball.inFlight && state.ball.carrierIndex == 0) {
            auto& aiQb = state.offense[0];
            state.aiThrowTimer -= dt;
            if (state.aiThrowTimer <= 0.0f) {
                int bestWr = 1;
                float bestScore = -1e9f;
                for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
                    float minDefDist = 1e9f;
                    for (const auto& d : state.defense) {
                        minDefDist = std::min(minDefDist, std::hypot(d.x - state.offense[i].x, d.y - state.offense[i].y));
                    }
                    const float sc = state.offense[i].x * 0.4f + minDefDist;
                    if (sc > bestScore) { bestScore = sc; bestWr = i; }
                }
                const auto& target = state.offense[bestWr];
                const float dx = target.x - aiQb.x;
                const float dy = target.y - aiQb.y;
                const float dist = std::max(1.0f, std::hypot(dx, dy));
                state.ball.inFlight = true;
                state.ball.carrierIndex = -1;
                state.ball.targetReceiver = bestWr;
                state.ball.flightTimer = 0.0f;
                state.ball.maxFlightTime = std::clamp(dist / 640.0f + 0.35f, 0.55f, 1.8f);
                state.ball.vx = (dx / dist) * 640.0f;
                state.ball.vy = (dy / dist) * 640.0f;
                state.ball.z = 16.0f;
                state.ball.vz = std::clamp(0.5f * 560.0f * (dist / 640.0f), 130.0f, 320.0f);
                state.ball.isBulletPass = false;
                emitSfx(state, SfxId::PassThrow);
            } else {
                aiQb.vx = -35.0f;
                aiQb.vy = 0.0f;
                aiQb.x = clampFieldX(aiQb.x + aiQb.vx * dt);
            }
        } else if (!state.ball.inFlight && state.ball.carrierIndex > 0) {
            auto& carrier = state.offense[state.ball.carrierIndex];
            carrier.vx = 270.0f;
            carrier.vy = 0.0f;
            carrier.x = clampFieldX(carrier.x + carrier.vx * dt);
        }

        if (state.ball.inFlight) {
            state.ball.flightTimer += dt;
            state.ball.x += state.ball.vx * dt;
            state.ball.y += state.ball.vy * dt;
            const float baseGravity = isHalftimeChaosActive(state, HalftimeChaosId::LowGravity) ? 340.0f : 560.0f;
            const float gravity = state.ball.isBulletPass ? (baseGravity * 0.50f) : baseGravity;
            state.ball.vz -= gravity * dt;
            state.ball.z = std::max(0.0f, state.ball.z + state.ball.vz * dt);
            // Check user-timed interception or deflection by player-controlled defender
            const auto& pDef = state.defense[state.controlledDefenseIndex];
            const float defReachZ = (pDef.z > 8.0f) ? (pDef.z + 24.0f) : 22.0f;
            if (std::hypot(state.ball.x - pDef.x, state.ball.y - pDef.y) <= 30.0f &&
                state.ball.z <= defReachZ) {
                if (state.defJumpTimer > 0.0f || state.ball.z <= 12.0f) {
                    state.lastPlayWasInterception = true;
                    finishPlay(state, PlayOutcome::FumbleTurnover, xToYard(state.ball.x));
                } else {
                    showCallout(state, "PASS BREAKUP!", 1.1f);
                    emitSfx(state, SfxId::Hit);
                    finishPlay(state, PlayOutcome::Incomplete, state.lineOfScrimmageYards);
                }
                return;
            }
            if (state.ball.targetReceiver >= 1 && state.ball.targetReceiver < static_cast<int>(state.offense.size())) {
                const auto& tw = state.offense[state.ball.targetReceiver];
                if (std::hypot(state.ball.x - tw.x, state.ball.y - tw.y) <= 26.0f) {
                    state.ball.inFlight = false;
                    state.ball.carrierIndex = state.ball.targetReceiver;
                    emitSfx(state, SfxId::Catch);
                }
            }
            if (state.ball.inFlight &&
                (state.ball.x <= kFieldLeftX || state.ball.x >= kFieldRightX ||
                 state.ball.y <= kFieldTopY || state.ball.y >= kFieldBottomY ||
                 state.ball.flightTimer >= state.ball.maxFlightTime)) {
                finishPlay(state, PlayOutcome::Incomplete, state.lineOfScrimmageYards);
                return;
            }
        } else if (state.ball.carrierIndex >= 0) {
            state.ball.x = state.offense[state.ball.carrierIndex].x;
            state.ball.y = state.offense[state.ball.carrierIndex].y;
            if (state.offense[state.ball.carrierIndex].x >= kGoalRightX) {
                finishPlay(state, PlayOutcome::Touchdown, 100.0f);
                return;
            }
        }

        // AI teammates on defense + tackle check for all defenders
        const auto& opp = getTeamSpec(getCurrentOpponentId(state));
        for (int i = 0; i < static_cast<int>(state.defense.size()); ++i) {
            auto& def = state.defense[i];
            if (!humanDefControlled[static_cast<size_t>(i)]) {
                float tx = state.ball.x;
                float ty = state.ball.y;
                if (!state.ball.inFlight && state.ball.carrierIndex == 0 && i > 0) {
                    if (state.selectedDefensePlay == DefensePlayId::Cover2Zone && (i == 3 || i == 4)) {
                        tx = std::max(def.x, state.offense[i].x + 55.0f);
                        ty = state.offense[i].y;
                    } else if (state.selectedDefensePlay != DefensePlayId::AllOutRush) {
                        tx = state.offense[i].x + 28.0f;
                        ty = state.offense[i].y;
                    }
                }
                const float dx = tx - def.x;
                const float dy = ty - def.y;
                const float dist = std::hypot(dx, dy);
                if (dist > 1.0f) {
                    const float aiDefSpd = (i == 0 || state.selectedDefensePlay == DefensePlayId::AllOutRush) ? 255.0f : 235.0f;
                    def.x = clampFieldX(def.x + (dx / dist) * aiDefSpd * dt);
                    def.y = clampFieldY(def.y + (dy / dist) * aiDefSpd * dt);
                }
            }
            if (!state.ball.inFlight && state.ball.carrierIndex >= 0) {
                const auto& carrier = state.offense[state.ball.carrierIndex];
                const float tDist = std::hypot(def.x - carrier.x, def.y - carrier.y);
                float effRad = (i == state.controlledDefenseIndex && state.diveTimer > 0.0f)
                    ? (opp.tackleRadius + 16.0f)
                    : opp.tackleRadius;
                if (humanDefControlled[static_cast<size_t>(i)]) {
                    if (hasRelic(state, RelicId::Blitzkrieg)) effRad += 12.0f;
                    if (hasDuoRelic(state, DuoRelicId::ThunderBlitz)) effRad += 8.0f;
                }
                if (tDist <= effRad) {
                    state.screenShakeTimer = 0.24f;
                    const bool blitzFumble = (humanDefControlled[static_cast<size_t>(i)] &&
                                              hasRelic(state, RelicId::Blitzkrieg) &&
                                              tDist <= opp.tackleRadius * 0.85f);
                    if (humanDefControlled[static_cast<size_t>(i)] && hasRelic(state, RelicId::Blitzkrieg)) {
                        addGamebreakerMeter(state, 10.0f);
                    }
                    if (humanDefControlled[static_cast<size_t>(i)] && hasDuoRelic(state, DuoRelicId::ThunderBlitz)) {
                        state.screenShakeTimer = 0.30f;
                        triggerOffenseShockwaveBlast(state, def.x, def.y, 160.0f, 85.0f, 1.2f, state.ball.carrierIndex);
                    }
                    if ((i == state.controlledDefenseIndex && state.diveTimer > 0.0f) || blitzFumble) {
                        addGamebreakerMeter(state, 22.0f);
                        finishPlay(state, PlayOutcome::FumbleTurnover, xToYard(carrier.x));
                    } else {
                        addGamebreakerMeter(state, 14.0f);
                        finishPlay(state, PlayOutcome::Tackled, xToYard(carrier.x));
                    }
                    return;
                }
            }
        }
        return;
    }

    if (offIn.actionYPressed) {
        if (!activateGamebreaker(state)) {
            activateSignature(state);
        }
    }

    // Passing controls behind LOS, Diving Catch when ball in flight, or Street Runner moves
    const float losX = yardToX(state.lineOfScrimmageYards);
    if (state.ball.inFlight) {
        if (offIn.actionAPressed || offIn.actionXPressed) {
            triggerDiveOrDivingCatch(state, offIn);
        }
    } else if (state.ball.carrierIndex == 0 && state.offense[0].x < losX) {
        if (offIn.actionXPressed) {
            throwPassToReceiver(state, 1, offIn.bulletPassRequested);
        } else if (offIn.actionBPressed) {
            throwPassToReceiver(state, 2, offIn.bulletPassRequested);
        } else if (offIn.actionLBPressed) {
            throwPassToReceiver(state, 3, offIn.bulletPassRequested);
        } else if (offIn.actionAPressed && state.playElapsed > 0.12f) {
            // A passes to whichever eligible receiver (WR1, WR2, TE, RB) is furthest downfield
            int bestWr = 1;
            for (int rIdx = 2; rIdx < kPlayersPerSide; ++rIdx) {
                if (state.offense[rIdx].x > state.offense[bestWr].x) {
                    bestWr = rIdx;
                }
            }
            throwPassToReceiver(state, bestWr, offIn.bulletPassRequested);
        }
    } else if (isCarrierPastScrimmageOrReceiver(state)) {
        if (offIn.actionRBPressed) {
            triggerLateralPitch(state);
        } else if (offIn.actionBPressed) {
            triggerWallJukeOrSpin(state);
        } else if (offIn.actionXPressed) {
            triggerStiffArm(state);
        } else if (offIn.actionLBPressed) {
            triggerHurdle(state);
        } else if (offIn.actionAPressed) {
            triggerDiveOrDivingCatch(state, offIn);
        }
    }

    // Move controlled offensive player
    float mx = offIn.moveX;
    float my = offIn.moveY;
    const float mlen = std::hypot(mx, my);
    if (mlen > 1.0f) {
        mx /= mlen;
        my /= mlen;
    }

    auto& ctrl = state.offense[state.controlledOffenseIndex];
    const bool onFire = hasRelic(state, RelicId::PermanentOnFire);
    const bool noTurboRegen = hasCurse(state, CurseId::GlassCannon);
    const float stadiumTurboMult = getStadiumSpec(state.meta.selectedStadium).turboRegenMult;
    state.wallRunActive = (!state.ball.inFlight && state.ball.carrierIndex >= 0 &&
                           isNearSidelineWall(ctrl) && std::abs(mx) > 0.25f &&
                           (onFire || state.turboMeter > 2.0f));
    const bool usingTurbo = offIn.turboHeld && ((onFire && !noTurboRegen) || state.gamebreakerTimer > 0.0f || state.turboMeter > 1.0f) && mlen > 0.1f;
    if ((onFire && !noTurboRegen) || state.gamebreakerTimer > 0.0f) {
        state.turboMeter = 100.0f;
    } else if (usingTurbo) {
        state.turboMeter = std::max(0.0f, state.turboMeter - 36.0f * dt);
    } else if (state.wallRunActive) {
        state.turboMeter = std::max(0.0f, state.turboMeter - 10.0f * dt);
    } else if (!noTurboRegen) {
        const float iceRegenMult = isIceInVeinsClutchActive(state) ? 1.25f : 1.0f;
        state.turboMeter = std::min(100.0f, state.turboMeter + 22.0f * stadiumTurboMult * iceRegenMult * dt);
    }

    float moveSpeed = usingTurbo ? spec.turboSpeed : spec.baseSpeed;
    if (onFire) {
        moveSpeed *= 1.18f;
    }
    if (state.onFireActive) {
        moveSpeed *= 1.10f;
    }
    if (state.warpInfernoTimer > 0.0f) {
        moveSpeed *= 1.30f;
    }
    if (state.phantomSurgeTimer > 0.0f) {
        moveSpeed *= 1.20f;
    }
    if (hasDuoRelic(state, DuoRelicId::ShockwaveBlitz)) {
        moveSpeed *= 1.12f;
    }
    if (state.playerOnOffense && hasRelic(state, RelicId::FourthDownAssassin) && state.down == kMaxDowns) {
        moveSpeed *= 1.30f;
    }
    if (state.playerOnOffense && hasDuoRelic(state, DuoRelicId::ClutchReaper) && state.down >= 3) {
        moveSpeed *= 1.20f;
    }
    if (state.playerOnOffense && isIceInVeinsClutchActive(state)) {
        moveSpeed *= 1.20f;
    }
    if (hasCurse(state, CurseId::SuddenDeath)) {
        moveSpeed *= 1.25f;
    }
    if (isHalftimeChaosActive(state, HalftimeChaosId::LowGravity)) {
        moveSpeed *= 1.20f;
    }
    if (state.wallRunActive) {
        moveSpeed *= 1.22f;
    }
    if (state.spinTimer > 0.0f) {
        moveSpeed *= hasRelic(state, RelicId::GreasedPig) ? 1.35f : 1.25f;
    }
    if (state.hurdleTimer > 0.0f) {
        moveSpeed *= 1.18f;
    }
    if (state.gamebreakerTimer > 0.0f) {
        moveSpeed *= 1.35f;
    }
    if (state.signatureActiveTimer > 0.0f) {
        if (state.selectedArchetype == ArchetypeId::Speedster ||
            state.selectedArchetype == ArchetypeId::BlitzViper) {
            moveSpeed *= 1.32f;
        } else if (state.selectedArchetype == ArchetypeId::Playmaker) {
            moveSpeed *= 1.18f;
        }
    }

    if (state.wallJukeTimer > 0.0f) {
        const float vaultSpeed = spec.turboSpeed * 1.25f;
        ctrl.vx = state.wallJukeDirX * vaultSpeed;
        ctrl.vy = state.wallJukeDirY * vaultSpeed;
    } else if (!state.divingCatchActive && state.diveTimer > 0.0f) {
        const float diveSpeed = spec.turboSpeed * 1.35f;
        ctrl.vx = state.diveDirX * diveSpeed;
        ctrl.vy = state.diveDirY * diveSpeed;
    } else {
        ctrl.vx = mx * moveSpeed;
        ctrl.vy = my * moveSpeed;
    }
    ctrl.x = clampFieldX(ctrl.x + ctrl.vx * dt);
    ctrl.y = clampFieldY(ctrl.y + ctrl.vy * dt);
    if (state.hurdleTimer > 0.0f) {
        const float hurdleP = 0.15f + 0.85f * (1.0f - state.hurdleTimer / 0.42f);
        ctrl.z = std::sin(hurdleP * 3.14159265f) * 26.0f;
    } else {
        ctrl.z = 0.0f;
    }

    // Bumper Walls / Bumper Turf: carrier sideline bounce boost
    const bool bumperActive = hasRelic(state, RelicId::BumperWalls) ||
                              isHalftimeChaosActive(state, HalftimeChaosId::BumperTurf);
    if (bumperActive) {
        const float boostX = (hasRelic(state, RelicId::BumperWalls) &&
                              isHalftimeChaosActive(state, HalftimeChaosId::BumperTurf))
            ? 38.0f : 28.0f;
        if (ctrl.y <= kFieldTopY + 19.0f) {
            ctrl.y = kFieldTopY + 38.0f;
            ctrl.x = clampFieldX(ctrl.x + boostX);
            state.screenShakeTimer = 0.08f;
            if (hasDuoRelic(state, DuoRelicId::PinballFortress)) {
                state.signatureCooldown = std::max(0.0f, state.signatureCooldown - 0.75f);
            }
        } else if (ctrl.y >= kFieldBottomY - 19.0f) {
            ctrl.y = kFieldBottomY - 38.0f;
            ctrl.x = clampFieldX(ctrl.x + boostX);
            state.screenShakeTimer = 0.08f;
            if (hasDuoRelic(state, DuoRelicId::PinballFortress)) {
                state.signatureCooldown = std::max(0.0f, state.signatureCooldown - 0.75f);
            }
        }
    }

    // Human co-op/versus teammate receivers + AI route running for non-controlled receivers
    std::array<int, kPlayersPerSide> offSlotForIdx{};
    offSlotForIdx.fill(-1);
    for (int s = 0; s < state.localPlayerCount; ++s) {
        const int oIdx = state.localOffenseSlot[static_cast<size_t>(s)];
        if (oIdx >= 0 && oIdx < kPlayersPerSide) {
            offSlotForIdx[static_cast<size_t>(oIdx)] = s;
        }
    }

    float wrSpeed = 275.0f;
    if (state.selectedArchetype == ArchetypeId::Playmaker && state.signatureActiveTimer > 0.0f) {
        wrSpeed *= 1.25f;
    }
    if (isHalftimeChaosActive(state, HalftimeChaosId::LowGravity)) {
        wrSpeed *= 1.15f;
    }
    for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
        auto& wr = state.offense[i];
        if (state.divingCatchActive && i == state.controlledOffenseIndex && state.diveTimer > 0.0f) {
            const float diveCatchSpeed = spec.turboSpeed * 1.25f;
            wr.vx = state.diveDirX * diveCatchSpeed;
            wr.vy = state.diveDirY * diveCatchSpeed;
            wr.x = clampFieldX(wr.x + wr.vx * dt);
            wr.y = clampFieldY(wr.y + wr.vy * dt);
            continue;
        }
        if (i == state.controlledOffenseIndex) continue;
        const int mateSlot = offSlotForIdx[static_cast<size_t>(i)];
        if (mateSlot >= 0) {
            const InputState& mIn = inputs[static_cast<size_t>(mateSlot)];
            float mmx = mIn.moveX;
            float mmy = mIn.moveY;
            const float mml = std::hypot(mmx, mmy);
            if (mml > 0.12f) {
                if (mml > 1.0f) { mmx /= mml; mmy /= mml; }
                const float mateSpd = mIn.turboHeld ? spec.turboSpeed * 0.94f : wrSpeed * 1.05f;
                wr.vx = mmx * mateSpd;
                wr.vy = mmy * mateSpd;
                wr.x = clampFieldX(wr.x + wr.vx * dt);
                wr.y = clampFieldY(wr.y + wr.vy * dt);
                continue;
            }
        }
        float dirX = 1.0f;
        float dirY = 0.0f;
        getReceiverRouteDir(state.selectedOffensePlay, i, state.playElapsed, dirX, dirY);
        wr.vx = dirX * wrSpeed;
        wr.vy = dirY * wrSpeed;
        wr.x = clampFieldX(wr.x + wr.vx * dt);
        wr.y = clampFieldY(wr.y + wr.vy * dt);
    }

    // Update ball
    if (state.ball.inFlight) {
        state.ball.flightTimer += dt;

        // Magnetic Ball: curve in-flight pass toward target receiver
        if (hasRelic(state, RelicId::MagneticBall) && state.ball.targetReceiver >= 1 &&
            state.ball.targetReceiver < static_cast<int>(state.offense.size())) {
            const auto& targetWr = state.offense[state.ball.targetReceiver];
            const float hdx = targetWr.x - state.ball.x;
            const float hdy = targetWr.y - state.ball.y;
            const float hdist = std::hypot(hdx, hdy);
            const float speed = std::hypot(state.ball.vx, state.ball.vy);
            if (hdist > 1.0f && speed > 1.0f) {
                const float desiredVx = (hdx / hdist) * speed;
                const float desiredVy = (hdy / hdist) * speed;
                const float blend = std::min(1.0f, 6.0f * dt);
                state.ball.vx += (desiredVx - state.ball.vx) * blend;
                state.ball.vy += (desiredVy - state.ball.vy) * blend;
            }
        }

        state.ball.x += state.ball.vx * dt;
        state.ball.y += state.ball.vy * dt;
        const float ballGravity = computePassGravity(state, state.ball.isBulletPass);
        state.ball.vz -= ballGravity * dt;
        state.ball.z = std::max(0.0f, state.ball.z + state.ball.vz * dt);

        // Bumper Walls / Bumper Turf: passes bounce off top/bottom sidelines instead of going out of bounds
        if (bumperActive) {
            if (state.ball.y <= kFieldTopY + 8.0f && state.ball.vy < 0.0f) {
                state.ball.y = kFieldTopY + 8.0f;
                state.ball.vy = -state.ball.vy;
                state.ball.maxFlightTime += 0.35f;
            } else if (state.ball.y >= kFieldBottomY - 8.0f && state.ball.vy > 0.0f) {
                state.ball.y = kFieldBottomY - 8.0f;
                state.ball.vy = -state.ball.vy;
                state.ball.maxFlightTime += 0.35f;
            }
        }

        float catchRadius = spec.catchRadius;
        if (state.selectedArchetype == ArchetypeId::Playmaker && state.signatureActiveTimer > 0.0f) {
            catchRadius *= 1.35f;
        }
        if (hasRelic(state, RelicId::MagneticBall)) {
            catchRadius *= 1.65f;
        }
        if (state.playerOnOffense && hasRelic(state, RelicId::FourthDownAssassin) && state.down == kMaxDowns) {
            catchRadius *= 1.25f;
        }
        if (state.playerOnOffense && hasDuoRelic(state, DuoRelicId::ClutchReaper) && state.down >= 3) {
            catchRadius += 25.0f;
        }
        if (hasDuoRelic(state, DuoRelicId::ShockwaveBlitz)) {
            catchRadius *= 1.20f;
        }
        if (isHalftimeChaosActive(state, HalftimeChaosId::LowGravity)) {
            catchRadius *= 1.15f;
        }

        // Check catch by receivers (0..4 so lateral pitches back to QB also work)
        for (int i = 0; i < static_cast<int>(state.offense.size()); ++i) {
            const bool isDivingCatcher = (state.divingCatchActive &&
                                          i == state.controlledOffenseIndex &&
                                          state.diveTimer > 0.0f);
            // Only the intended target (or a diving catcher) gets full catch radius
            const bool isTarget = (i == state.ball.targetReceiver);
            const float baseRadius = isTarget ? catchRadius : 0.0f;
            const float effCatchRadius = isDivingCatcher ? (catchRadius * 1.75f) : baseRadius;
            const float d = std::hypot(state.ball.x - state.offense[i].x,
                                       state.ball.y - state.offense[i].y);
            if (d <= effCatchRadius) {
                state.ball.inFlight = false;
                state.ball.carrierIndex = i;
                state.controlledOffenseIndex = i;
                syncLocalSlotAssignments(state);
                addGamebreakerMeter(state, 15.0f);
                const bool longBomb = ((state.offense[i].x - state.ball.launchX) >= 35.0f * kPixelsPerYard);
                const bool rocketBomb = ((state.offense[i].x - state.ball.launchX) >= 25.0f * kPixelsPerYard);
                if (state.playerOnOffense && hasRelic(state, RelicId::RocketArm) && rocketBomb) {
                    addGamebreakerMeter(state, 10.0f);
                }
                if (state.playerOnOffense && hasDuoRelic(state, DuoRelicId::CryoCannon)) {
                    triggerShockwaveBlast(state, state.offense[i].x, state.offense[i].y, 95.0f, 55.0f, 0.85f);
                    addGamebreakerMeter(state, 10.0f);
                    state.signatureCooldown = std::max(0.0f, state.signatureCooldown - 1.0f);
                }
                emitSfx(state, SfxId::Catch);
                if (isDivingCatcher) {
                    state.divingCatchActive = false;
                    state.diveTimer = 0.0f;
                    state.diveRecoveryTimer = 0.12f;
                    state.screenShakeTimer = 0.12f;
                    showCallout(state, longBomb ? "FROM DOWNTOWN!" : "DIVING CATCH!", 1.2f);
                } else if (longBomb) {
                    showCallout(state, "FROM DOWNTOWN!", 1.3f);
                } else if (hasDuoRelic(state, DuoRelicId::CryoCannon)) {
                    showCallout(state, "CRYO CANNON!", 1.0f);
                }
                break;
            }
        }

        if (state.ball.inFlight) {
            const bool outOfBounds = (state.ball.x <= kFieldLeftX || state.ball.x >= kFieldRightX ||
                                      state.ball.y <= kFieldTopY || state.ball.y >= kFieldBottomY);
            if (outOfBounds || state.ball.flightTimer >= state.ball.maxFlightTime ||
                (state.ball.z <= 0.0f && state.ball.flightTimer > 0.25f)) {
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
        const float goalLineX = hasRelic(state, RelicId::GiantGoalposts) ? yardToX(90.0f) : kGoalRightX;
        if (carrier.x >= goalLineX) {
            finishPlay(state, PlayOutcome::Touchdown, 100.0f);
            return;
        }
    }

    // Defense AI pursuit & coverage + CouchVersus human defense control
    if (isVersus && (defIn.actionBPressed || defIn.actionLBPressed)) {
        int bestIdx = state.controlledDefenseIndex;
        float bestD = 1e9f;
        for (int i = 0; i < static_cast<int>(state.defense.size()); ++i) {
            const float d = std::hypot(state.defense[i].x - state.ball.x, state.defense[i].y - state.ball.y);
            if (d < bestD) {
                bestD = d;
                bestIdx = i;
            }
        }
        state.controlledDefenseIndex = bestIdx;
        syncLocalSlotAssignments(state);
        emitSfx(state, SfxId::MenuMove);
    }

    std::array<int, kPlayersPerSide> defSlotForIdx{};
    defSlotForIdx.fill(-1);
    if (isVersus) {
        for (int s = 0; s < state.localPlayerCount; ++s) {
            const int dIdx = state.localDefenseSlot[static_cast<size_t>(s)];
            if (dIdx >= 0 && dIdx < kPlayersPerSide) {
                defSlotForIdx[static_cast<size_t>(dIdx)] = s;
            }
        }
    }

    const auto& opp = getTeamSpec(getCurrentOpponentId(state));
    const float antiSpamMult = 1.08f + static_cast<float>(std::min(2, std::max(0, state.offensePlayRepeatCount - 1))) * 0.12f;
    const float defBaseSpeed = opp.defenseSpeed * antiSpamMult * (hasCurse(state, CurseId::BloodPact) ? 1.35f : 1.0f);
    const bool bumperTurf = isHalftimeChaosActive(state, HalftimeChaosId::BumperTurf);
    for (int i = 0; i < static_cast<int>(state.defense.size()); ++i) {
        auto& def = state.defense[i];
        if (def.stunTimer > 0.0f) {
            def.stunTimer = std::max(0.0f, def.stunTimer - dt);
            continue;
        }

        const int vDefSlot = defSlotForIdx[static_cast<size_t>(i)];
        bool humanMovedDef = false;
        if (vDefSlot >= 0) {
            const InputState& vdIn = inputs[static_cast<size_t>(vDefSlot)];
            float dmx = vdIn.moveX;
            float dmy = vdIn.moveY;
            const float dml = std::hypot(dmx, dmy);
            const float vDefBlitz = (!state.playerOnOffense && hasRelic(state, RelicId::Blitzkrieg)) ? 1.25f : 1.0f;
            if (dml > 0.10f || vdIn.actionAPressed || vdIn.actionXPressed) {
                humanMovedDef = true;
                if (dml > 1.0f) { dmx /= dml; dmy /= dml; }
                const float vSpd = (vdIn.actionAPressed ? (spec.turboSpeed * 1.28f)
                    : (vdIn.turboHeld ? spec.turboSpeed : spec.baseSpeed)) * vDefBlitz;
                def.vx = dmx * vSpd;
                def.vy = dmy * vSpd;
                def.x = clampFieldX(def.x + def.vx * dt);
                def.y = clampFieldY(def.y + def.vy * dt);
            }
            // In CouchVersus, a human defender can leap/intercept in-flight passes!
            if (state.ball.inFlight) {
                if (vdIn.actionAPressed || vdIn.actionYPressed) {
                    if (state.defJumpCooldown <= 0.0f) {
                        state.defJumpTimer = 0.34f;
                        state.defJumpCooldown = 0.50f;
                    }
                }
                const float reachZ = (def.z > 8.0f) ? (def.z + 24.0f) : 22.0f;
                if (std::hypot(state.ball.x - def.x, state.ball.y - def.y) <= 28.0f &&
                    state.ball.z <= reachZ) {
                    state.lastPlayWasInterception = true;
                    finishPlay(state, PlayOutcome::FumbleTurnover, xToYard(state.ball.x));
                    return;
                }
            }
        }

        if (!humanMovedDef) {
            float tx = state.ball.x;
            float ty = state.ball.y;
            // If ball is still with QB and i > 0, cover assigned WR until QB crosses LOS
            if (!state.ball.inFlight && state.ball.carrierIndex == 0 && i > 0 &&
                state.offense[0].x < yardToX(state.lineOfScrimmageYards)) {
                tx = state.offense[i].x + opp.coverageOffset;
                ty = state.offense[i].y;
            }

            float speed = (i == 0) ? (defBaseSpeed * opp.rushMultiplier) : defBaseSpeed;
            // Trench Blocking: RB/TE near rusher slows pass rush while QB is in pocket
            if (i == 0 && !state.ball.inFlight && state.ball.carrierIndex == 0 &&
                state.offense[0].x < yardToX(state.lineOfScrimmageYards) && state.playElapsed < 1.6f) {
                for (int blk = 3; blk <= 4; ++blk) {
                    if (std::hypot(state.offense[blk].x - def.x, state.offense[blk].y - def.y) < 42.0f) {
                        speed *= 0.28f;
                        break;
                    }
                }
            }
            const float dx = tx - def.x;
            const float dy = ty - def.y;
            const float dist = std::hypot(dx, dy);
            if (dist > 1.0f) {
                def.vx = (dx / dist) * speed;
                def.vy = (dy / dist) * speed;
                def.x = clampFieldX(def.x + def.vx * dt);
                def.y = clampFieldY(def.y + def.vy * dt);
            }
        }

        if (bumperTurf) {
            if (def.y <= kFieldTopY + 19.0f) {
                def.y = kFieldTopY + 40.0f;
                def.stunTimer = std::max(def.stunTimer, 0.6f);
            } else if (def.y >= kFieldBottomY - 19.0f) {
                def.y = kFieldBottomY - 40.0f;
                def.stunTimer = std::max(def.stunTimer, 0.6f);
            }
        }

        // Check tackle on ball carrier
        if (!state.ball.inFlight && state.ball.carrierIndex >= 0) {
            const auto& carrier = state.offense[state.ball.carrierIndex];
            const float tackleDist = std::hypot(def.x - carrier.x, def.y - carrier.y);
            const bool sigEvade = ((state.selectedArchetype == ArchetypeId::Speedster ||
                                    state.selectedArchetype == ArchetypeId::BlitzViper) &&
                                   state.signatureActiveTimer > 0.0f);
            const bool streetEvade = (state.spinTimer > 0.0f || state.wallJukeTimer > 0.0f ||
                                      carrier.z > 8.0f);

            if (carrier.z > 8.0f && tackleDist <= opp.tackleRadius + 10.0f && !state.hurdleBonusAwarded) {
                state.hurdleBonusAwarded = true;
                state.turboMeter = std::min(100.0f, state.turboMeter + 8.0f);
                addGamebreakerMeter(state, 12.0f);
                showCallout(state, "CLEAN HURDLE! +TURBO");
                recordFootballHurdle(state.achievementStore);
            }

            if (state.gamebreakerTimer > 0.0f && !state.gamebreakerShieldUsed &&
                tackleDist <= opp.tackleRadius + 8.0f) {
                state.gamebreakerShieldUsed = true;
                state.screenShakeTimer = 0.24f;
                triggerShockwaveBlast(state, carrier.x, carrier.y, 140.0f, 105.0f, 1.3f);
                showCallout(state, "GAMEBREAKER SHED!", 1.2f);
                emitSfx(state, SfxId::Hit);
                continue;
            }

            if (state.stiffArmTimer > 0.0f && tackleDist <= opp.tackleRadius + 12.0f) {
                const float dxS = def.x - carrier.x;
                const float dyS = def.y - carrier.y;
                const float dS = std::max(0.001f, std::hypot(dxS, dyS));
                def.x = clampFieldX(def.x + (dxS / dS) * 58.0f);
                def.y = clampFieldY(def.y + (dyS / dS) * 58.0f);
                def.stunTimer = std::max(def.stunTimer, 0.90f);
                state.screenShakeTimer = 0.10f;
                addGamebreakerMeter(state, 12.0f);
                continue;
            }

            // Explosive Tackles: first contact per play triggers shockwave blast instead of tackle (2x with ThunderBlitz)
            const int maxExplosiveBlasts = hasDuoRelic(state, DuoRelicId::ThunderBlitz) ? 2 : 1;
            if (!sigEvade && !streetEvade && state.explosiveTackleCountThisPlay < maxExplosiveBlasts &&
                hasRelic(state, RelicId::ExplosiveTackles) &&
                tackleDist <= opp.tackleRadius * 1.6f) {
                state.explosiveTackleUsedThisPlay = true;
                state.explosiveTackleCountThisPlay += 1;
                state.screenShakeTimer = 0.28f;
                const float blastRadius = hasDuoRelic(state, DuoRelicId::ShockwaveBlitz) ? 190.0f : 130.0f;
                triggerShockwaveBlast(state, carrier.x, carrier.y, blastRadius, 110.0f, 1.4f);
                continue;
            }

            // Greased Pig: slip first tackle per play (2x with PhantomChain)
            const int maxGreasedSlips = hasDuoRelic(state, DuoRelicId::PhantomChain) ? 2 : 1;
            if (!sigEvade && !streetEvade && state.playerOnOffense &&
                state.greasedSlipsUsedThisPlay < maxGreasedSlips &&
                hasRelic(state, RelicId::GreasedPig) &&
                tackleDist <= opp.tackleRadius) {
                state.greasedSlipsUsedThisPlay += 1;
                const float dxG = def.x - carrier.x;
                const float dyG = def.y - carrier.y;
                const float dG = std::max(0.001f, std::hypot(dxG, dyG));
                def.x = clampFieldX(def.x + (dxG / dG) * 52.0f);
                def.y = clampFieldY(def.y + (dyG / dG) * 52.0f);
                def.stunTimer = std::max(def.stunTimer, 0.85f);
                if (hasDuoRelic(state, DuoRelicId::PhantomChain)) {
                    state.phantomSurgeTimer = 1.8f;
                }
                addGamebreakerMeter(state, 10.0f);
                state.screenShakeTimer = 0.12f;
                showCallout(state, "GREASED PIG SLIP!", 0.9f);
                emitSfx(state, SfxId::LateralPitch);
                continue;
            }

            const float vsBlitzExtra = (vDefSlot >= 0 && !state.playerOnOffense && hasRelic(state, RelicId::Blitzkrieg)) ? 12.0f : 0.0f;
            if (!sigEvade && !streetEvade && tackleDist <= opp.tackleRadius + vsBlitzExtra) {
                state.screenShakeTimer = 0.22f;
                const bool vsBlitzFumble = (vDefSlot >= 0 && !state.playerOnOffense &&
                                            hasRelic(state, RelicId::Blitzkrieg) &&
                                            tackleDist <= opp.tackleRadius * 0.85f);
                if (vDefSlot >= 0 && !state.playerOnOffense && hasDuoRelic(state, DuoRelicId::ThunderBlitz)) {
                    triggerOffenseShockwaveBlast(state, def.x, def.y, 160.0f, 85.0f, 1.2f, state.ball.carrierIndex);
                }
                if (vsBlitzFumble || shouldTackleForceFumble(state, opp, tackleDist)) {
                    finishPlay(state, PlayOutcome::FumbleTurnover, xToYard(carrier.x));
                } else {
                    finishPlay(state, PlayOutcome::Tackled, xToYard(carrier.x));
                }
                return;
            }
        }
    }
}

inline void stepGame(GameState& state, const InputState& rawInput, float dt) {
    const std::array<InputState, kMaxLocalPlayers> inputs{rawInput, {}, {}, {}};
    stepGame(state, inputs, dt);
}

} // namespace blitz
