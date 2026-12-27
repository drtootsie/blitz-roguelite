#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif

#include "blitz_core.hpp"
#include "blitz_audio.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

// Compact 5x7 bitmap font for uppercase arcade HUD & draft cards (no SDL_ttf dependency)
struct Glyph5x7 {
    char ch;
    uint8_t rows[7];
};

constexpr std::array<Glyph5x7, 49> kFont5x7{{
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x04}},
    {'&', {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}},
    {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
    {',', {0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08}},
    {'%', {0x19, 0x1A, 0x02, 0x04, 0x08, 0x0B, 0x13}},
    {'=', {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}}
}};

const uint8_t* findGlyph(char c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    for (const auto& g : kFont5x7) {
        if (g.ch == c) return g.rows;
    }
    return kFont5x7[0].rows;
}

void drawText(SDL_Renderer* r, int x, int y, int scale, const char* text,
              uint8_t cr, uint8_t cg, uint8_t cb) {
    SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
    int cx = x;
    for (const char* p = text; *p != '\0'; ++p) {
        const uint8_t* rows = findGlyph(*p);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((rows[row] >> (4 - col)) & 1) {
                    SDL_Rect px{cx + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(r, &px);
                }
            }
        }
        cx += 6 * scale;
    }
}

void drawStatBar(SDL_Renderer* r, int x, int y, int w, int h, float ratio,
                 uint8_t cr, uint8_t cg, uint8_t cb) {
    SDL_Rect bg{x, y, w, h};
    SDL_SetRenderDrawColor(r, 30, 41, 59, 255);
    SDL_RenderFillRect(r, &bg);
    const int fillW = static_cast<int>(w * std::clamp(ratio, 0.0f, 1.0f));
    if (fillW > 0) {
        SDL_Rect fg{x, y, fillW, h};
        SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
        SDL_RenderFillRect(r, &fg);
    }
}

void renderDraftScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    drawText(r, 320, 34, 4, "BLITZ ROGUELITE", 250, 204, 21);
    drawText(r, 345, 80, 2, "CAPTAIN & ARCHETYPE DRAFT", 148, 163, 184);

    std::vector<blitz::ArchetypeId> unlocked;
    for (const auto& spec : blitz::kArchetypes) {
        if (blitz::isCaptainUnlocked(state.meta, spec.id)) {
            unlocked.push_back(spec.id);
        }
    }
    const int count = static_cast<int>(unlocked.size());
    const int cardW = (count <= 4) ? 268 : ((count == 5) ? 224 : 192);
    const int cardH = 410;
    const int gap = (count <= 4) ? 24 : ((count == 5) ? 18 : 14);
    const int startX = (1280 - (count * cardW + (count - 1) * gap)) / 2;
    const int cardY = 128;

    for (int idx = 0; idx < count; ++idx) {
        const auto& spec = blitz::getArchetypeSpec(unlocked[static_cast<size_t>(idx)]);
        const bool selected = (state.selectedArchetype == spec.id);
        const int cx = startX + idx * (cardW + gap);

        SDL_Rect card{cx, cardY, cardW, cardH};
        SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
        SDL_RenderFillRect(r, &card);

        if (selected) {
            SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
            SDL_Rect border1{cx - 3, cardY - 3, cardW + 6, cardH + 6};
            SDL_RenderDrawRect(r, &border1);
            SDL_Rect border2{cx - 2, cardY - 2, cardW + 4, cardH + 4};
            SDL_RenderDrawRect(r, &border2);
        } else {
            SDL_SetRenderDrawColor(r, 51, 65, 85, 255);
            SDL_RenderDrawRect(r, &card);
        }

        // Captain emblem
        SDL_Rect emblem{cx + 14, cardY + 18, 34, 34};
        SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
        SDL_RenderFillRect(r, &emblem);

        drawText(r, cx + 56, cardY + 22, (count <= 4) ? 2 : 1, spec.roleTag, 148, 163, 184);
        drawText(r, cx + 14, cardY + 68, (count <= 4) ? 3 : 2, spec.name, spec.r, spec.g, spec.b);

        // Stat bars
        const int barW = cardW - 88;
        drawText(r, cx + 14, cardY + 116, 2, "SPD", 226, 232, 240);
        drawStatBar(r, cx + 68, cardY + 118, barW, 12, spec.turboSpeed / 560.0f, spec.r, spec.g, spec.b);

        drawText(r, cx + 14, cardY + 150, 2, "PAS", 226, 232, 240);
        drawStatBar(r, cx + 68, cardY + 152, barW, 12, spec.passSpeed / 950.0f, spec.r, spec.g, spec.b);

        drawText(r, cx + 14, cardY + 184, 2, "HIT", 226, 232, 240);
        drawStatBar(r, cx + 68, cardY + 186, barW, 12, spec.tackleForce / 1.7f, spec.r, spec.g, spec.b);

        drawText(r, cx + 14, cardY + 218, 2, "CAT", 226, 232, 240);
        drawStatBar(r, cx + 68, cardY + 220, barW, 12, spec.catchRadius / 44.0f, spec.r, spec.g, spec.b);

        // Signature box
        SDL_Rect sigBox{cx + 12, cardY + 266, cardW - 24, 124};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
        SDL_RenderFillRect(r, &sigBox);
        drawText(r, cx + 20, cardY + 278, (count <= 4) ? 2 : 1, "SIGNATURE (Y):", 250, 204, 21);
        drawText(r, cx + 20, cardY + 306, (count <= 4) ? 2 : 1, spec.signatureName, spec.r, spec.g, spec.b);
        drawText(r, cx + 20, cardY + 338, 1, spec.signatureDesc, 203, 213, 225);
    }

    const auto& stadium = blitz::getStadiumSpec(state.meta.selectedStadium);
    const char* startRelicName = (state.meta.equippedStartingRelic >= 0)
        ? blitz::getRelicSpec(static_cast<blitz::RelicId>(state.meta.equippedStartingRelic)).name
        : "NONE";
    char metaBuf[160];
    std::snprintf(metaBuf, sizeof(metaBuf), "TOKENS: %d   STADIUM: %s   START RELIC: %s   TROPHIES: %d/3",
                  state.meta.trophyTokens, stadium.name, startRelicName,
                  blitz::countUnlockedAchievements(state.meta));
    drawText(r, 80, 566, 2, metaBuf, 250, 204, 21);

    drawText(r, 110, 610, 2, "D-PAD: PICK   A/SPACE: PLAY   X/J: LOCKER ROOM   Y/L: ACHIEVEMENTS", 226, 232, 240);
    drawText(r, 145, 646, 2, "5V5: X/B/LB/A PASS   RB TURBO   Y SIG   RUN: B WALL-JUKE/SPIN  X STIFF  LB HURDLE", 148, 163, 184);
}

void renderLockerRoomScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    drawText(r, 40, 26, 3, "LOCKER ROOM META-SHOP", 250, 204, 21);
    char tokBuf[64];
    std::snprintf(tokBuf, sizeof(tokBuf), "TROPHY TOKENS: %d", state.meta.trophyTokens);
    drawText(r, 860, 32, 2, tokBuf, 74, 222, 128);

    constexpr std::array<const char*, 4> kTabs{{
        "1. CAPTAINS",
        "2. STADIUMS",
        "3. START RELICS",
        "4. ACHIEVEMENTS"
    }};
    for (int i = 0; i < 4; ++i) {
        const bool activeTab = (static_cast<int>(state.lockerCategory) == i);
        const int tx = 40 + i * 304;
        SDL_Rect tab{tx, 76, 288, 38};
        SDL_SetRenderDrawColor(r, activeTab ? 30 : 20, activeTab ? 58 : 28, activeTab ? 138 : 45, 255);
        SDL_RenderFillRect(r, &tab);
        SDL_SetRenderDrawColor(r, activeTab ? 250 : 71, activeTab ? 204 : 85, activeTab ? 21 : 105, 255);
        SDL_RenderDrawRect(r, &tab);
        drawText(r, tx + 20, 88, 2, kTabs[static_cast<size_t>(i)],
                 activeTab ? 250 : 203, activeTab ? 204 : 213, activeTab ? 21 : 225);
    }

    if (state.lockerCategory == blitz::LockerCategory::Captains) {
        const int count = static_cast<int>(blitz::kArchetypes.size());
        const int cardW = 192;
        const int cardH = 410;
        const int gap = 14;
        const int startX = (1280 - (count * cardW + (count - 1) * gap)) / 2;
        const int cardY = 144;

        for (int i = 0; i < count; ++i) {
            const auto& spec = blitz::kArchetypes[static_cast<size_t>(i)];
            const bool selected = (state.lockerCursor == i);
            const bool unlocked = blitz::isCaptainUnlocked(state.meta, spec.id);
            const bool equipped = (state.selectedArchetype == spec.id);
            const int cx = startX + i * (cardW + gap);

            SDL_Rect card{cx, cardY, cardW, cardH};
            SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
            SDL_RenderFillRect(r, &card);
            SDL_SetRenderDrawColor(r, selected ? spec.r : 51, selected ? spec.g : 65, selected ? spec.b : 85, 255);
            SDL_RenderDrawRect(r, &card);

            SDL_Rect emblem{cx + 14, cardY + 18, 32, 32};
            SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
            SDL_RenderFillRect(r, &emblem);
            drawText(r, cx + 54, cardY + 26, 1, spec.roleTag, 148, 163, 184);
            drawText(r, cx + 14, cardY + 64, 2, spec.name, spec.r, spec.g, spec.b);

            drawText(r, cx + 14, cardY + 108, 1, "SPD", 226, 232, 240);
            drawStatBar(r, cx + 52, cardY + 108, cardW - 68, 10, spec.turboSpeed / 560.0f, spec.r, spec.g, spec.b);
            drawText(r, cx + 14, cardY + 132, 1, "PAS", 226, 232, 240);
            drawStatBar(r, cx + 52, cardY + 132, cardW - 68, 10, spec.passSpeed / 950.0f, spec.r, spec.g, spec.b);
            drawText(r, cx + 14, cardY + 156, 1, "HIT", 226, 232, 240);
            drawStatBar(r, cx + 52, cardY + 156, cardW - 68, 10, spec.tackleForce / 1.7f, spec.r, spec.g, spec.b);

            drawText(r, cx + 14, cardY + 196, 1, "SIG:", 250, 204, 21);
            drawText(r, cx + 14, cardY + 216, 1, spec.signatureName, spec.r, spec.g, spec.b);
            drawText(r, cx + 14, cardY + 240, 1, spec.signatureDesc, 203, 213, 225);

            SDL_Rect badge{cx + 14, cardY + 340, cardW - 28, 46};
            if (equipped) {
                SDL_SetRenderDrawColor(r, 20, 83, 45, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 38, cardY + 356, 2, "EQUIPPED", 74, 222, 128);
            } else if (unlocked) {
                SDL_SetRenderDrawColor(r, 30, 58, 138, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 38, cardY + 356, 2, "UNLOCKED", 147, 197, 253);
            } else {
                const bool afford = state.meta.trophyTokens >= spec.unlockCost;
                SDL_SetRenderDrawColor(r, afford ? 120 : 51, afford ? 53 : 65, afford ? 15 : 85, 255);
                SDL_RenderFillRect(r, &badge);
                char costBuf[32];
                std::snprintf(costBuf, sizeof(costBuf), "BUY: %d TOK", spec.unlockCost);
                drawText(r, cx + 24, cardY + 356, 2, costBuf, afford ? 250 : 148, afford ? 204 : 163, afford ? 21 : 184);
            }
        }
    } else if (state.lockerCategory == blitz::LockerCategory::Stadiums) {
        const int count = static_cast<int>(blitz::kStadiums.size());
        const int cardW = 276;
        const int cardH = 400;
        const int gap = 24;
        const int startX = (1280 - (count * cardW + (count - 1) * gap)) / 2;
        const int cardY = 148;

        for (int i = 0; i < count; ++i) {
            const auto& stad = blitz::kStadiums[static_cast<size_t>(i)];
            const bool selected = (state.lockerCursor == i);
            const bool unlocked = blitz::isStadiumUnlocked(state.meta, stad.id);
            const bool equipped = (state.meta.selectedStadium == stad.id);
            const int cx = startX + i * (cardW + gap);

            SDL_Rect card{cx, cardY, cardW, cardH};
            SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
            SDL_RenderFillRect(r, &card);
            SDL_SetRenderDrawColor(r, selected ? 250 : 51, selected ? 204 : 65, selected ? 21 : 85, 255);
            SDL_RenderDrawRect(r, &card);

            // Mini turf preview
            SDL_Rect ezL{cx + 20, cardY + 24, 34, 96};
            SDL_SetRenderDrawColor(r, stad.ezLeftR, stad.ezLeftG, stad.ezLeftB, 255);
            SDL_RenderFillRect(r, &ezL);
            SDL_Rect turf{cx + 54, cardY + 24, cardW - 108, 96};
            SDL_SetRenderDrawColor(r, stad.turfR, stad.turfG, stad.turfB, 255);
            SDL_RenderFillRect(r, &turf);
            SDL_Rect ezR{cx + cardW - 54, cardY + 24, 34, 96};
            SDL_SetRenderDrawColor(r, stad.ezRightR, stad.ezRightG, stad.ezRightB, 255);
            SDL_RenderFillRect(r, &ezR);
            SDL_SetRenderDrawColor(r, stad.lineR, stad.lineG, stad.lineB, 255);
            SDL_RenderDrawLine(r, cx + cardW / 2, cardY + 24, cx + cardW / 2, cardY + 120);

            drawText(r, cx + 20, cardY + 144, 2, stad.name, 248, 250, 252);
            drawText(r, cx + 20, cardY + 188, 1, stad.perkDesc, 148, 163, 184);

            SDL_Rect badge{cx + 20, cardY + 324, cardW - 40, 48};
            if (equipped) {
                SDL_SetRenderDrawColor(r, 20, 83, 45, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 70, cardY + 340, 2, "EQUIPPED", 74, 222, 128);
            } else if (unlocked) {
                SDL_SetRenderDrawColor(r, 30, 58, 138, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 48, cardY + 340, 2, "A: EQUIP", 147, 197, 253);
            } else {
                const bool afford = state.meta.trophyTokens >= stad.unlockCost;
                SDL_SetRenderDrawColor(r, afford ? 120 : 51, afford ? 53 : 65, afford ? 15 : 85, 255);
                SDL_RenderFillRect(r, &badge);
                char costBuf[32];
                std::snprintf(costBuf, sizeof(costBuf), "BUY: %d TOK", stad.unlockCost);
                drawText(r, cx + 48, cardY + 340, 2, costBuf, afford ? 250 : 148, afford ? 204 : 163, afford ? 21 : 184);
            }
        }
    } else if (state.lockerCategory == blitz::LockerCategory::StartingRelics) {
        const int count = static_cast<int>(blitz::kRelics.size());
        const int cols = 6;
        const int cardW = 192;
        const int cardH = 194;
        const int gapX = 14;
        const int gapY = 12;
        const int startX = (1280 - (cols * cardW + (cols - 1) * gapX)) / 2;
        const int startY = 142;

        for (int i = 0; i < count; ++i) {
            const auto& rel = blitz::kRelics[static_cast<size_t>(i)];
            const bool selected = (state.lockerCursor == i);
            const bool unlocked = blitz::isStartingRelicUnlocked(state.meta, rel.id);
            const bool equipped = (state.meta.equippedStartingRelic == i);
            const int cost = blitz::getStartingRelicCost(rel.id);
            const int col = i % cols;
            const int row = i / cols;
            const int cx = startX + col * (cardW + gapX);
            const int cardY = startY + row * (cardH + gapY);

            SDL_Rect card{cx, cardY, cardW, cardH};
            SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
            SDL_RenderFillRect(r, &card);
            SDL_SetRenderDrawColor(r, selected ? rel.r : 51, selected ? rel.g : 65, selected ? rel.b : 85, 255);
            SDL_RenderDrawRect(r, &card);

            SDL_Rect emblem{cx + 12, cardY + 12, 24, 24};
            SDL_SetRenderDrawColor(r, rel.r, rel.g, rel.b, 255);
            SDL_RenderFillRect(r, &emblem);
            drawText(r, cx + 42, cardY + 16, 1, rel.shortTag, 148, 163, 184);
            drawText(r, cx + 12, cardY + 46, 1, rel.name, rel.r, rel.g, rel.b);
            drawText(r, cx + 12, cardY + 74, 1, rel.descLine1, 226, 232, 240);
            drawText(r, cx + 12, cardY + 96, 1, rel.descLine2, 203, 213, 225);

            SDL_Rect badge{cx + 12, cardY + 144, cardW - 24, 36};
            if (equipped) {
                SDL_SetRenderDrawColor(r, 20, 83, 45, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 38, cardY + 154, 2, "EQUIPPED", 74, 222, 128);
            } else if (unlocked) {
                SDL_SetRenderDrawColor(r, 30, 58, 138, 255);
                SDL_RenderFillRect(r, &badge);
                drawText(r, cx + 38, cardY + 154, 2, "A: EQUIP", 147, 197, 253);
            } else {
                const bool afford = state.meta.trophyTokens >= cost;
                SDL_SetRenderDrawColor(r, afford ? 120 : 51, afford ? 53 : 65, afford ? 15 : 85, 255);
                SDL_RenderFillRect(r, &badge);
                char costBuf[32];
                std::snprintf(costBuf, sizeof(costBuf), "BUY: %d TOK", cost);
                drawText(r, cx + 24, cardY + 154, 2, costBuf, afford ? 250 : 148, afford ? 204 : 163, afford ? 21 : 184);
            }
        }
    } else {
        // Achievements
        const int count = static_cast<int>(blitz::kAchievements.size());
        const int cardW = 360;
        const int cardH = 380;
        const int gap = 36;
        const int startX = (1280 - (count * cardW + (count - 1) * gap)) / 2;
        const int cardY = 156;

        for (int i = 0; i < count; ++i) {
            const auto& ach = blitz::kAchievements[static_cast<size_t>(i)];
            const bool selected = (state.lockerCursor == i);
            const bool unlocked = blitz::hasAchievement(state.meta, ach.id);
            const int cx = startX + i * (cardW + gap);

            int progress = 0;
            if (ach.id == blitz::AchievementId::Boomshakalaka) {
                progress = std::min(state.meta.onFireStreaks, ach.targetCount);
            } else if (ach.id == blitz::AchievementId::NoFlagsAllowed) {
                progress = std::min(state.meta.lateHits, ach.targetCount);
            } else {
                progress = blitz::countDefeatedBosses(state.meta);
            }

            SDL_Rect card{cx, cardY, cardW, cardH};
            SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
            SDL_RenderFillRect(r, &card);
            SDL_SetRenderDrawColor(r, unlocked ? 74 : (selected ? 250 : 51),
                                   unlocked ? 222 : (selected ? 204 : 65),
                                   unlocked ? 128 : (selected ? 21 : 85), 255);
            SDL_RenderDrawRect(r, &card);

            drawText(r, cx + 22, cardY + 28, 2, "PERSISTENT TROPHY", 148, 163, 184);
            drawText(r, cx + 22, cardY + 68, 2, ach.name, unlocked ? 74 : 250, unlocked ? 222 : 204, unlocked ? 128 : 21);
            drawText(r, cx + 22, cardY + 122, 1, ach.desc, 226, 232, 240);

            char progBuf[48];
            std::snprintf(progBuf, sizeof(progBuf), "PROGRESS: %d / %d", progress, ach.targetCount);
            drawText(r, cx + 22, cardY + 188, 2, progBuf, 203, 213, 225);
            drawStatBar(r, cx + 22, cardY + 224, cardW - 44, 16,
                        static_cast<float>(progress) / static_cast<float>(ach.targetCount),
                        unlocked ? 74 : 56, unlocked ? 222 : 189, unlocked ? 128 : 248);

            SDL_Rect badge{cx + 22, cardY + 296, cardW - 44, 54};
            SDL_SetRenderDrawColor(r, unlocked ? 20 : 30, unlocked ? 83 : 41, unlocked ? 45 : 59, 255);
            SDL_RenderFillRect(r, &badge);
            drawText(r, cx + 108, cardY + 314, 2, unlocked ? "UNLOCKED!" : "LOCKED",
                     unlocked ? 74 : 148, unlocked ? 222 : 163, unlocked ? 128 : 184);
        }
    }

    drawText(r, 110, 616, 2, "UP/DOWN / Y: CATEGORY   LEFT/RIGHT: ITEM   A/SPACE: BUY/EQUIP", 226, 232, 240);
    drawText(r, 340, 652, 2, "B / K / TAB: BACK TO CAPTAIN DRAFT", 148, 163, 184);
}

