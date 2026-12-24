#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <deque>
#include <fstream>
#include <sstream>
#include <string>

namespace blitz {

enum class FootballAchievementId : uint8_t {
    FirstTouchdown = 0,
    OnFireStreak = 1,
    LateHitEnforcer = 2,
    AirBlitzHurdle = 3,
    TournamentChampion = 4,
    Count = 5
};

struct FootballAchievementSpec {
    FootballAchievementId id;
    const char* key;
    const char* title;
    const char* subtitle;
    int targetCount;
};

inline constexpr std::array<FootballAchievementSpec, 5> kFootballAchievements{{
    {
        FootballAchievementId::FirstTouchdown,
        "first_touchdown",
        "FIRST BLOOD",
        "SCORE YOUR FIRST TOUCHDOWN",
        1
    },
    {
        FootballAchievementId::OnFireStreak,
        "on_fire_streak",
        "ON FIRE!",
        "TRIGGER AN ON-FIRE COMBO",
        1
    },
    {
        FootballAchievementId::LateHitEnforcer,
        "late_hit_enforcer",
        "NO FLAGS!",
        "DELIVER 5 LATE HITS",
        5
    },
    {
        FootballAchievementId::AirBlitzHurdle,
        "air_blitz_hurdle",
        "AIR BLITZ",
        "HURDLE OVER A DEFENDER",
        1
    },
    {
        FootballAchievementId::TournamentChampion,
        "tournament_champion",
        "GRIDIRON CHAMP",
        "WIN A 4-ROUND TOURNAMENT",
        1
    }
}};

inline const FootballAchievementSpec& getFootballAchievementSpec(FootballAchievementId id) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= kFootballAchievements.size()) {
        return kFootballAchievements[0];
    }
    return kFootballAchievements[idx];
}

struct AchievementProgressEntry {
    bool unlocked = false;
    int64_t unlockedAtEpoch = 0;
};

struct AchievementToast {
    FootballAchievementId id = FootballAchievementId::FirstTouchdown;
    std::string title{};
    std::string subtitle{};
    float timer = 0.0f;
    float duration = 3.5f;
};

struct AchievementStore {
    int version = 1;
    int touchdowns = 0;
    int onFireStreaks = 0;
    int lateHits = 0;
    int hurdles = 0;
    int tournamentWins = 0;
    std::array<AchievementProgressEntry, static_cast<size_t>(FootballAchievementId::Count)> entries{};
    std::deque<AchievementToast> toastQueue{};
    bool dirty = false;
};

inline bool hasFootballAchievement(const AchievementStore& store, FootballAchievementId id) {
    const auto idx = static_cast<size_t>(id);
    return idx < store.entries.size() && store.entries[idx].unlocked;
}

inline int countUnlockedFootballAchievements(const AchievementStore& store) {
    int count = 0;
    for (const auto& entry : store.entries) {
        if (entry.unlocked) {
            ++count;
        }
    }
    return count;
}

inline int64_t currentUnixEpochSeconds() {
    const std::time_t now = std::time(nullptr);
    return (now > 0) ? static_cast<int64_t>(now) : 0;
}

inline bool unlockFootballAchievement(AchievementStore& store,
                                      FootballAchievementId id,
                                      int64_t nowEpoch = 0) {
    const auto idx = static_cast<size_t>(id);
    if (idx >= store.entries.size() || store.entries[idx].unlocked) {
        return false;
    }

    const auto& spec = getFootballAchievementSpec(id);
    store.entries[idx].unlocked = true;
    store.entries[idx].unlockedAtEpoch = (nowEpoch > 0) ? nowEpoch : currentUnixEpochSeconds();
    store.dirty = true;

    AchievementToast toast{};
    toast.id = id;
    toast.title = spec.title;
    toast.subtitle = spec.subtitle;
    toast.duration = 3.5f;
    toast.timer = toast.duration;
    store.toastQueue.push_back(std::move(toast));
    return true;
}