void drawBracketSlot(SDL_Renderer* r, int x, int y, int w, int h, int teamId,
                     const blitz::ArchetypeSpec& captain, bool isActiveMatchup) {
    SDL_Rect box{x, y, w, h};
    SDL_SetRenderDrawColor(r, 20, 28, 45, 255);
    SDL_RenderFillRect(r, &box);

    if (isActiveMatchup) {
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    } else if (teamId == -1) {
        SDL_SetRenderDrawColor(r, captain.r, captain.g, captain.b, 255);
    } else {
        SDL_SetRenderDrawColor(r, 51, 65, 85, 255);
    }
    SDL_RenderDrawRect(r, &box);

    if (teamId == -1) {
        drawText(r, x + 6, y + (h - 7) / 2, 1, captain.name, captain.r, captain.g, captain.b);
    } else if (teamId == -2) {
        drawText(r, x + 6, y + (h - 7) / 2, 1, "TBD", 100, 116, 139);
    } else {
        const auto& team = blitz::getTeamSpec(teamId);
        drawText(r, x + 6, y + (h - 7) / 2, 1, team.name,
                 team.isBoss ? 250 : team.r, team.isBoss ? 204 : team.g, team.isBoss ? 21 : team.b);
    }
}

void renderBracketScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    const auto& captain = blitz::getArchetypeSpec(state.selectedArchetype);
    const auto& t = state.tournament;

    drawText(r, 40, 28, 3, "TOURNAMENT BRACKET", 250, 204, 21);
    drawText(r, 40, 62, 2, blitz::getRoundLabel(t.currentRound), 56, 189, 248);

    char recBuf[64];
    std::snprintf(recBuf, sizeof(recBuf), "CAPTAIN: %s   RECORD %d-%d", captain.name, t.wins, t.losses);
    drawText(r, 40, 92, 2, recBuf, 203, 213, 225);

    // 4-Round Knockout Tree (Left Panel: x=40..740, y=132..612)
    drawText(r, 40, 118, 1, "R16", 148, 163, 184);
    drawText(r, 220, 118, 1, "QUARTERFINALS", 148, 163, 184);
    drawText(r, 400, 118, 1, "SEMIFINALS", 148, 163, 184);
    drawText(r, 580, 118, 1, "BOSS FINAL", 250, 204, 21);

    const int slotW = 152;
    const int slotH = 22;

    // Round 1 (16 slots)
    for (int i = 0; i < 16; ++i) {
        const int y = 136 + i * 29;
        const bool active = (t.currentRound == 0 && (i == 0 || i == 1));
        drawBracketSlot(r, 40, y, slotW, slotH, t.round1Slots[static_cast<size_t>(i)], captain, active);
    }

    // Round 2 (8 slots)
    for (int i = 0; i < 8; ++i) {
        const int y = 150 + i * 58;
        const bool active = (t.currentRound == 1 && (i == 0 || i == 1));
        drawBracketSlot(r, 220, y, slotW, slotH, t.round2Slots[static_cast<size_t>(i)], captain, active);
        SDL_SetRenderDrawColor(r, 71, 85, 105, 255);
        SDL_RenderDrawLine(r, 40 + slotW, 136 + (i * 2) * 29 + 11, 220, y + 11);
        SDL_RenderDrawLine(r, 40 + slotW, 136 + (i * 2 + 1) * 29 + 11, 220, y + 11);
    }

    // Round 3 (4 slots)
    for (int i = 0; i < 4; ++i) {
        const int y = 179 + i * 116;
        const bool active = (t.currentRound == 2 && (i == 0 || i == 1));
        drawBracketSlot(r, 400, y, slotW, slotH, t.round3Slots[static_cast<size_t>(i)], captain, active);
        SDL_SetRenderDrawColor(r, 71, 85, 105, 255);
        SDL_RenderDrawLine(r, 220 + slotW, 150 + (i * 2) * 58 + 11, 400, y + 11);
        SDL_RenderDrawLine(r, 220 + slotW, 150 + (i * 2 + 1) * 58 + 11, 400, y + 11);
    }

    // Round 4 (2 slots - Boss Final)
    for (int i = 0; i < 2; ++i) {
        const int y = 237 + i * 232;
        const bool active = (t.currentRound == 3);
        drawBracketSlot(r, 580, y, slotW, slotH, t.round4Slots[static_cast<size_t>(i)], captain, active);
        SDL_SetRenderDrawColor(r, 71, 85, 105, 255);
        SDL_RenderDrawLine(r, 400 + slotW, 179 + (i * 2) * 116 + 11, 580, y + 11);
        SDL_RenderDrawLine(r, 400 + slotW, 179 + (i * 2 + 1) * 116 + 11, 580, y + 11);
    }

    // Right Panel: Rival Scouting Card (x=766, y=136, w=474, h=460)
    const int px = 766;
    const int py = 136;
    const int pw = 474;
    const int ph = 460;
    SDL_Rect panel{px, py, pw, ph};
    SDL_SetRenderDrawColor(r, 20, 28, 45, 255);
    SDL_RenderFillRect(r, &panel);

    const auto& scout = blitz::getTeamSpec(blitz::getScoutedTeamId(state));
    SDL_SetRenderDrawColor(r, scout.r, scout.g, scout.b, 255);
    SDL_RenderDrawRect(r, &panel);

    const char* header = t.scoutingBossPreview ? "SCOUTING: BOSS PREVIEW" : "SCOUTING: NEXT RIVAL";
    drawText(r, px + 20, py + 20, 2, header, 250, 204, 21);

    if (scout.isBoss) {
        SDL_Rect badge{px + 20, py + 52, 130, 24};
        SDL_SetRenderDrawColor(r, 153, 27, 27, 255);
        SDL_RenderFillRect(r, &badge);
        drawText(r, px + 30, py + 57, 2, "BOSS TEAM", 250, 204, 21);
    }

    drawText(r, px + 20, py + 92, 3, scout.name, scout.r, scout.g, scout.b);
    drawText(r, px + 20, py + 132, 2, "TENDENCY:", 148, 163, 184);
    drawText(r, px + 140, py + 132, 2, scout.tendencyLabel, 248, 250, 252);

    // Scouting Stat Bars
    drawText(r, px + 20, py + 180, 2, "SPEED", 226, 232, 240);
    drawStatBar(r, px + 120, py + 182, 320, 14, scout.defenseSpeed / 310.0f, scout.r, scout.g, scout.b);

    drawText(r, px + 20, py + 220, 2, "RUSH", 226, 232, 240);
    drawStatBar(r, px + 120, py + 222, 320, 14, scout.rushMultiplier / 1.35f, scout.r, scout.g, scout.b);

    drawText(r, px + 20, py + 260, 2, "COVER", 226, 232, 240);
    drawStatBar(r, px + 120, py + 262, 320, 14, (36.0f - scout.coverageOffset) / 26.0f, scout.r, scout.g, scout.b);

    drawText(r, px + 20, py + 300, 2, "TACKL", 226, 232, 240);
    drawStatBar(r, px + 120, py + 302, 320, 14, scout.tackleRadius / 34.0f, scout.r, scout.g, scout.b);

    SDL_Rect tipBox{px + 20, py + 348, pw - 40, 88};
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderFillRect(r, &tipBox);
    drawText(r, px + 32, py + 362, 2, "SCOUTING REPORT:", 250, 204, 21);
    drawText(r, px + 32, py + 394, 1, scout.scoutingTip, 226, 232, 240);

    drawText(r, 80, 646, 2,
             state.cursePactOfferedThisRound
                 ? "A / SPACE: PLAY MATCH   Y: BOSS SCOUT   TAB / BACK: DRAFT"
                 : "A / SPACE: PLAY MATCH   X: CURSE PACT   Y: BOSS SCOUT   TAB: DRAFT",
             226, 232, 240);
}

void renderCursePactScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    drawText(r, 310, 42, 4, "CURSE PACT SHRINE", 244, 63, 94);
    drawText(r, 300, 92, 2, "HIGH-STAKES RISK-REWARD MODIFIERS", 203, 213, 225);

    const int count = state.curseChoiceCount;
    const int cardW = 460;
    const int cardH = 340;
    const int gap = 48;
    const int totalW = count * cardW + (count > 1 ? (count - 1) * gap : 0);
    const int startX = (1280 - totalW) / 2;
    const int cardY = 160;

    for (int i = 0; i < count; ++i) {
        const auto curseId = state.curseChoices[static_cast<size_t>(i)];
        const auto& spec = blitz::getCurseSpec(curseId);
        const bool selected = (state.selectedCurseChoice == i);
        const int cx = startX + i * (cardW + gap);

        SDL_Rect card{cx, cardY, cardW, cardH};
        SDL_SetRenderDrawColor(r, selected ? 35 : 20, selected ? 25 : 28, selected ? 50 : 45, 255);
        SDL_RenderFillRect(r, &card);

        if (selected) {
            SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
            SDL_Rect b1{cx - 3, cardY - 3, cardW + 6, cardH + 6};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{cx - 2, cardY - 2, cardW + 4, cardH + 4};
            SDL_RenderDrawRect(r, &b2);
        } else {
            SDL_SetRenderDrawColor(r, 51, 65, 85, 255);
            SDL_RenderDrawRect(r, &card);
        }

        drawText(r, cx + 24, cardY + 28, 2, "PACT MODIFIER", 148, 163, 184);
        drawText(r, cx + 24, cardY + 64, 2, spec.name, spec.r, spec.g, spec.b);

        SDL_Rect rewardBox{cx + 20, cardY + 122, cardW - 40, 78};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
        SDL_RenderFillRect(r, &rewardBox);
        drawText(r, cx + 32, cardY + 152, 2, spec.rewardLine, 74, 222, 128);

        SDL_Rect riskBox{cx + 20, cardY + 216, cardW - 40, 78};
        SDL_SetRenderDrawColor(r, 45, 15, 25, 255);
        SDL_RenderFillRect(r, &riskBox);
        drawText(r, cx + 32, cardY + 246, 2, spec.riskLine, 248, 113, 113);
    }

    char curseBuf[64];
    std::snprintf(curseBuf, sizeof(curseBuf), "ACTIVE CURSES: %d/3", blitz::countOwnedCurses(state));
    drawText(r, 490, 540, 2, curseBuf, 244, 63, 94);
    drawText(r, 200, 616, 2, "D-PAD / STICK: PICK   A / SPACE: ACCEPT PACT   B / K: DECLINE", 226, 232, 240);
}

void renderRelicDraftScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    drawText(r, 270, 38, 4, "BETWEEN-MATCH RELIC DRAFT", 250, 204, 21);
    char subBuf[64];
    std::snprintf(subBuf, sizeof(subBuf), "ROUND %d CLEARED - PICK 1 OF %d RELICS",
                  state.tournament.wins, state.relicChoiceCount);
    drawText(r, 340, 88, 2, subBuf, 56, 189, 248);

    const int count = state.relicChoiceCount;
    const int cardW = 340;
    const int cardH = 360;
    const int gap = 36;
    const int totalW = count * cardW + (count > 1 ? (count - 1) * gap : 0);
    const int startX = (1280 - totalW) / 2;
    const int cardY = 148;

    for (int i = 0; i < count; ++i) {
        const auto relicId = state.relicChoices[static_cast<size_t>(i)];
        const auto& spec = blitz::getRelicSpec(relicId);
        const bool selected = (state.selectedRelicChoice == i);
        const int cx = startX + i * (cardW + gap);

        SDL_Rect card{cx, cardY, cardW, cardH};
        SDL_SetRenderDrawColor(r, selected ? 30 : 20, selected ? 41 : 28, selected ? 59 : 45, 255);
        SDL_RenderFillRect(r, &card);

        if (selected) {
            SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
            SDL_Rect b1{cx - 3, cardY - 3, cardW + 6, cardH + 6};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{cx - 2, cardY - 2, cardW + 4, cardH + 4};
            SDL_RenderDrawRect(r, &b2);
        } else {
            SDL_SetRenderDrawColor(r, 51, 65, 85, 255);
            SDL_RenderDrawRect(r, &card);
        }

        SDL_Rect emblem{cx + 22, cardY + 22, 42, 42};
        SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
        SDL_RenderFillRect(r, &emblem);

        drawText(r, cx + 78, cardY + 26, 2, spec.shortTag, 148, 163, 184);
        drawText(r, cx + 22, cardY + 84, 2, spec.name, spec.r, spec.g, spec.b);

        SDL_Rect descBox{cx + 18, cardY + 132, cardW - 36, 116};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
        SDL_RenderFillRect(r, &descBox);
        drawText(r, cx + 28, cardY + 152, 2, spec.descLine1, 226, 232, 240);
        drawText(r, cx + 28, cardY + 188, 2, spec.descLine2, 203, 213, 225);

        const int duoIdx = blitz::findDuoPartner(state, relicId);
        if (duoIdx >= 0) {
            const auto& duo = blitz::getDuoRelicSpec(static_cast<blitz::DuoRelicId>(duoIdx));
            SDL_Rect duoBox{cx + 18, cardY + 264, cardW - 36, 72};
            SDL_SetRenderDrawColor(r, 120, 53, 15, 255);
            SDL_RenderFillRect(r, &duoBox);
            SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
            SDL_RenderDrawRect(r, &duoBox);
            drawText(r, cx + 28, cardY + 276, 2, "UNLOCKS DUO RELIC!", 250, 204, 21);
            drawText(r, cx + 28, cardY + 306, 2, duo.name, duo.r, duo.g, duo.b);
        }
    }

    char ownedBuf[96];
    std::snprintf(ownedBuf, sizeof(ownedBuf), "OWNED RELICS: %d/%zu   DUO SYNERGIES: %d/%zu",
                  blitz::countOwnedRelics(state), blitz::kRelics.size(),
                  blitz::countOwnedDuos(state), blitz::kDuoRelics.size());
    drawText(r, 310, 548, 2, ownedBuf, 203, 213, 225);
    drawText(r, 280, 616, 2, "D-PAD / STICK: PICK    A / SPACE: EQUIP RELIC", 226, 232, 240);
}

void drawFootballPlayerSprite(SDL_Renderer* r, const blitz::PlayerEntity& p, int jerseyNum,
                              uint8_t bodyR, uint8_t bodyG, uint8_t bodyB,
                              uint8_t trimR, uint8_t trimG, uint8_t trimB,
                              bool isControlled, bool isDiving, bool isSpinning,
                              bool isStiffArm, bool isThrowing, bool isCatching,
                              int shakeX, int shakeY, Uint32 ticks) {
    const int cx = static_cast<int>(p.x) + shakeX;
    const int cy = static_cast<int>(p.y) + shakeY;
    const int zOff = static_cast<int>(p.z);
    const bool stunned = (p.stunTimer > 0.0f);
    const bool facingRight = (std::fabs(p.vx) > 5.0f) ? (p.vx >= 0.0f) : p.isOffense;
    const float speed = std::hypot(p.vx, p.vy);
    const bool moving = (speed > 20.0f) && !stunned && !isDiving;

    // Ground shadow
    SDL_Rect shadow{cx - 14, cy + 10, 28, 8};
    SDL_SetRenderDrawColor(r, 9, 14, 24, 155);
    SDL_RenderFillRect(r, &shadow);

    const int drawY = cy - zOff;

    // Stunned / knocked down pose
    if (stunned) {
        SDL_Rect flatBody{cx - 16, drawY - 4, 32, 14};
        SDL_SetRenderDrawColor(r, 148, 163, 184, 255);
        SDL_RenderFillRect(r, &flatBody);
        SDL_Rect flatHelm{cx + (facingRight ? 10 : -20), drawY - 6, 12, 12};
        SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
        SDL_RenderFillRect(r, &flatHelm);
        // Spinning dizzy stars above head
        const int starOff = static_cast<int>((ticks / 90) % 4) * 3 - 4;
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_Rect s1{cx - 8 + starOff, drawY - 16, 4, 4};
        SDL_Rect s2{cx + 4 - starOff, drawY - 18, 4, 4};
        SDL_RenderFillRect(r, &s1);
        SDL_RenderFillRect(r, &s2);
        return;
    }

    // Diving pose (stretched horizontal)
    if (isDiving) {
        const int dir = facingRight ? 1 : -1;
        SDL_Rect torso{cx - 18, drawY - 7, 36, 14};
        SDL_SetRenderDrawColor(r, bodyR, bodyG, bodyB, 255);
        SDL_RenderFillRect(r, &torso);
        SDL_Rect helm{cx + dir * 12 - 6, drawY - 9, 14, 13};
        SDL_SetRenderDrawColor(r, trimR, trimG, trimB, 255);
        SDL_RenderFillRect(r, &helm);
        SDL_Rect mask{cx + dir * 19 - 2, drawY - 5, 5, 7};
        SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
        SDL_RenderFillRect(r, &mask);
        return;
    }

    // Animated legs & cleats
    const int stride = moving ? (static_cast<int>((ticks / 75) % 2) == 0 ? 4 : -4) : 0;
    SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
    SDL_Rect legL{cx - 8 + stride, drawY + 6, 6, 9};
    SDL_Rect legR{cx + 2 - stride, drawY + 6, 6, 9};
    SDL_RenderFillRect(r, &legL);
    SDL_RenderFillRect(r, &legR);
    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_Rect cleatL{legL.x - 1, legL.y + 7, 8, 3};
    SDL_Rect cleatR{legR.x - 1, legR.y + 7, 8, 3};
    SDL_RenderFillRect(r, &cleatL);
    SDL_RenderFillRect(r, &cleatR);

    // Broad shoulder pads + jersey torso
    SDL_Rect pads{cx - 16, drawY - 8, 32, 10};
    SDL_SetRenderDrawColor(r, trimR, trimG, trimB, 255);
    SDL_RenderFillRect(r, &pads);
    SDL_Rect torso{cx - 13, drawY - 6, 26, 15};
    SDL_SetRenderDrawColor(r, bodyR, bodyG, bodyB, 255);
    SDL_RenderFillRect(r, &torso);
    // Shoulder stripes
    SDL_SetRenderDrawColor(r, 248, 250, 252, 230);
    SDL_Rect shL{cx - 15, drawY - 7, 4, 8};
    SDL_Rect shR{cx + 11, drawY - 7, 4, 8};
    SDL_RenderFillRect(r, &shL);
    SDL_RenderFillRect(r, &shR);

    // Jersey number on chest
    char numBuf[8];
    std::snprintf(numBuf, sizeof(numBuf), "%d", jerseyNum);
    drawText(r, cx - (jerseyNum >= 10 ? 7 : 3), drawY - 3, 1, numBuf, 248, 250, 252);

    // Arms (throwing / catching / stiff-arm / normal)
    if (isStiffArm) {
        SDL_Rect arm{cx + (facingRight ? 14 : -30), drawY - 5, 18, 7};
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_RenderFillRect(r, &arm);
    } else if (isThrowing || isCatching) {
        SDL_SetRenderDrawColor(r, trimR, trimG, trimB, 255);
        SDL_Rect armUp{cx + (facingRight ? 11 : -16), drawY - 16, 6, 12};
        SDL_RenderFillRect(r, &armUp);
    }

    // Helmet + stripe + facemask
    SDL_Rect helm{cx - 9, drawY - 21, 18, 14};
    SDL_SetRenderDrawColor(r, trimR, trimG, trimB, 255);
    SDL_RenderFillRect(r, &helm);
    SDL_Rect hStripe{cx - 2, drawY - 21, 4, 14};
    SDL_SetRenderDrawColor(r, bodyR, bodyG, bodyB, 255);
    SDL_RenderFillRect(r, &hStripe);
    SDL_Rect mask{cx + (facingRight ? 6 : -11), drawY - 16, 5, 8};
    SDL_SetRenderDrawColor(r, 203, 213, 225, 255);
    SDL_RenderFillRect(r, &mask);

    // Active / controlled / spin ring
    if (isSpinning) {
        SDL_SetRenderDrawColor(r, 56, 189, 248, 255);
        SDL_Rect ring{cx - 20, drawY - 24, 40, 42};
        SDL_RenderDrawRect(r, &ring);
    } else if (isControlled) {
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_Rect ring{cx - 18, drawY - 23, 36, 40};
        SDL_RenderDrawRect(r, &ring);
    }
}