inline bool evaluateFootballAchievements(AchievementStore& store, int64_t nowEpoch = 0) {
    bool anyUnlocked = false;
    if (store.touchdowns >= getFootballAchievementSpec(FootballAchievementId::FirstTouchdown).targetCount) {
        anyUnlocked |= unlockFootballAchievement(store, FootballAchievementId::FirstTouchdown, nowEpoch);
    }
    if (store.onFireStreaks >= getFootballAchievementSpec(FootballAchievementId::OnFireStreak).targetCount) {
        anyUnlocked |= unlockFootballAchievement(store, FootballAchievementId::OnFireStreak, nowEpoch);
    }
    if (store.lateHits >= getFootballAchievementSpec(FootballAchievementId::LateHitEnforcer).targetCount) {
        anyUnlocked |= unlockFootballAchievement(store, FootballAchievementId::LateHitEnforcer, nowEpoch);
    }
    if (store.hurdles >= getFootballAchievementSpec(FootballAchievementId::AirBlitzHurdle).targetCount) {
        anyUnlocked |= unlockFootballAchievement(store, FootballAchievementId::AirBlitzHurdle, nowEpoch);
    }
    if (store.tournamentWins >= getFootballAchievementSpec(FootballAchievementId::TournamentChampion).targetCount) {
        anyUnlocked |= unlockFootballAchievement(store, FootballAchievementId::TournamentChampion, nowEpoch);
    }
    return anyUnlocked;
}

inline bool recordFootballTouchdown(AchievementStore& store, int64_t nowEpoch = 0) {
    store.touchdowns += 1;
    store.dirty = true;
    return evaluateFootballAchievements(store, nowEpoch);
}

inline bool recordFootballOnFireStreak(AchievementStore& store, int64_t nowEpoch = 0) {
    store.onFireStreaks += 1;
    store.dirty = true;
    return evaluateFootballAchievements(store, nowEpoch);
}

inline bool recordFootballLateHit(AchievementStore& store, int64_t nowEpoch = 0) {
    store.lateHits += 1;
    store.dirty = true;
    return evaluateFootballAchievements(store, nowEpoch);
}

inline bool recordFootballHurdle(AchievementStore& store, int64_t nowEpoch = 0) {
    store.hurdles += 1;
    store.dirty = true;
    return evaluateFootballAchievements(store, nowEpoch);
}

inline bool recordFootballTournamentWin(AchievementStore& store, int64_t nowEpoch = 0) {
    store.tournamentWins += 1;
    store.dirty = true;
    return evaluateFootballAchievements(store, nowEpoch);
}

inline void stepAchievementToasts(AchievementStore& store, float dt) {
    if (dt <= 0.0f || store.toastQueue.empty()) {
        return;
    }
    store.toastQueue.front().timer -= dt;
    while (!store.toastQueue.empty() && store.toastQueue.front().timer <= 0.0f) {
        store.toastQueue.pop_front();
    }
}

inline std::string serializeAchievementsJson(const AchievementStore& store) {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"version\": " << store.version << ",\n";
    oss << "  \"stats\": {\n";
    oss << "    \"touchdowns\": " << store.touchdowns << ",\n";
    oss << "    \"onFireStreaks\": " << store.onFireStreaks << ",\n";
    oss << "    \"lateHits\": " << store.lateHits << ",\n";
    oss << "    \"hurdles\": " << store.hurdles << ",\n";
    oss << "    \"tournamentWins\": " << store.tournamentWins << "\n";
    oss << "  },\n";
    oss << "  \"achievements\": {\n";
    for (size_t i = 0; i < kFootballAchievements.size(); ++i) {
        const auto& spec = kFootballAchievements[i];
        const auto& entry = store.entries[i];
        oss << "    \"" << spec.key << "\": { \"unlocked\": "
            << (entry.unlocked ? "true" : "false")
            << ", \"unlockedAt\": " << entry.unlockedAtEpoch << " }";
        if (i + 1 < kFootballAchievements.size()) {
            oss << ",";
        }
        oss << "\n";
    }
    oss << "  }\n";
    oss << "}\n";
    return oss.str();
}