void renderField(SDL_Renderer* r, const blitz::GameState& state) {
    int shakeX = 0;
    int shakeY = 0;
    if (state.screenShakeTimer > 0.0f) {
        shakeX = (static_cast<int>(state.screenShakeTimer * 1000.0f) % 9) - 4;
        shakeY = (static_cast<int>(state.screenShakeTimer * 700.0f) % 9) - 4;
    }

    SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
    SDL_RenderClear(r);

    // Dynamic arcade camera transform for the field/world pass
    const float camZoom = std::clamp(state.camZoom, 1.0f, 1.20f);
    const int camOffX = static_cast<int>((640.0f / camZoom) - state.camFocusX);
    const int camOffY = static_cast<int>((360.0f / camZoom) - state.camFocusY);
    shakeX += camOffX;
    shakeY += camOffY;
    SDL_RenderSetScale(r, camZoom, camZoom);

    const auto& spec = blitz::getArchetypeSpec(state.selectedArchetype);
    const auto& stadium = blitz::getStadiumSpec(state.meta.selectedStadium);
    const Uint32 ticks = SDL_GetTicks();

    // Stadium sidelines & animated crowd dots (top & bottom)
    SDL_Rect topStands{0, 0, 1280, static_cast<int>(blitz::kFieldTopY) + shakeY};
    SDL_Rect botStands{0, static_cast<int>(blitz::kFieldBottomY) + shakeY, 1280,
                       720 - static_cast<int>(blitz::kFieldBottomY)};
    SDL_SetRenderDrawColor(r, 12, 18, 34, 255);
    SDL_RenderFillRect(r, &topStands);
    SDL_RenderFillRect(r, &botStands);
    for (int c = 0; c < 48; ++c) {
        const int cx = 60 + c * 24;
        const int bob = ((ticks / 220 + c) % 3 == 0) ? -2 : 0;
        const bool homeCol = (c % 2 == 0);
        SDL_SetRenderDrawColor(r, homeCol ? spec.r : 226, homeCol ? spec.g : 232, homeCol ? spec.b : 240, 210);
        SDL_Rect fanTop{cx + shakeX, static_cast<int>(blitz::kFieldTopY) - 24 + bob + shakeY, 8, 8};
        SDL_Rect fanBot{cx + shakeX, static_cast<int>(blitz::kFieldBottomY) + 16 - bob + shakeY, 8, 8};
        SDL_RenderFillRect(r, &fanTop);
        SDL_RenderFillRect(r, &fanBot);
    }

    // Stadium Jumbotron (BLITZTRON)
    {
        SDL_Rect jFrame{500 + shakeX, static_cast<int>(blitz::kFieldTopY) - 52 + shakeY, 280, 26};
        SDL_SetRenderDrawColor(r, 9, 14, 28, 245);
        SDL_RenderFillRect(r, &jFrame);
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_RenderDrawRect(r, &jFrame);
        const char* jMsg = "BLITZ STADIUM";
        if (state.gamebreakerTimer > 0.0f) jMsg = "GAMEBREAKER!";
        else if (state.phase == blitz::GamePhase::PlayOver && state.lastOutcome == blitz::PlayOutcome::Touchdown) jMsg = "TOUCHDOWN!";
        else if (state.onFireActive) jMsg = "HE'S ON FIRE!";
        else if (state.down == 4) jMsg = "4TH DOWN!";
        drawText(r, jFrame.x + 22, jFrame.y + 6, 2, jMsg, 250, 204, 21);
    }

    // Turf with alternating 5-yard mow stripes
    SDL_Rect field{
        static_cast<int>(blitz::kFieldLeftX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, stadium.turfR, stadium.turfG, stadium.turfB, 255);
    SDL_RenderFillRect(r, &field);
    for (int yd = 0; yd < 100; yd += 10) {
        const int sx = static_cast<int>(blitz::yardToX(static_cast<float>(yd))) + shakeX;
        const int nx = static_cast<int>(blitz::yardToX(static_cast<float>(yd + 5))) + shakeX;
        SDL_Rect stripe{sx, field.y, std::max(1, nx - sx), field.h};
        SDL_SetRenderDrawColor(r,
                               static_cast<uint8_t>(std::min(255, stadium.turfR + 10)),
                               static_cast<uint8_t>(std::min(255, stadium.turfG + 14)),
                               static_cast<uint8_t>(std::min(255, stadium.turfB + 8)), 255);
        SDL_RenderFillRect(r, &stripe);
    }

    // Left & Right Painted Endzones + Goalposts
    SDL_Rect leftEz{
        static_cast<int>(blitz::kFieldLeftX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kGoalLeftX - blitz::kFieldLeftX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, stadium.ezLeftR, stadium.ezLeftG, stadium.ezLeftB, 255);
    SDL_RenderFillRect(r, &leftEz);
    drawText(r, leftEz.x + 8, field.y + field.h / 2 - 10, 2, "BLITZ", 248, 250, 252);

    SDL_Rect rightEz{
        static_cast<int>(blitz::kGoalRightX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kFieldRightX - blitz::kGoalRightX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, stadium.ezRightR, stadium.ezRightG, stadium.ezRightB, 255);
    SDL_RenderFillRect(r, &rightEz);
    drawText(r, rightEz.x + 8, field.y + field.h / 2 - 10, 2, "GOAL", 250, 204, 21);

    // Yellow H-Goalposts in endzones
    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    const int gpTopY = field.y + field.h / 2 - 42;
    const int gpBotY = field.y + field.h / 2 + 42;
    SDL_Rect leftPost{leftEz.x + 4, gpTopY, 4, gpBotY - gpTopY};
    SDL_Rect rightPost{rightEz.x + rightEz.w - 8, gpTopY, 4, gpBotY - gpTopY};
    SDL_RenderFillRect(r, &leftPost);
    SDL_RenderFillRect(r, &rightPost);

    // Yard lines every 10 yards + yard numbers + hash marks
    SDL_SetRenderDrawColor(r, stadium.lineR, stadium.lineG, stadium.lineB, 140);
    for (int yd = 0; yd <= 100; yd += 10) {
        const int lx = static_cast<int>(blitz::yardToX(static_cast<float>(yd))) + shakeX;
        SDL_RenderDrawLine(r, lx, field.y, lx, field.y + field.h);
        if (yd >= 10 && yd <= 90) {
            const int disp = (yd <= 50) ? yd : (100 - yd);
            char yBuf[8];
            std::snprintf(yBuf, sizeof(yBuf), "%d", disp);
            drawText(r, lx - 10, field.y + 18, 2, yBuf, 226, 232, 240);
            drawText(r, lx - 10, field.y + field.h - 34, 2, yBuf, 226, 232, 240);
        }
    }
    for (int yd = 2; yd < 100; yd += 2) {
        const int hx = static_cast<int>(blitz::yardToX(static_cast<float>(yd))) + shakeX;
        SDL_RenderDrawLine(r, hx, field.y + 4, hx, field.y + 10);
        SDL_RenderDrawLine(r, hx, field.y + field.h - 10, hx, field.y + field.h - 4);
        SDL_RenderDrawLine(r, hx, field.y + field.h / 2 - 44, hx, field.y + field.h / 2 - 38);
        SDL_RenderDrawLine(r, hx, field.y + field.h / 2 + 38, hx, field.y + field.h / 2 + 44);
    }

    // Stadium weather overlay (Volcano embers / Ice snow)
    if (state.meta.selectedStadium == blitz::StadiumId::VolcanoBowl ||
        state.meta.selectedStadium == blitz::StadiumId::IceColiseum) {
        const bool isSnow = (state.meta.selectedStadium == blitz::StadiumId::IceColiseum);
        SDL_SetRenderDrawColor(r, isSnow ? 248 : 251, isSnow ? 250 : 146, isSnow ? 252 : 60, 130);
        const int anim = static_cast<int>(ticks / (isSnow ? 35 : 24));
        for (int w = 0; w < 28; ++w) {
            const int wx = (w * 47 + anim * 3) % 1280;
            const int wy = field.y + ((w * 67 + anim * (isSnow ? 2 : -4) + field.h * 4) % field.h);
            SDL_Rect particle{wx, wy, 4, 4};
            SDL_RenderFillRect(r, &particle);
        }
    }

    // Line of scrimmage (cyan/blue) & 1st down line (yellow)
    const int losX = static_cast<int>(blitz::yardToX(state.lineOfScrimmageYards)) + shakeX;
    SDL_SetRenderDrawColor(r, 56, 189, 248, 255);
    SDL_RenderDrawLine(r, losX, static_cast<int>(blitz::kFieldTopY) + shakeY,
                       losX, static_cast<int>(blitz::kFieldBottomY) + shakeY);

    const int fdX = static_cast<int>(blitz::yardToX(state.firstDownLineYards)) + shakeX;
    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    SDL_RenderDrawLine(r, fdX, static_cast<int>(blitz::kFieldTopY) + shakeY,
                       fdX, static_cast<int>(blitz::kFieldBottomY) + shakeY);

    if (blitz::hasRelic(state, blitz::RelicId::GiantGoalposts)) {
        const int ggX = static_cast<int>(blitz::yardToX(90.0f)) + shakeX;
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_RenderDrawLine(r, ggX - 1, static_cast<int>(blitz::kFieldTopY) + shakeY,
                           ggX - 1, static_cast<int>(blitz::kFieldBottomY) + shakeY);
        SDL_RenderDrawLine(r, ggX + 1, static_cast<int>(blitz::kFieldTopY) + shakeY,
                           ggX + 1, static_cast<int>(blitz::kFieldBottomY) + shakeY);
    }

    // Louder On-Field Modifiers: Bumper Rails, Low Gravity Motes, Curse Border
    const bool bumperRailActive = blitz::hasRelic(state, blitz::RelicId::BumperWalls) ||
                                  blitz::isHalftimeChaosActive(state, blitz::HalftimeChaosId::BumperTurf);
    if (bumperRailActive) {
        const Uint32 ticks = SDL_GetTicks();
        const bool pulse = ((ticks / 140) % 2) == 0;
        SDL_SetRenderDrawColor(r, pulse ? 74 : 34, pulse ? 222 : 197, pulse ? 128 : 94, 255);
        SDL_Rect topRail{static_cast<int>(blitz::kFieldLeftX) + shakeX,
                         static_cast<int>(blitz::kFieldTopY) + shakeY - 5,
                         static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX), 7};
        SDL_Rect botRail{static_cast<int>(blitz::kFieldLeftX) + shakeX,
                         static_cast<int>(blitz::kFieldBottomY) + shakeY - 1,
                         static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX), 7};
        SDL_RenderFillRect(r, &topRail);
        SDL_RenderFillRect(r, &botRail);
    }

    if (blitz::isHalftimeChaosActive(state, blitz::HalftimeChaosId::LowGravity)) {
        const int phaseShift = static_cast<int>((SDL_GetTicks() / 40) % 80);
        SDL_SetRenderDrawColor(r, 125, 211, 252, 160);
        for (int m = 0; m < 14; ++m) {
            const int mx = static_cast<int>(blitz::kFieldLeftX) + 60 + m * 82;
            const int my = static_cast<int>(blitz::kFieldBottomY) - ((phaseShift + m * 53) % 440);
            SDL_Rect mote{mx + shakeX, my + shakeY, 5, 10};
            SDL_RenderFillRect(r, &mote);
        }
    }

    if (blitz::countOwnedCurses(state) > 0) {
        SDL_SetRenderDrawColor(r, 244, 63, 94, 220);
        SDL_Rect curseBorder{field.x - 3, field.y - 3, field.w + 6, field.h + 6};
        SDL_RenderDrawRect(r, &curseBorder);
    }

    SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
    SDL_RenderDrawRect(r, &field);

    // Pre-snap receiver route lines on the turf (player offense only)
    if (state.phase == blitz::GamePhase::PreSnap && state.playerOnOffense) {
        const std::array<SDL_Color, 4> routeColors{{
            {56, 189, 248, 255},  // WR1 (X) - cyan
            {248, 113, 113, 255}, // WR2 (B) - coral
            {250, 204, 21, 255},  // TE  (LB) - gold
            {74, 222, 128, 255}   // RB  (A) - green
        }};
        for (int i = 1; i < static_cast<int>(state.offense.size()); ++i) {
            const auto& col = routeColors[static_cast<size_t>(i - 1)];
            SDL_SetRenderDrawColor(r, col.r, col.g, col.b, 220);
            float px = state.offense[static_cast<size_t>(i)].x;
            float py = state.offense[static_cast<size_t>(i)].y;
            const float stepDt = 0.25f;
            const float wrSpd = 275.0f;
            float lastDx = 1.0f;
            float lastDy = 0.0f;
            for (int step = 0; step < 8; ++step) {
                float dx = 1.0f;
                float dy = 0.0f;
                blitz::getReceiverRouteDir(state.selectedOffensePlay, i, static_cast<float>(step) * stepDt, dx, dy);
                const float nx = blitz::clampFieldX(px + dx * wrSpd * stepDt);
                const float ny = blitz::clampFieldY(py + dy * wrSpd * stepDt);
                if (step % 2 == 0 || step >= 5) {
                    SDL_RenderDrawLine(r, static_cast<int>(px) + shakeX, static_cast<int>(py) + shakeY,
                                       static_cast<int>(nx) + shakeX, static_cast<int>(ny) + shakeY);
                    SDL_RenderDrawLine(r, static_cast<int>(px) + shakeX, static_cast<int>(py) + shakeY + 1,
                                       static_cast<int>(nx) + shakeX, static_cast<int>(ny) + shakeY + 1);
                }
                px = nx;
                py = ny;
                lastDx = dx;
                lastDy = dy;
            }
            // Route arrowhead tip
            const int tipX = static_cast<int>(px) + shakeX;
            const int tipY = static_cast<int>(py) + shakeY;
            const int ax1 = tipX - static_cast<int>(lastDx * 9.0f - lastDy * 6.0f);
            const int ay1 = tipY - static_cast<int>(lastDy * 9.0f + lastDx * 6.0f);
            const int ax2 = tipX - static_cast<int>(lastDx * 9.0f + lastDy * 6.0f);
            const int ay2 = tipY - static_cast<int>(lastDy * 9.0f - lastDx * 6.0f);
            SDL_RenderDrawLine(r, tipX, tipY, ax1, ay1);
            SDL_RenderDrawLine(r, tipX, tipY, ax2, ay2);
        }
    }

    // Wall-Run neon sideline trail when hugging wall with turbo
    if (state.wallRunActive && state.ball.carrierIndex >= 0) {
        const auto& carrier = state.offense[state.ball.carrierIndex];
        const int trailY = (carrier.y < (blitz::kFieldTopY + blitz::kFieldBottomY) * 0.5f)
            ? static_cast<int>(blitz::kFieldTopY) + shakeY + 2
            : static_cast<int>(blitz::kFieldBottomY) + shakeY - 6;
        SDL_Rect wallTrail{
            static_cast<int>(carrier.x - 42.0f) + shakeX,
            trailY,
            84, 5
        };
        SDL_SetRenderDrawColor(r, 56, 189, 248, 255);
        SDL_RenderFillRect(r, &wallTrail);
    }

    // Defense players (5v5 chunky football sprites)
    const auto& opp = blitz::getTeamSpec(blitz::getCurrentOpponentId(state));
    const std::array<int, 5> defNums{55, 24, 21, 33, 99};
    constexpr std::array<SDL_Color, 4> kSlotColors{{
        {250, 204, 21, 255}, // P1 Gold
        {56, 189, 248, 255}, // P2 Cyan
        {74, 222, 128, 255}, // P3 Green
        {244, 114, 182, 255} // P4 Pink
    }};
    for (size_t i = 0; i < state.defense.size(); ++i) {
        const auto& def = state.defense[i];
        int humanSlot = -1;
        for (int s = 0; s < state.localPlayerCount; ++s) {
            if (state.localDefenseSlot[static_cast<size_t>(s)] == static_cast<int>(i)) {
                humanSlot = s;
                break;
            }
        }
        const bool isCtrlDef = (humanSlot >= 0);
        const bool isDefDiving = (isCtrlDef && static_cast<int>(i) == state.controlledDefenseIndex && state.diveTimer > 0.0f);
        drawFootballPlayerSprite(
            r, def, defNums[i],
            opp.r, opp.g, opp.b,
            248, 250, 252,
            isCtrlDef, isDefDiving, false, false, false, false,
            shakeX, shakeY, ticks);
        if (humanSlot >= 0 && state.localPlayerCount > 1) {
            char pTag[16];
            std::snprintf(pTag, sizeof(pTag), "P%d", humanSlot + 1);
            const auto& sc = kSlotColors[static_cast<size_t>(humanSlot)];
            drawText(r, static_cast<int>(def.x) + shakeX - 7,
                     static_cast<int>(def.y - def.z) + shakeY - 36, 1, pTag, sc.r, sc.g, sc.b);
        }
    }

    // Offense players (5v5 chunky football sprites)
    const float losXf = blitz::yardToX(state.lineOfScrimmageYards);
    const bool showPassPrompts = state.playerOnOffense &&
                                 ((state.phase == blitz::GamePhase::PreSnap) ||
                                  (state.phase == blitz::GamePhase::LivePlay &&
                                   !state.ball.inFlight && state.ball.carrierIndex == 0 &&
                                   state.offense[0].x < losXf));
    const std::array<int, 5> offNums{7, 88, 81, 44, 22};
    for (size_t i = 0; i < state.offense.size(); ++i) {
        const auto& off = state.offense[i];
        int humanSlot = -1;
        for (int s = 0; s < state.localPlayerCount; ++s) {
            if (state.localOffenseSlot[static_cast<size_t>(s)] == static_cast<int>(i)) {
                humanSlot = s;
                break;
            }
        }
        const bool isPrimaryOff = (state.playerOnOffense && static_cast<int>(i) == state.controlledOffenseIndex);
        const bool isCtrlOff = (humanSlot >= 0) || isPrimaryOff;
        const bool isDiving = (isPrimaryOff && state.diveTimer > 0.0f);
        const bool isSpinning = (isPrimaryOff && (state.spinTimer > 0.0f || state.wallJukeTimer > 0.0f));
        const bool isStiff = (isPrimaryOff && state.stiffArmTimer > 0.0f);
        const bool isThrow = (i == 0 && !state.ball.inFlight && state.ball.carrierIndex == 0 &&
                              state.phase == blitz::GamePhase::LivePlay);
        const bool isCatch = (i > 0 && state.ball.inFlight && state.ball.targetReceiver == static_cast<int>(i));
        const bool isCelebrating = (state.phase == blitz::GamePhase::PlayOver &&
                                    state.lastOutcome == blitz::PlayOutcome::Touchdown &&
                                    state.playerOnOffense);
        blitz::PlayerEntity drawOff = off;
        if (isCelebrating) {
            drawOff.z = static_cast<float>(std::abs(static_cast<int>((ticks / 90 + i * 3) % 10) - 5) * 3);
        }
        const uint8_t bR = isCtrlOff ? spec.r : 37;
        const uint8_t bG = isCtrlOff ? spec.g : 99;
        const uint8_t bB = isCtrlOff ? spec.b : 235;
        drawFootballPlayerSprite(
            r, drawOff, offNums[i],
            bR, bG, bB,
            250, 204, 21,
            isCtrlOff, isDiving, isSpinning, isStiff, isThrow, isCatch || isCelebrating,
            shakeX, shakeY, ticks);
        if (humanSlot >= 0 && state.localPlayerCount > 1) {
            char pTag[16];
            std::snprintf(pTag, sizeof(pTag), "P%d", humanSlot + 1);
            const auto& sc = kSlotColors[static_cast<size_t>(humanSlot)];
            drawText(r, static_cast<int>(off.x) + shakeX - 7,
                     static_cast<int>(off.y - off.z) + shakeY - (showPassPrompts && i > 0 ? 54 : 36),
                     1, pTag, sc.r, sc.g, sc.b);
        }

        // Pass button prompts above receivers when PreSnap or QB is behind LOS
        if (showPassPrompts && i > 0) {
            const char* tag = (i == 1) ? "X" : ((i == 2) ? "B" : ((i == 3) ? "LB" : "A"));
            const int pillW = (i == 3) ? 28 : 20;
            SDL_Rect pill{static_cast<int>(off.x) + shakeX - pillW / 2,
                          static_cast<int>(off.y - off.z) + shakeY - 42, pillW, 18};
            SDL_SetRenderDrawColor(r, 15, 23, 42, 235);
            SDL_RenderFillRect(r, &pill);
            SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
            SDL_RenderDrawRect(r, &pill);
            drawText(r, pill.x + 4, pill.y + 3, 2, tag, 250, 204, 21);
        }
    }

    // On-Fire / Turbo carrier flame trail
    if ((state.onFireActive || blitz::hasRelic(state, blitz::RelicId::PermanentOnFire)) &&
        !state.ball.inFlight && state.ball.carrierIndex >= 0 && state.playerOnOffense) {
        const auto& c = state.offense[static_cast<size_t>(state.ball.carrierIndex)];
        SDL_Rect fireRing{
            static_cast<int>(c.x - c.radius - 7) + shakeX,
            static_cast<int>(c.y - c.radius - 7) + shakeY - static_cast<int>(c.z),
            static_cast<int>(c.radius * 2.0f) + 14,
            static_cast<int>(c.radius * 2.0f) + 14
        };
        SDL_SetRenderDrawColor(r, 249, 115, 22, 230);
        SDL_RenderDrawRect(r, &fireRing);
        for (int f = 1; f <= 3; ++f) {
            SDL_Rect flame{
                static_cast<int>(c.x) - f * 12 + shakeX,
                static_cast<int>(c.y - c.z) + ((f % 2 == 0) ? -4 : 3) + shakeY,
                10 - f * 2, 10 - f * 2
            };
            SDL_SetRenderDrawColor(r, 251, (f == 1) ? 146 : 191, 36, 180);
            SDL_RenderFillRect(r, &flame);
        }
    }

    // Impact Shockwave Ring & Big-Hit Sparks
    if (state.impactVfxTimer > 0.0f) {
        const float p = 1.0f - std::clamp(state.impactVfxTimer / 0.42f, 0.0f, 1.0f);
        const int rad = 16 + static_cast<int>(p * 52.0f);
        const int ix = static_cast<int>(state.impactX) + shakeX;
        const int iy = static_cast<int>(state.impactY) + shakeY;
        SDL_SetRenderDrawColor(r, 250, 204, 21, 220);
        SDL_Rect ring{ix - rad, iy - rad, rad * 2, rad * 2};
        SDL_RenderDrawRect(r, &ring);
        SDL_SetRenderDrawColor(r, 249, 115, 22, 240);
        for (int sp = 0; sp < 4; ++sp) {
            const int sx = ix + ((sp % 2 == 0) ? rad : -rad);
            const int sy = iy + ((sp < 2) ? rad / 2 : -rad / 2);
            SDL_Rect spark{sx - 4, sy - 4, 8, 8};
            SDL_RenderFillRect(r, &spark);
        }
    }

    // Pass Target Ring on turf when ball is in flight
    if (state.ball.inFlight && state.ball.targetReceiver >= 1 &&
        state.ball.targetReceiver < static_cast<int>(state.offense.size())) {
        const auto& tr = state.offense[static_cast<size_t>(state.ball.targetReceiver)];
        const int pulse = 20 + static_cast<int>((ticks / 60) % 6);
        SDL_SetRenderDrawColor(r, 250, 204, 21, 210);
        SDL_Rect tRing{static_cast<int>(tr.x) - pulse + shakeX,
                       static_cast<int>(tr.y) - pulse / 2 + shakeY,
                       pulse * 2, pulse};
        SDL_RenderDrawRect(r, &tRing);
    }

    // Gamebreaker Golden-Violet Aura
    if (state.gamebreakerTimer > 0.0f && !state.ball.inFlight && state.ball.carrierIndex >= 0) {
        const auto& gc = state.offense[static_cast<size_t>(state.ball.carrierIndex)];
        const int gPad = 24 + static_cast<int>((ticks / 70) % 5);
        SDL_SetRenderDrawColor(r, 250, 204, 21, 240);
        SDL_Rect gb1{static_cast<int>(gc.x) - gPad + shakeX,
                     static_cast<int>(gc.y - gc.z) - gPad + shakeY,
                     gPad * 2, gPad * 2};
        SDL_RenderDrawRect(r, &gb1);
        SDL_SetRenderDrawColor(r, 168, 85, 247, 220);
        SDL_Rect gb2{gb1.x - 3, gb1.y - 3, gb1.w + 6, gb1.h + 6};
        SDL_RenderDrawRect(r, &gb2);
    }

    // Ball turf shadow + 3D arc height + Golden Ball / Bullet Pass aura
    const float ballZFloat = state.ball.inFlight
        ? state.ball.z
        : ((state.ball.carrierIndex >= 0) ? state.offense[static_cast<size_t>(state.ball.carrierIndex)].z : 0.0f);
    const int ballZ = static_cast<int>(ballZFloat);
    if (state.ball.inFlight || ballZ > 2) {
        const int shadowW = std::max(8, 16 - ballZ / 10);
        const int shadowH = std::max(4, 8 - ballZ / 16);
        SDL_Rect shadowRect{
            static_cast<int>(state.ball.x) - shadowW / 2 + shakeX,
            static_cast<int>(state.ball.y) - shadowH / 2 + shakeY + 4,
            shadowW, shadowH
        };
        SDL_SetRenderDrawColor(r, 8, 14, 24, 145);
        SDL_RenderFillRect(r, &shadowRect);
    }
    if (state.ball.inFlight && state.ball.isBulletPass) {
        const float bSpd = std::max(1.0f, std::hypot(state.ball.vx, state.ball.vy));
        const int bx = static_cast<int>(state.ball.x) + shakeX;
        const int by = static_cast<int>(state.ball.y) + shakeY - ballZ;
        const int tx = bx - static_cast<int>((state.ball.vx / bSpd) * 26.0f);
        const int ty = by - static_cast<int>((state.ball.vy / bSpd) * 26.0f);
        SDL_SetRenderDrawColor(r, 56, 189, 248, 220);
        SDL_RenderDrawLine(r, tx, ty, bx, by);
        SDL_RenderDrawLine(r, tx, ty + 1, bx, by + 1);
    }
    if (blitz::isHalftimeChaosActive(state, blitz::HalftimeChaosId::GoldenBall)) {
        SDL_Rect goldAura{
            static_cast<int>(state.ball.x - 13.0f) + shakeX,
            static_cast<int>(state.ball.y - 11.0f) + shakeY - ballZ,
            26, 22
        };
        SDL_SetRenderDrawColor(r, 250, 204, 21, 180);
        SDL_RenderFillRect(r, &goldAura);
    }
    const int arcScale = state.ball.inFlight ? std::min(4, ballZ / 24) : 0;
    SDL_Rect ballRect{
        static_cast<int>(state.ball.x - 8.0f) - arcScale / 2 + shakeX,
        static_cast<int>(state.ball.y - 5.0f) - arcScale / 2 + shakeY - ballZ,
        16 + arcScale, 10 + arcScale
    };
    SDL_SetRenderDrawColor(r, 180, 83, 9, 255);
    SDL_RenderFillRect(r, &ballRect);
    SDL_Rect ballCore{ballRect.x + 2, ballRect.y + 2, 12, 6};
    SDL_SetRenderDrawColor(r, 217, 119, 6, 255);
    SDL_RenderFillRect(r, &ballCore);
    SDL_SetRenderDrawColor(r, 248, 250, 252, 255);
    SDL_RenderDrawLine(r, ballRect.x + 4, ballRect.y + 5, ballRect.x + 11, ballRect.y + 5);

    // Reset scale to 1.0 before HUD, Playbook, Tutorial, and Banners
    SDL_RenderSetScale(r, 1.0f, 1.0f);

    // TV Broadcast Scorebug Bar (safe-zone scaled)
    const auto safe = blitz::computeSafeZoneRect(1280, 720, state.meta.hudSafeZonePct);
    const int hudLeft = std::max(24, safe.x + 16);
    const int hudTop = std::max(14, safe.y + 4);
    const int hudBottom = std::min(676, safe.y + safe.h - 26);

    const int toGo = static_cast<int>(std::max(1.0f, std::round(state.firstDownLineYards - state.lineOfScrimmageYards)));
    const int clkSec = static_cast<int>(std::ceil(std::max(0.0f, state.quarterClockSeconds)));
    const char* qTag = (state.quarter <= 4) ? "Q" : "OT";

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_Rect bug{hudLeft, hudTop, std::min(790, safe.w - 32), 28};
    SDL_SetRenderDrawColor(r, 9, 14, 28, 228);
    SDL_RenderFillRect(r, &bug);
    SDL_SetRenderDrawColor(r, 71, 85, 105, 255);
    SDL_RenderDrawRect(r, &bug);
    SDL_Rect youChip{bug.x + 3, bug.y + 3, 6, 22};
    SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
    SDL_RenderFillRect(r, &youChip);

    char hudBuf[160];
    std::snprintf(hudBuf, sizeof(hudBuf), "YOU %d - %d %s   %s%d %d:%02d   %s   DN %d&%d   YD %d",
                  state.scoreOffense, state.scoreDefense, opp.name,
                  qTag, (state.quarter <= 4) ? state.quarter : 1,
                  clkSec / 60, clkSec % 60,
                  state.playerOnOffense ? "OFF" : "DEF",
                  state.down, toGo,
                  static_cast<int>(std::round(state.lineOfScrimmageYards)));
    drawText(r, hudLeft + 16, hudTop + 6, 2, hudBuf, 248, 250, 252);

    if (state.gamebreakerTimer > 0.0f) {
        char gbBuf[48];
        std::snprintf(gbBuf, sizeof(gbBuf), "GAMEBREAKER! %.1fS", state.gamebreakerTimer);
        drawText(r, hudLeft, hudTop + 34, 2, gbBuf, 250, 204, 21);
    } else if (state.halftimeChaosTimer > 0.0f && state.activeHalftimeChaos != blitz::HalftimeChaosId::None) {
        const auto& chaos = blitz::getHalftimeChaosSpec(state.activeHalftimeChaos);
        char chaosBuf[96];
        std::snprintf(chaosBuf, sizeof(chaosBuf), "CHAOS: %s (%dS)",
                      chaos.name, static_cast<int>(std::ceil(state.halftimeChaosTimer)));
        drawText(r, hudLeft, hudTop + 34, 2, chaosBuf, chaos.r, chaos.g, chaos.b);
    } else if (blitz::countOwnedCurses(state) > 0) {
        char curseHud[64];
        std::snprintf(curseHud, sizeof(curseHud), "CURSE PACT ACTIVE (%d)", blitz::countOwnedCurses(state));
        drawText(r, hudLeft, hudTop + 34, 2, curseHud, 244, 63, 94);
    } else if (state.onFireActive) {
        drawText(r, hudLeft, hudTop + 34, 2, "HE IS ON FIRE! (+10 PCT SPD)", 249, 115, 22);
    }

    // Loud Announcer Callout Banner
    if (state.calloutTimer > 0.0f && !state.calloutBanner.empty() &&
        state.phase == blitz::GamePhase::LivePlay) {
        SDL_Rect cBan{380, hudTop + 34, 520, 30};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 235);
        SDL_RenderFillRect(r, &cBan);
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_RenderDrawRect(r, &cBan);
        drawText(r, 404, hudTop + 41, 2, state.calloutBanner.c_str(), 250, 204, 21);
    }

    // Archetype + Turbo + Signature + Gamebreaker HUD (scaled inside safe-zone width)
    const int barW = (safe.w < 1100) ? 95 : 120;
    int hx = hudLeft;
    drawText(r, hx, hudBottom, 2, spec.name, spec.r, spec.g, spec.b);
    hx += (safe.w < 1100) ? 160 : 185;
    drawText(r, hx, hudBottom, 2, "TURBO", 226, 232, 240);
    hx += 70;
    drawStatBar(r, hx, hudBottom, barW, 14, state.turboMeter / 100.0f, 249, 115, 22);
    hx += barW + 16;

    drawText(r, hx, hudBottom, 2, "SIG(Y)", 250, 204, 21);
    hx += 78;
    const float sigReadyRatio = (spec.signatureCooldown > 0.0f)
        ? 1.0f - (state.signatureCooldown / spec.signatureCooldown)
        : 1.0f;
    drawStatBar(r, hx, hudBottom, barW - 20, 14, sigReadyRatio,
                state.signatureActiveTimer > 0.0f ? 250 : spec.r,
                state.signatureActiveTimer > 0.0f ? 204 : spec.g,
                state.signatureActiveTimer > 0.0f ? 21 : spec.b);
    hx += (barW - 20) + 16;

    const bool gbReady = (state.gamebreakerMeter >= 100.0f || state.gamebreakerTimer > 0.0f);
    drawText(r, hx, hudBottom, 2, gbReady ? "GB(Y)!" : "GB", gbReady ? 250 : 192, gbReady ? 204 : 132, gbReady ? 21 : 252);
    hx += gbReady ? 78 : 34;
    const float gbMaxDur = blitz::hasRelic(state, blitz::RelicId::IceInVeins) ? 10.0f : 8.0f;
    const float gbRatio = (state.gamebreakerTimer > 0.0f)
        ? (state.gamebreakerTimer / gbMaxDur)
        : (state.gamebreakerMeter / 100.0f);
    drawStatBar(r, hx, hudBottom, barW - 10, 14, gbRatio,
                gbReady ? 250 : 168, gbReady ? 204 : 85, gbReady ? 21 : 247);
    hx += (barW - 10) + 14;

    // Top-right Relic Chip Strip (inside safe zone, right of scorebug)
    const int safeRight = safe.x + safe.w - 8;
    int rx = bug.x + bug.w + 8;
    for (size_t ri = 0; ri < blitz::kRelics.size(); ++ri) {
        if (!state.ownedRelics[ri]) continue;
        const auto& rel = blitz::kRelics[ri];
        const int chipW = static_cast<int>(std::strlen(rel.hudBadge)) * 6 + 10;
        if (rx + chipW > safeRight) break;
        SDL_Rect chip{rx, hudTop + 2, chipW, 24};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 230);
        SDL_RenderFillRect(r, &chip);
        SDL_SetRenderDrawColor(r, rel.r, rel.g, rel.b, 255);
        SDL_RenderDrawRect(r, &chip);
        drawText(r, rx + 5, hudTop + 10, 1, rel.hudBadge, rel.r, rel.g, rel.b);
        rx += chipW + 5;
    }

    // Bottom-right Duo Synergy HUD Badges (inside safe zone)
    int dx = hx;
    for (size_t di = 0; di < blitz::kDuoRelics.size(); ++di) {
        if (!state.ownedDuos[di]) continue;
        const auto& duo = blitz::kDuoRelics[di];
        char duoTag[32];
        std::snprintf(duoTag, sizeof(duoTag), "DUO:%s", duo.hudBadge);
        const int badgeW = static_cast<int>(std::strlen(duoTag)) * 6 + 12;
        if (dx + badgeW > safeRight) break;
        SDL_Rect dBadge{dx, hudBottom - 3, badgeW, 20};
        SDL_SetRenderDrawColor(r, 66, 32, 6, 235);
        SDL_RenderFillRect(r, &dBadge);
        SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
        SDL_RenderDrawRect(r, &dBadge);
        drawText(r, dx + 6, hudBottom + 3, 1, duoTag, duo.r, duo.g, duo.b);
        dx += badgeW + 6;
    }

    // Center Banners
    if (state.phase == blitz::GamePhase::Halftime) {
        const auto& chaos = blitz::getHalftimeChaosSpec(state.activeHalftimeChaos);
        SDL_Rect banner{240, 240, 800, 210};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 245);
        SDL_RenderFillRect(r, &banner);
        SDL_SetRenderDrawColor(r, chaos.r, chaos.g, chaos.b, 255);
        SDL_RenderDrawRect(r, &banner);
        drawText(r, 380, 266, 3, "HALFTIME CHAOS! (30S)", 250, 204, 21);
        drawText(r, 330, 320, 3, chaos.name, chaos.r, chaos.g, chaos.b);
        drawText(r, 330, 368, 2, chaos.desc, 226, 232, 240);
        drawText(r, 360, 412, 2, "PRESS A / SPACE TO KICK OFF", 74, 222, 128);
    } else if (state.phase == blitz::GamePhase::PreSnap) {
        // Optional First-Drive Tutorial Overlay
        if (state.meta.tutorialEnabled && !state.tutorialDismissedThisRun) {
            SDL_Rect tut{870, 96, 376, 156};
            SDL_SetRenderDrawColor(r, 15, 23, 42, 232);
            SDL_RenderFillRect(r, &tut);
            SDL_SetRenderDrawColor(r, 56, 189, 248, 255);
            SDL_RenderDrawRect(r, &tut);
            drawText(r, 886, 108, 2, "QUICK CONTROLS (Y: HIDE)", 56, 189, 248);
            drawText(r, 886, 136, 1, "L-STICK : MOVE   RT/SHIFT : TURBO", 226, 232, 240);
            drawText(r, 886, 156, 1, "L/R     : PICK PLAY   A   : SNAP BALL", 250, 204, 21);
            drawText(r, 886, 176, 1, "X/B/LB/A: PASS TO RECEIVER BADGE", 226, 232, 240);
            drawText(r, 886, 196, 1, "RUN: X:STIFF B:SPIN/WALL LB:HURDLE A:DIVE", 226, 232, 240);
            drawText(r, 886, 216, 1, "Y (LIVE): CAPTAIN SIGNATURE ABILITY", 74, 222, 128);
        }

        // Pre-Snap Playbook Picker Bar (Offense or Defense)
        SDL_Rect pb{140, 548, 1000, 108};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 232);
        SDL_RenderFillRect(r, &pb);
        SDL_SetRenderDrawColor(r, state.playerOnOffense ? 250 : 56, state.playerOnOffense ? 204 : 189, state.playerOnOffense ? 21 : 248, 255);
        SDL_RenderDrawRect(r, &pb);
        if (state.playerOnOffense) {
            const auto& plays = blitz::getOffensePlayTable();
            const int selIdx = static_cast<int>(state.selectedOffensePlay);
            const int pageStart = (selIdx / 4) * 4;
            char pbHdr[96];
            std::snprintf(pbHdr, sizeof(pbHdr),
                          "OFFENSE PLAYBOOK [%s] (%d/2)  L/R: PLAY  RB: AUDIBLE  A: SNAP",
                          plays[static_cast<size_t>(selIdx)].formation, (selIdx / 4) + 1);
            drawText(r, 158, 558, 2, pbHdr, 250, 204, 21);
            for (int slot = 0; slot < 4; ++slot) {
                const int p = pageStart + slot;
                if (p >= static_cast<int>(plays.size())) break;
                const bool sel = (selIdx == p);
                const int cardX = 158 + slot * 244;
                SDL_Rect card{cardX, 584, 232, 62};
                SDL_SetRenderDrawColor(r, sel ? 30 : 9, sel ? 41 : 14, sel ? 59 : 28, 255);
                SDL_RenderFillRect(r, &card);
                SDL_SetRenderDrawColor(r, sel ? plays[static_cast<size_t>(p)].r : 71,
                                       sel ? plays[static_cast<size_t>(p)].g : 85,
                                       sel ? plays[static_cast<size_t>(p)].b : 105, 255);
                SDL_RenderDrawRect(r, &card);
                drawText(r, cardX + 10, 590, 2, plays[static_cast<size_t>(p)].name,
                         sel ? plays[static_cast<size_t>(p)].r : 226,
                         sel ? plays[static_cast<size_t>(p)].g : 232,
                         sel ? plays[static_cast<size_t>(p)].b : 240);
                drawText(r, cardX + 10, 616, 1, plays[static_cast<size_t>(p)].formation, 250, 204, 21);
                drawText(r, cardX + 10, 630, 1, plays[static_cast<size_t>(p)].desc, 148, 163, 184);
            }
        } else {
            drawText(r, 158, 558, 2, "DEFENSE PLAYBOOK (L/R: SELECT   A: SNAP   B/LB: SWITCH)", 56, 189, 248);
            const auto& dplays = blitz::getDefensePlayTable();
            for (size_t p = 0; p < dplays.size(); ++p) {
                const bool sel = (static_cast<int>(state.selectedDefensePlay) == static_cast<int>(p));
                const int cardX = 158 + static_cast<int>(p) * 244;
                SDL_Rect card{cardX, 584, 232, 60};
                SDL_SetRenderDrawColor(r, sel ? 30 : 9, sel ? 41 : 14, sel ? 59 : 28, 255);
                SDL_RenderFillRect(r, &card);
                SDL_SetRenderDrawColor(r, sel ? dplays[p].r : 71, sel ? dplays[p].g : 85, sel ? dplays[p].b : 105, 255);
                SDL_RenderDrawRect(r, &card);
                drawText(r, cardX + 10, 592, 2, dplays[p].name,
                         sel ? dplays[p].r : 226, sel ? dplays[p].g : 232, sel ? dplays[p].b : 240);
                drawText(r, cardX + 10, 620, 1, dplays[p].desc, 148, 163, 184);
            }
        }
    } else if (state.phase == blitz::GamePhase::PlayOver) {
        const char* msg = "PLAY OVER";
        uint8_t mr = 248, mg = 250, mb = 252;
        switch (state.lastOutcome) {
            case blitz::PlayOutcome::Touchdown:
                if (state.calloutBanner.find("2-PT") != std::string::npos) {
                    msg = "2-PT CONVERSION! +2";
                } else {
                    msg = "TOUCHDOWN! +7";
                }
                mr = 250; mg = 204; mb = 21;
                break;
            case blitz::PlayOutcome::FirstDown:
                msg = "FIRST DOWN!";
                mr = 74; mg = 222; mb = 128;
                break;
            case blitz::PlayOutcome::Tackled:
                msg = "TACKLED!";
                mr = 248; mg = 113; mb = 113;
                break;
            case blitz::PlayOutcome::Incomplete:
                msg = "INCOMPLETE PASS!";
                mr = 148; mg = 163; mb = 184;
                break;
            case blitz::PlayOutcome::TurnoverOnDowns:
                msg = "TURNOVER ON DOWNS!";
                mr = 239; mg = 68; mb = 68;
                break;
            case blitz::PlayOutcome::FumbleTurnover:
                msg = state.lastPlayWasInterception ? "INTERCEPTED! TURNOVER!" : "FUMBLE! TURNOVER!";
                mr = 249; mg = 115; mb = 22;
                break;
            default:
                break;
        }
        SDL_Rect banner{360, 316, 560, 72};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 235);
        SDL_RenderFillRect(r, &banner);
        drawText(r, 415, 340, 3, msg, mr, mg, mb);
        if (state.patChoiceAvailable) {
            drawText(r, 355, 282, 2, "X / LB: GO FOR 2PT BLITZ (5YD)  |  A: +1 KICK", 74, 222, 128);
        } else if (state.lateHitFlashTimer > 0.0f) {
            char hitBuf[64];
            std::snprintf(hitBuf, sizeof(hitBuf), "LATE HIT X%d! NO FLAGS! (%d/50)",
                          state.lateHitsThisPlay, state.meta.lateHits);
            drawText(r, 410, 282, 2, hitBuf, 249, 115, 22);
        } else {
            drawText(r, 385, 396, 1, "MOVE / X / B / Y / LB: UNLIMITED LATE HITS AFTER WHISTLE", 148, 163, 184);
        }
    } else if (state.phase == blitz::GamePhase::MatchOver) {
        const bool isRunEnd = (state.tournament.champion || state.tournament.eliminated);
        SDL_Rect banner{240, isRunEnd ? 200 : 260, 800, isRunEnd ? 310 : 190};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 244);
        SDL_RenderFillRect(r, &banner);
        char tokRewardBuf[64];
        std::snprintf(tokRewardBuf, sizeof(tokRewardBuf), "+%d TROPHY TOKENS (TOTAL: %d)",
                      state.lastTokensAwarded, state.meta.trophyTokens);
        if (state.tournament.champion) {
            SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 340, 224, 3, "TOURNAMENT CHAMPION!", 250, 204, 21);
            drawText(r, 360, 274, 2, tokRewardBuf, 74, 222, 128);
        } else if (state.tournament.eliminated) {
            SDL_SetRenderDrawColor(r, 239, 68, 68, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 360, 224, 3, "KNOCKED OUT OF BRACKET!", 239, 68, 68);
            drawText(r, 360, 274, 2, tokRewardBuf, 74, 222, 128);
        } else {
            SDL_SetRenderDrawColor(r, 74, 222, 128, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 340, 286, 3, "VICTORY! NEXT ROUND!", 74, 222, 128);
            drawText(r, 360, 336, 2, tokRewardBuf, 250, 204, 21);
            drawText(r, 370, 386, 2, "PRESS A / SPACE FOR BRACKET", 226, 232, 240);
        }
        if (isRunEnd) {
            const std::array<const char*, 3> opts{
                "NEW RUN (DRAFT)",
                "LOCKER ROOM",
                "MAIN TITLE"
            };
            for (int i = 0; i < 3; ++i) {
                const bool sel = (state.gameOverCursor == i);
                SDL_Rect optRect{390, 326 + i * 48, 500, 38};
                SDL_SetRenderDrawColor(r, sel ? 30 : 15, sel ? 41 : 23, sel ? 59 : 42, 255);
                SDL_RenderFillRect(r, &optRect);
                SDL_SetRenderDrawColor(r, sel ? 250 : 71, sel ? 204 : 85, sel ? 21 : 105, 255);
                SDL_RenderDrawRect(r, &optRect);
                drawText(r, 420, 337 + i * 48, 2, opts[static_cast<size_t>(i)],
                         sel ? 250 : 226, sel ? 204 : 232, sel ? 21 : 240);
            }
            drawText(r, 365, 480, 2, "UP/DOWN: SELECT   A/SPACE: CONFIRM", 148, 163, 184);
        }
    }
}

void renderControllerDisconnectOverlay(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_Rect dim{0, 0, 1280, 720};
    SDL_SetRenderDrawColor(r, 2, 6, 23, 210);
    SDL_RenderFillRect(r, &dim);

    SDL_Rect modal{240, 240, 800, 220};
    SDL_SetRenderDrawColor(r, 15, 23, 42, 250);
    SDL_RenderFillRect(r, &modal);
    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    SDL_RenderDrawRect(r, &modal);

    drawText(r, 330, 278, 3, "CONTROLLER DISCONNECTED", 250, 204, 21);
    if (state.controllerConnected) {
        drawText(r, 330, 342, 2, "CONTROLLER RECONNECTED!", 74, 222, 128);
        drawText(r, 330, 384, 2, "PRESS A TO RESUME MATCH", 226, 232, 240);
    } else {
        drawText(r, 290, 342, 2, "PLEASE RECONNECT GAMEPAD TO CONTINUE", 226, 232, 240);
        drawText(r, 350, 384, 2, "OR PRESS B / K FOR KEYBOARD", 148, 163, 184);
    }
}

void drawSettingsRows(SDL_Renderer* r, const blitz::GameState& state, int startX, int startY, int w, int activeRow) {
    char volBuf[48];
    char rumBuf[48];
    char dzBuf[48];
    char safeBuf[48];
    char tutBuf[48];
    std::snprintf(volBuf, sizeof(volBuf), "SFX VOLUME:       < %d PCT >", state.meta.sfxVolume);
    std::snprintf(rumBuf, sizeof(rumBuf), "RUMBLE:           < %s >", state.meta.rumbleEnabled ? "ON" : "OFF");
    std::snprintf(dzBuf, sizeof(dzBuf), "STICK DEADZONE:   < %d PCT >",
                  static_cast<int>(std::round(state.meta.stickDeadzone * 100.0f)));
    std::snprintf(safeBuf, sizeof(safeBuf), "HUD SAFE ZONE:    < %d PCT >", state.meta.hudSafeZonePct);
    std::snprintf(tutBuf, sizeof(tutBuf), "TUTORIAL HELP:    < %s >", state.meta.tutorialEnabled ? "ON" : "OFF");

    const std::array<const char*, 5> labels{volBuf, rumBuf, dzBuf, safeBuf, tutBuf};
    for (int i = 0; i < 5; ++i) {
        const bool sel = (activeRow == i);
        SDL_Rect rowRect{startX, startY + i * 44, w, 36};
        SDL_SetRenderDrawColor(r, sel ? 30 : 15, sel ? 41 : 23, sel ? 59 : 42, 255);
        SDL_RenderFillRect(r, &rowRect);
        SDL_SetRenderDrawColor(r, sel ? 250 : 71, sel ? 204 : 85, sel ? 21 : 105, 255);
        SDL_RenderDrawRect(r, &rowRect);
        drawText(r, startX + 20, startY + 10 + i * 44, 2, labels[static_cast<size_t>(i)],
                 sel ? 250 : 226, sel ? 204 : 232, sel ? 21 : 240);
    }
}