namespace detail {

inline bool extractJsonObjectSlice(const std::string& json,
                                   const std::string& key,
                                   std::string& outSlice) {
    const std::string quotedKey = "\"" + key + "\"";
    const size_t keyPos = json.find(quotedKey);
    if (keyPos == std::string::npos) return false;
    const size_t braceStart = json.find('{', keyPos + quotedKey.size());
    if (braceStart == std::string::npos) return false;

    int depth = 0;
    bool inString = false;
    for (size_t i = braceStart; i < json.size(); ++i) {
        const char ch = json[i];
        if (ch == '"' && (i == 0 || json[i - 1] != '\\')) {
            inString = !inString;
            continue;
        }
        if (inString) continue;
        if (ch == '{') {
            ++depth;
        } else if (ch == '}') {
            --depth;
            if (depth == 0) {
                outSlice = json.substr(braceStart, i - braceStart + 1);
                return true;
            }
        }
    }
    return false;
}

inline bool extractJsonInt64(const std::string& slice, const std::string& key, int64_t& outVal) {
    const std::string quotedKey = "\"" + key + "\"";
    const size_t keyPos = slice.find(quotedKey);
    if (keyPos == std::string::npos) return false;
    const size_t colonPos = slice.find(':', keyPos + quotedKey.size());
    if (colonPos == std::string::npos) return false;

    size_t pos = colonPos + 1;
    while (pos < slice.size() && std::isspace(static_cast<unsigned char>(slice[pos]))) {
        ++pos;
    }
    if (pos >= slice.size()) return false;

    size_t endPos = pos;
    if (slice[endPos] == '-') ++endPos;
    while (endPos < slice.size() && std::isdigit(static_cast<unsigned char>(slice[endPos]))) {
        ++endPos;
    }
    if (endPos == pos || (endPos == pos + 1 && slice[pos] == '-')) return false;

    try {
        outVal = std::stoll(slice.substr(pos, endPos - pos));
        return true;
    } catch (...) {
        return false;
    }
}

inline bool extractJsonBool(const std::string& slice, const std::string& key, bool& outVal) {
    const std::string quotedKey = "\"" + key + "\"";
    const size_t keyPos = slice.find(quotedKey);
    if (keyPos == std::string::npos) return false;
    const size_t colonPos = slice.find(':', keyPos + quotedKey.size());
    if (colonPos == std::string::npos) return false;

    size_t pos = colonPos + 1;
    while (pos < slice.size() && std::isspace(static_cast<unsigned char>(slice[pos]))) {
        ++pos;
    }
    if (slice.compare(pos, 4, "true") == 0) {
        outVal = true;
        return true;
    }
    if (slice.compare(pos, 5, "false") == 0) {
        outVal = false;
        return true;
    }
    return false;
}

} // namespace detail

inline bool deserializeAchievementsJson(const std::string& json, AchievementStore& outStore) {
    if (json.find('{') == std::string::npos || json.find('}') == std::string::npos) {
        return false;
    }

    AchievementStore parsed{};
    bool sawAnyField = false;

    int64_t ver = 1;
    if (detail::extractJsonInt64(json, "version", ver)) {
        parsed.version = static_cast<int>(std::max<int64_t>(1, ver));
        sawAnyField = true;
    }

    std::string statsSlice;
    if (detail::extractJsonObjectSlice(json, "stats", statsSlice)) {
        int64_t val = 0;
        if (detail::extractJsonInt64(statsSlice, "touchdowns", val)) {
            parsed.touchdowns = static_cast<int>(std::max<int64_t>(0, val));
            sawAnyField = true;
        }
        if (detail::extractJsonInt64(statsSlice, "onFireStreaks", val)) {
            parsed.onFireStreaks = static_cast<int>(std::max<int64_t>(0, val));
            sawAnyField = true;
        }
        if (detail::extractJsonInt64(statsSlice, "lateHits", val)) {
            parsed.lateHits = static_cast<int>(std::max<int64_t>(0, val));
            sawAnyField = true;
        }
        if (detail::extractJsonInt64(statsSlice, "hurdles", val)) {
            parsed.hurdles = static_cast<int>(std::max<int64_t>(0, val));
            sawAnyField = true;
        }
        if (detail::extractJsonInt64(statsSlice, "tournamentWins", val)) {
            parsed.tournamentWins = static_cast<int>(std::max<int64_t>(0, val));
            sawAnyField = true;
        }
    }

    std::string achievementsSlice;
    if (detail::extractJsonObjectSlice(json, "achievements", achievementsSlice)) {
        for (size_t i = 0; i < kFootballAchievements.size(); ++i) {
            std::string entrySlice;
            if (!detail::extractJsonObjectSlice(achievementsSlice, kFootballAchievements[i].key, entrySlice)) {
                continue;
            }
            bool unlocked = false;
            int64_t unlockedAt = 0;
            if (detail::extractJsonBool(entrySlice, "unlocked", unlocked)) {
                parsed.entries[i].unlocked = unlocked;
                sawAnyField = true;
            }
            if (detail::extractJsonInt64(entrySlice, "unlockedAt", unlockedAt)) {
                parsed.entries[i].unlockedAtEpoch = std::max<int64_t>(0, unlockedAt);
                sawAnyField = true;
            }
        }
    }

    if (!sawAnyField) {
        return false;
    }

    parsed.dirty = false;
    outStore = std::move(parsed);
    return true;
}

inline bool saveAchievementsJsonToFile(const AchievementStore& store, const std::string& filePath) {
    if (filePath.empty()) return false;
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) return false;
    out << serializeAchievementsJson(store);
    return out.good();
}

inline bool loadAchievementsJsonFromFile(const std::string& filePath, AchievementStore& outStore) {
    if (filePath.empty()) return false;
    std::ifstream in(filePath);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    return deserializeAchievementsJson(ss.str(), outStore);
}

} // namespace blitz