void renderTitleScreen(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawColor(r, 9, 14, 28, 255);
    SDL_RenderClear(r);

    // Subtle arcade turf accent stripe
    SDL_Rect stripe{0, 210, 1280, 6};
    SDL_SetRenderDrawColor(r, 34, 197, 94, 180);
    SDL_RenderFillRect(r, &stripe);

    const auto safe = blitz::computeSafeZoneRect(1280, 720, state.meta.hudSafeZonePct);
    drawText(r, std::max(180, safe.x + 140), std::max(80, safe.y + 48), 5, "BLITZ ROGUELITE", 250, 204, 21);
    drawText(r, std::max(260, safe.x + 220), std::max(150, safe.y + 118), 2,
             "5V5 NO-PENALTY ARCADE GRIDIRON  |  TOURNAMENT RUNS", 56, 189, 248);

    if (state.titleSettingsOpen) {
        SDL_Rect panel{300, 250, 680, 320};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 245);
        SDL_RenderFillRect(r, &panel);
        SDL_SetRenderDrawColor(r, 56, 189, 248, 255);
        SDL_RenderDrawRect(r, &panel);
        drawText(r, 470, 274, 3, "SETTINGS", 56, 189, 248);
        drawSettingsRows(r, state, 340, 324, 600, state.titleSettingsCursor);

        const bool backSel = (state.titleSettingsCursor == 5);
        SDL_Rect backRect{340, 548, 600, 36};
        SDL_SetRenderDrawColor(r, backSel ? 30 : 15, backSel ? 41 : 23, backSel ? 59 : 42, 255);
        SDL_RenderFillRect(r, &backRect);
        SDL_SetRenderDrawColor(r, backSel ? 250 : 71, backSel ? 204 : 85, backSel ? 21 : 105, 255);
        SDL_RenderDrawRect(r, &backRect);
        drawText(r, 560, 558, 2, "BACK (B / ESC)", backSel ? 250 : 226, backSel ? 204 : 232, backSel ? 21 : 240);
        drawText(r, 340, 620, 2, "UP/DOWN: SELECT   LEFT/RIGHT: ADJUST   B/ESC: BACK", 148, 163, 184);
        return;
    }

    const std::array<const char*, 4> items{
        "PLAY TOURNAMENT",
        "LOCKER ROOM",
        "SETTINGS",
        "QUIT"
    };
    for (int i = 0; i < 4; ++i) {
        const bool sel = (state.titleCursor == i);
        SDL_Rect btn{390, 270 + i * 64, 500, 48};
        SDL_SetRenderDrawColor(r, sel ? 30 : 15, sel ? 41 : 23, sel ? 59 : 42, 255);
        SDL_RenderFillRect(r, &btn);
        SDL_SetRenderDrawColor(r, sel ? 250 : 71, sel ? 204 : 85, sel ? 21 : 105, 255);
        SDL_RenderDrawRect(r, &btn);
        drawText(r, 430, 286 + i * 64, 2, items[static_cast<size_t>(i)],
                 sel ? 250 : 226, sel ? 204 : 232, sel ? 21 : 240);
    }

    char tokBuf[96];
    const char* modeLabel = (state.localPlayMode == blitz::LocalPlayMode::CouchCoOp) ? "COUCH CO-OP"
        : ((state.localPlayMode == blitz::LocalPlayMode::CouchVersus) ? "COUCH VERSUS" : "SOLO 1P");
    std::snprintf(tokBuf, sizeof(tokBuf), "TOKENS: %d  |  LOCAL: %s (%dP)",
                  state.meta.trophyTokens, modeLabel, state.localPlayerCount);
    drawText(r, std::max(40, safe.x + 20), std::min(670, safe.y + safe.h - 26), 2, tokBuf, 250, 204, 21);
    drawText(r, 560, std::min(670, safe.y + safe.h - 26), 2, "L/R: MODE  X: 2-4P  A: SELECT", 148, 163, 184);
}

void renderPauseOverlay(SDL_Renderer* r, const blitz::GameState& state) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_Rect dim{0, 0, 1280, 720};
    SDL_SetRenderDrawColor(r, 2, 6, 23, 195);
    SDL_RenderFillRect(r, &dim);

    SDL_Rect panel{300, 130, 680, 460};
    SDL_SetRenderDrawColor(r, 15, 23, 42, 248);
    SDL_RenderFillRect(r, &panel);
    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    SDL_RenderDrawRect(r, &panel);
    drawText(r, 540, 156, 3, "PAUSED", 250, 204, 21);

    const bool resumeSel = (state.pauseCursor == 0);
    SDL_Rect resumeRect{340, 212, 600, 38};
    SDL_SetRenderDrawColor(r, resumeSel ? 30 : 15, resumeSel ? 41 : 23, resumeSel ? 59 : 42, 255);
    SDL_RenderFillRect(r, &resumeRect);
    SDL_SetRenderDrawColor(r, resumeSel ? 250 : 71, resumeSel ? 204 : 85, resumeSel ? 21 : 105, 255);
    SDL_RenderDrawRect(r, &resumeRect);
    drawText(r, 360, 223, 2, "RESUME MATCH", resumeSel ? 250 : 74, resumeSel ? 204 : 222, resumeSel ? 21 : 128);

    drawSettingsRows(r, state, 340, 260, 600, (state.pauseCursor >= 1 && state.pauseCursor <= 5) ? (state.pauseCursor - 1) : -1);

    const bool quitSel = (state.pauseCursor == 6);
    SDL_Rect quitRect{340, 488, 600, 38};
    SDL_SetRenderDrawColor(r, quitSel ? 30 : 15, quitSel ? 41 : 23, quitSel ? 59 : 42, 255);
    SDL_RenderFillRect(r, &quitRect);
    SDL_SetRenderDrawColor(r, quitSel ? 239 : 71, quitSel ? 68 : 85, quitSel ? 68 : 105, 255);
    SDL_RenderDrawRect(r, &quitRect);
    drawText(r, 360, 499, 2, "QUIT TO TITLE", quitSel ? 248 : 226, quitSel ? 113 : 232, quitSel ? 113 : 240);

    drawText(r, 340, 544, 2, "START/ESC/B: RESUME   LEFT/RIGHT: TUNE", 148, 163, 184);
}

void renderPhaseScene(SDL_Renderer* r, const blitz::GameState& state, blitz::GamePhase phase) {
    if (phase == blitz::GamePhase::Title) {
        renderTitleScreen(r, state);
    } else if (phase == blitz::GamePhase::Draft) {
        renderDraftScreen(r, state);
    } else if (phase == blitz::GamePhase::LockerRoom) {
        renderLockerRoomScreen(r, state);
    } else if (phase == blitz::GamePhase::Bracket) {
        renderBracketScreen(r, state);
    } else if (phase == blitz::GamePhase::RelicDraft) {
        renderRelicDraftScreen(r, state);
    } else if (phase == blitz::GamePhase::CursePact) {
        renderCursePactScreen(r, state);
    } else {
        renderField(r, state);
    }
}

void renderAchievementToast(SDL_Renderer* r, const blitz::GameState& state) {
    if (state.achievementStore.toastQueue.empty()) return;

    const auto& toast = state.achievementStore.toastQueue.front();
    const float elapsed = toast.duration - toast.timer;
    float slideT = 1.0f;
    if (elapsed < 0.25f) {
        slideT = std::clamp(elapsed / 0.25f, 0.0f, 1.0f);
    } else if (toast.timer < 0.30f) {
        slideT = std::clamp(toast.timer / 0.30f, 0.0f, 1.0f);
    }

    const int toastW = 352;
    const int toastH = 74;
    const int targetX = 1280 - toastW - 18;
    const int hiddenX = 1286;
    const int toastX = hiddenX + static_cast<int>(static_cast<float>(targetX - hiddenX) * slideT);
    const int toastY = 18;

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_Rect bg{toastX, toastY, toastW, toastH};
    SDL_SetRenderDrawColor(r, 15, 23, 42, 238);
    SDL_RenderFillRect(r, &bg);

    SDL_Rect accent{toastX, toastY, 8, toastH};
    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    SDL_RenderFillRect(r, &accent);

    SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
    SDL_RenderDrawRect(r, &bg);

    drawText(r, toastX + 20, toastY + 10, 1, "ACHIEVEMENT UNLOCKED", 250, 204, 21);
    drawText(r, toastX + 20, toastY + 26, 2, toast.title.c_str(), 248, 250, 252);
    drawText(r, toastX + 20, toastY + 50, 1, toast.subtitle.c_str(), 148, 163, 184);
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) != 0) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Blitz Roguelite - Arcade Gridiron",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    std::array<SDL_GameController*, blitz::kMaxLocalPlayers> controllers{};
    std::array<SDL_JoystickID, blitz::kMaxLocalPlayers> controllerIds{-1, -1, -1, -1};
    auto openControllerSlot = [&](int deviceIndex) -> int {
        if (!SDL_IsGameController(deviceIndex)) return -1;
        SDL_GameController* gc = SDL_GameControllerOpen(deviceIndex);
        if (!gc) return -1;
        SDL_Joystick* joy = SDL_GameControllerGetJoystick(gc);
        SDL_JoystickID jid = joy ? SDL_JoystickInstanceID(joy) : -1;
        for (int s = 0; s < blitz::kMaxLocalPlayers; ++s) {
            if (controllers[static_cast<size_t>(s)] && controllerIds[static_cast<size_t>(s)] == jid) {
                SDL_GameControllerClose(gc);
                return -1;
            }
        }
        for (int s = 0; s < blitz::kMaxLocalPlayers; ++s) {
            if (!controllers[static_cast<size_t>(s)]) {
                controllers[static_cast<size_t>(s)] = gc;
                controllerIds[static_cast<size_t>(s)] = jid;
                return s;
            }
        }
        SDL_GameControllerClose(gc);
        return -1;
    };
    auto findControllerSlotById = [&](SDL_JoystickID jid) -> int {
        for (int s = 0; s < blitz::kMaxLocalPlayers; ++s) {
            if (controllers[static_cast<size_t>(s)] && controllerIds[static_cast<size_t>(s)] == jid) {
                return s;
            }
        }
        return -1;
    };

    blitz::GameState state{};
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        const int slot = openControllerSlot(i);
        if (slot >= 0) {
            blitz::onControllerConnected(state, slot);
        }
    }
    std::string metaSavePath;
    std::string achievementsPath;
    if (char* prefPath = SDL_GetPrefPath("drtootsie", "blitz-roguelite")) {
        metaSavePath = std::string(prefPath) + "meta_save.ini";
        achievementsPath = std::string(prefPath) + "achievements.json";
        SDL_free(prefPath);
        blitz::loadMetaProfileFromFile(metaSavePath, state.meta);
        blitz::loadAchievementsJsonFromFile(achievementsPath, state.achievementStore);
    }
    state.phase = blitz::GamePhase::Title;

    blitz::AudioEngine audio{};
    audio.init(state.meta.sfxVolume);

    bool running = true;
    std::array<bool, blitz::kMaxLocalPlayers> prevLeftAxis{};
    std::array<bool, blitz::kMaxLocalPlayers> prevRightAxis{};
    std::array<bool, blitz::kMaxLocalPlayers> prevUpAxis{};
    std::array<bool, blitz::kMaxLocalPlayers> prevDownAxis{};
    // Tap (<0.18s) = Lob pass, Hold (>=0.18s) = Bullet laser pass behind LOS
    int passHoldBtn = -1; // 0=X, 1=B, 2=LB, 3=A
    float passHoldSec = 0.0f;
    bool passHoldFired = false;
    uint64_t last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        if (dt > 0.05f) dt = 0.05f;
        last = now;

        std::array<blitz::InputState, blitz::kMaxLocalPlayers> inputs{};
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_APP_WILLENTERBACKGROUND || e.type == SDL_APP_DIDENTERBACKGROUND ||
                e.type == SDL_APP_TERMINATING) {
                blitz::onAppSuspend(state, metaSavePath);
            }
            if (e.type == SDL_APP_WILLENTERFOREGROUND || e.type == SDL_APP_DIDENTERFOREGROUND) {
                blitz::onAppResume(state);
            }
            if (e.type == SDL_CONTROLLERDEVICEADDED) {
                const int slot = openControllerSlot(e.cdevice.which);
                if (slot >= 0) {
                    blitz::onControllerConnected(state, slot);
                }
            }
            if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                const int slot = findControllerSlotById(e.cdevice.which);
                if (slot >= 0) {
                    SDL_GameControllerClose(controllers[static_cast<size_t>(slot)]);
                    controllers[static_cast<size_t>(slot)] = nullptr;
                    controllerIds[static_cast<size_t>(slot)] = -1;
                    blitz::onControllerDisconnected(state, slot);
                }
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                auto& p1 = inputs[0];
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: case SDLK_p: p1.pausePressed = true; break;
                    case SDLK_LEFT: case SDLK_a: p1.navLeftPressed = true; break;
                    case SDLK_RIGHT: case SDLK_d: p1.navRightPressed = true; break;
                    case SDLK_UP: case SDLK_w: p1.navUpPressed = true; break;
                    case SDLK_DOWN: case SDLK_s: p1.navDownPressed = true; break;
                    case SDLK_SPACE: case SDLK_RETURN: p1.actionAPressed = true; break;
                    case SDLK_j: case SDLK_1: p1.actionXPressed = true; break;
                    case SDLK_k: case SDLK_2: p1.actionBPressed = true; break;
                    case SDLK_l: case SDLK_e: p1.actionYPressed = true; break;
                    case SDLK_q: case SDLK_f: p1.actionLBPressed = true; break;
                    case SDLK_r: p1.actionRBPressed = true; break;
                    case SDLK_TAB: p1.backToDraftPressed = true; break;
                    default: break;
                }
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                const int slot = findControllerSlotById(e.cbutton.which);
                if (slot >= 0) {
                    auto& in = inputs[static_cast<size_t>(slot)];
                    switch (e.cbutton.button) {
                        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: in.navLeftPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: in.navRightPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_DPAD_UP: in.navUpPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: in.navDownPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_A: in.actionAPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_X: in.actionXPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_B: in.actionBPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_Y: in.actionYPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: in.actionLBPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: in.actionRBPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_BACK: in.backToDraftPressed = true; break;
                        case SDL_CONTROLLER_BUTTON_START: in.pausePressed = true; break;
                        default: break;
                    }
                }
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) inputs[0].moveX -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) inputs[0].moveX += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) inputs[0].moveY -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) inputs[0].moveY += 1.0f;
        if (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) inputs[0].turboHeld = true;

        for (int s = 0; s < blitz::kMaxLocalPlayers; ++s) {
            SDL_GameController* gc = controllers[static_cast<size_t>(s)];
            if (!gc) continue;
            auto& in = inputs[static_cast<size_t>(s)];
            const float ax = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            const float ay = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            float dzX = 0.0f;
            float dzY = 0.0f;
            blitz::applyRadialDeadzone(ax, ay, state.meta.stickDeadzone, dzX, dzY);
            if (std::fabs(dzX) > 0.0f || std::fabs(dzY) > 0.0f) {
                in.moveX = dzX;
                in.moveY = dzY;
            }
            if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) in.moveX = -1.0f;
            if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) in.moveX = 1.0f;
            if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP)) in.moveY = -1.0f;
            if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) in.moveY = 1.0f;

            const int16_t rt = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || rt > 8000) {
                in.turboHeld = true;
            }

            // Edge-detect left stick flicks for menu/draft selection
            const bool leftNow = ax < -0.55f;
            const bool rightNow = ax > 0.55f;
            const bool upNow = ay < -0.55f;
            const bool downNow = ay > 0.55f;
            if (leftNow && !prevLeftAxis[static_cast<size_t>(s)]) in.navLeftPressed = true;
            if (rightNow && !prevRightAxis[static_cast<size_t>(s)]) in.navRightPressed = true;
            if (upNow && !prevUpAxis[static_cast<size_t>(s)]) in.navUpPressed = true;
            if (downNow && !prevDownAxis[static_cast<size_t>(s)]) in.navDownPressed = true;
            prevLeftAxis[static_cast<size_t>(s)] = leftNow;
            prevRightAxis[static_cast<size_t>(s)] = rightNow;
            prevUpAxis[static_cast<size_t>(s)] = upNow;
            prevDownAxis[static_cast<size_t>(s)] = downNow;
        }

        // Lob vs Bullet tap-vs-hold detection for primary Offense QB behind LOS
        const int offSlot = blitz::getPrimaryOffenseSlot(state);
        const bool isVersusMode = (state.localPlayMode == blitz::LocalPlayMode::CouchVersus &&
                                   state.localPlayerCount >= 2);
        const float losXf = blitz::yardToX(state.lineOfScrimmageYards);
        const bool canPassBehindLos = (state.phase == blitz::GamePhase::LivePlay &&
                                       (state.playerOnOffense || isVersusMode) &&
                                       !state.ball.inFlight &&
                                       state.ball.carrierIndex == 0 &&
                                       state.offense[0].x < losXf &&
                                       state.playElapsed > 0.12f);
        if (canPassBehindLos) {
            auto& offInp = inputs[static_cast<size_t>(offSlot)];
            auto isBtnHeld = [&](int btn) -> bool {
                if (offSlot == 0) {
                    if (btn == 0 && (keys[SDL_SCANCODE_J] || keys[SDL_SCANCODE_1])) return true;
                    if (btn == 1 && (keys[SDL_SCANCODE_K] || keys[SDL_SCANCODE_2])) return true;
                    if (btn == 2 && (keys[SDL_SCANCODE_Q] || keys[SDL_SCANCODE_F])) return true;
                    if (btn == 3 && (keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_RETURN])) return true;
                }
                SDL_GameController* gcOff = controllers[static_cast<size_t>(offSlot)];
                if (!gcOff) return false;
                if (btn == 0) return SDL_GameControllerGetButton(gcOff, SDL_CONTROLLER_BUTTON_X) != 0;
                if (btn == 1) return SDL_GameControllerGetButton(gcOff, SDL_CONTROLLER_BUTTON_B) != 0;
                if (btn == 2) return SDL_GameControllerGetButton(gcOff, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
                if (btn == 3) return SDL_GameControllerGetButton(gcOff, SDL_CONTROLLER_BUTTON_A) != 0;
                return false;
            };
            if (passHoldBtn < 0) {
                if (offInp.actionXPressed) { passHoldBtn = 0; passHoldSec = 0.0f; passHoldFired = false; offInp.actionXPressed = false; }
                else if (offInp.actionBPressed) { passHoldBtn = 1; passHoldSec = 0.0f; passHoldFired = false; offInp.actionBPressed = false; }
                else if (offInp.actionLBPressed) { passHoldBtn = 2; passHoldSec = 0.0f; passHoldFired = false; offInp.actionLBPressed = false; }
                else if (offInp.actionAPressed) { passHoldBtn = 3; passHoldSec = 0.0f; passHoldFired = false; offInp.actionAPressed = false; }
            }
            if (passHoldBtn >= 0 && !passHoldFired) {
                const bool heldNow = isBtnHeld(passHoldBtn);
                passHoldSec += dt;
                if (heldNow && passHoldSec >= 0.18f) {
                    offInp.bulletPassRequested = true;
                    if (passHoldBtn == 0) offInp.actionXPressed = true;
                    if (passHoldBtn == 1) offInp.actionBPressed = true;
                    if (passHoldBtn == 2) offInp.actionLBPressed = true;
                    if (passHoldBtn == 3) offInp.actionAPressed = true;
                    passHoldFired = true;
                } else if (!heldNow) {
                    offInp.bulletPassRequested = false;
                    if (passHoldBtn == 0) offInp.actionXPressed = true;
                    if (passHoldBtn == 1) offInp.actionBPressed = true;
                    if (passHoldBtn == 2) offInp.actionLBPressed = true;
                    if (passHoldBtn == 3) offInp.actionAPressed = true;
                    passHoldBtn = -1;
                }
            } else if (passHoldBtn >= 0 && !isBtnHeld(passHoldBtn)) {
                passHoldBtn = -1;
                passHoldFired = false;
            }
        } else {
            passHoldBtn = -1;
            passHoldSec = 0.0f;
            passHoldFired = false;
        }

        blitz::stepGame(state, inputs, dt);
        if (state.quitRequested) {
            running = false;
        }
        audio.setVolume(state.meta.sfxVolume);
        if (state.pendingSfxMask != 0) {
            audio.playMask(state.pendingSfxMask);
            state.pendingSfxMask = 0;
        }
        if (state.pendingRumbleMs > 0) {
            if (state.meta.rumbleEnabled) {
                for (int s = 0; s < blitz::kMaxLocalPlayers; ++s) {
                    if (controllers[static_cast<size_t>(s)]) {
                        SDL_GameControllerRumble(controllers[static_cast<size_t>(s)], state.pendingRumbleLow,
                                                 state.pendingRumbleHigh, state.pendingRumbleMs);
                    }
                }
            }
            state.pendingRumbleLow = 0;
            state.pendingRumbleHigh = 0;
            state.pendingRumbleMs = 0;
        }
        if (state.metaDirty && !metaSavePath.empty()) {
            blitz::saveMetaProfileToFile(state.meta, metaSavePath);
            state.metaDirty = false;
        }
        if (state.achievementStore.dirty && !achievementsPath.empty()) {
            blitz::saveAchievementsJsonToFile(state.achievementStore, achievementsPath);
            state.achievementStore.dirty = false;
        }
        if (state.phase == blitz::GamePhase::Paused) {
            renderPhaseScene(renderer, state, state.pausedFromPhase);
            renderPauseOverlay(renderer, state);
        } else {
            renderPhaseScene(renderer, state, state.phase);
        }
        renderAchievementToast(renderer, state);
        if (state.controllerDisconnectedPause) {
            renderControllerDisconnectOverlay(renderer, state);
        }
        SDL_RenderPresent(renderer);
    }

    audio.shutdown();
    for (auto* gc : controllers) {
        if (gc) SDL_GameControllerClose(gc);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
