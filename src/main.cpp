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

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

// Compact 5x7 bitmap font for uppercase arcade HUD & draft cards (no SDL_ttf dependency)
struct Glyph5x7 {
    char ch;
    uint8_t rows[7];
};

constexpr std::array<Glyph5x7, 46> kFont5x7{{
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
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}}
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

    drawText(r, 320, 44, 4, "BLITZ ROGUELITE", 250, 204, 21);
    drawText(r, 345, 92, 2, "CAPTAIN & ARCHETYPE DRAFT", 148, 163, 184);

    const int cardW = 268;
    const int cardH = 420;
    const int gap = 24;
    const int startX = (1280 - (4 * cardW + 3 * gap)) / 2;
    const int cardY = 148;

    for (size_t i = 0; i < blitz::kArchetypes.size(); ++i) {
        const auto& spec = blitz::kArchetypes[i];
        const bool selected = (static_cast<size_t>(state.selectedArchetype) == i);
        const int cx = startX + static_cast<int>(i) * (cardW + gap);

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
        SDL_Rect emblem{cx + 20, cardY + 20, 40, 40};
        SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
        SDL_RenderFillRect(r, &emblem);

        drawText(r, cx + 72, cardY + 22, 2, spec.roleTag, 148, 163, 184);
        drawText(r, cx + 20, cardY + 76, 3, spec.name, spec.r, spec.g, spec.b);

        // Stat bars
        drawText(r, cx + 20, cardY + 126, 2, "SPD", 226, 232, 240);
        drawStatBar(r, cx + 76, cardY + 128, 168, 12, spec.turboSpeed / 560.0f, spec.r, spec.g, spec.b);

        drawText(r, cx + 20, cardY + 160, 2, "PAS", 226, 232, 240);
        drawStatBar(r, cx + 76, cardY + 162, 168, 12, spec.passSpeed / 950.0f, spec.r, spec.g, spec.b);

        drawText(r, cx + 20, cardY + 194, 2, "HIT", 226, 232, 240);
        drawStatBar(r, cx + 76, cardY + 196, 168, 12, spec.tackleForce / 1.7f, spec.r, spec.g, spec.b);

        drawText(r, cx + 20, cardY + 228, 2, "CAT", 226, 232, 240);
        drawStatBar(r, cx + 76, cardY + 230, 168, 12, spec.catchRadius / 44.0f, spec.r, spec.g, spec.b);

        // Signature box
        SDL_Rect sigBox{cx + 16, cardY + 276, cardW - 32, 118};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
        SDL_RenderFillRect(r, &sigBox);
        drawText(r, cx + 26, cardY + 288, 2, "SIGNATURE (Y):", 250, 204, 21);
        drawText(r, cx + 26, cardY + 314, 2, spec.signatureName, spec.r, spec.g, spec.b);
        drawText(r, cx + 26, cardY + 344, 1, spec.signatureDesc, 203, 213, 225);
    }

    drawText(r, 230, 616, 2, "D-PAD / STICK: PICK    A / SPACE: DRAFT & PLAY", 226, 232, 240);
    drawText(r, 245, 650, 2, "IN-GAME: X/B/A PASS   RB TURBO   Y SIGNATURE", 148, 163, 184);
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
    std::snprintf(ownedBuf, sizeof(ownedBuf), "OWNED RELICS: %d/6   DUO SYNERGIES: %d/3",
                  blitz::countOwnedRelics(state), blitz::countOwnedDuos(state));
    drawText(r, 340, 548, 2, ownedBuf, 203, 213, 225);
    drawText(r, 280, 616, 2, "D-PAD / STICK: PICK    A / SPACE: EQUIP RELIC", 226, 232, 240);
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

    const auto& spec = blitz::getArchetypeSpec(state.selectedArchetype);

    // Turf
    SDL_Rect field{
        static_cast<int>(blitz::kFieldLeftX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, 20, 83, 45, 255);
    SDL_RenderFillRect(r, &field);

    // Left & Right Endzones
    SDL_Rect leftEz{
        static_cast<int>(blitz::kFieldLeftX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kGoalLeftX - blitz::kFieldLeftX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, 30, 58, 138, 255);
    SDL_RenderFillRect(r, &leftEz);

    SDL_Rect rightEz{
        static_cast<int>(blitz::kGoalRightX) + shakeX,
        static_cast<int>(blitz::kFieldTopY) + shakeY,
        static_cast<int>(blitz::kFieldRightX - blitz::kGoalRightX),
        static_cast<int>(blitz::kFieldBottomY - blitz::kFieldTopY)
    };
    SDL_SetRenderDrawColor(r, 127, 29, 29, 255);
    SDL_RenderFillRect(r, &rightEz);

    // Yard lines every 10 yards
    SDL_SetRenderDrawColor(r, 134, 239, 172, 110);
    for (int yd = 0; yd <= 100; yd += 10) {
        const int lx = static_cast<int>(blitz::yardToX(static_cast<float>(yd))) + shakeX;
        SDL_RenderDrawLine(r, lx, static_cast<int>(blitz::kFieldTopY) + shakeY,
                           lx, static_cast<int>(blitz::kFieldBottomY) + shakeY);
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

    if (blitz::hasRelic(state, blitz::RelicId::BumperWalls) ||
        blitz::isHalftimeChaosActive(state, blitz::HalftimeChaosId::BumperTurf)) {
        SDL_SetRenderDrawColor(r, 74, 222, 128, 255);
        SDL_Rect topRail{static_cast<int>(blitz::kFieldLeftX) + shakeX,
                         static_cast<int>(blitz::kFieldTopY) + shakeY - 3,
                         static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX), 4};
        SDL_Rect botRail{static_cast<int>(blitz::kFieldLeftX) + shakeX,
                         static_cast<int>(blitz::kFieldBottomY) + shakeY,
                         static_cast<int>(blitz::kFieldRightX - blitz::kFieldLeftX), 4};
        SDL_RenderFillRect(r, &topRail);
        SDL_RenderFillRect(r, &botRail);
    }

    SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
    SDL_RenderDrawRect(r, &field);

    // Defense players (colored by current rival/boss TeamSpec)
    const auto& opp = blitz::getTeamSpec(blitz::getCurrentOpponentId(state));
    for (const auto& def : state.defense) {
        const int s = static_cast<int>(def.radius * 2.0f);
        SDL_Rect pr{
            static_cast<int>(def.x - def.radius) + shakeX,
            static_cast<int>(def.y - def.radius) + shakeY,
            s, s
        };
        if (def.stunTimer > 0.0f) {
            SDL_SetRenderDrawColor(r, 148, 163, 184, 255);
        } else {
            SDL_SetRenderDrawColor(r, opp.r, opp.g, opp.b, 255);
        }
        SDL_RenderFillRect(r, &pr);
    }

    // Offense players
    for (size_t i = 0; i < state.offense.size(); ++i) {
        const auto& off = state.offense[i];
        const int s = static_cast<int>(off.radius * 2.0f);
        SDL_Rect pr{
            static_cast<int>(off.x - off.radius) + shakeX,
            static_cast<int>(off.y - off.radius) + shakeY,
            s, s
        };
        if (static_cast<int>(i) == state.controlledOffenseIndex) {
            SDL_SetRenderDrawColor(r, spec.r, spec.g, spec.b, 255);
            SDL_RenderFillRect(r, &pr);
            SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
            SDL_Rect ring{pr.x - 3, pr.y - 3, pr.w + 6, pr.h + 6};
            SDL_RenderDrawRect(r, &ring);
        } else {
            SDL_SetRenderDrawColor(r, 59, 130, 246, 255);
            SDL_RenderFillRect(r, &pr);
        }

        // Pass button prompts above WRs when QB has ball
        if (state.phase == blitz::GamePhase::LivePlay && !state.ball.inFlight &&
            state.ball.carrierIndex == 0 && i > 0) {
            const char* tag = (i == 1) ? "X" : "B";
            drawText(r, pr.x + 10, pr.y - 18, 2, tag, 250, 204, 21);
        }
    }

    // Ball
    SDL_Rect ballRect{
        static_cast<int>(state.ball.x - 7.0f) + shakeX,
        static_cast<int>(state.ball.y - 5.0f) + shakeY,
        14, 10
    };
    SDL_SetRenderDrawColor(r, 245, 158, 11, 255);
    SDL_RenderFillRect(r, &ballRect);

    // Top HUD
    char hudBuf[128];
    const int toGo = static_cast<int>(std::max(1.0f, std::round(state.firstDownLineYards - state.lineOfScrimmageYards)));
    std::snprintf(hudBuf, sizeof(hudBuf), "R%d/4 VS %s   OFF %d - %d DEF (TO %d)   DN %d & %d   YD %d",
                  state.tournament.currentRound + 1, opp.name,
                  state.scoreOffense, state.scoreDefense, blitz::getMatchTargetScore(state),
                  state.down, toGo,
                  static_cast<int>(std::round(state.lineOfScrimmageYards)));
    drawText(r, 80, 24, 2, hudBuf, 248, 250, 252);

    if (state.halftimeChaosTimer > 0.0f && state.activeHalftimeChaos != blitz::HalftimeChaosId::None) {
        const auto& chaos = blitz::getHalftimeChaosSpec(state.activeHalftimeChaos);
        char chaosBuf[96];
        std::snprintf(chaosBuf, sizeof(chaosBuf), "CHAOS: %s (%dS)",
                      chaos.name, static_cast<int>(std::ceil(state.halftimeChaosTimer)));
        drawText(r, 80, 52, 2, chaosBuf, chaos.r, chaos.g, chaos.b);
    } else if (blitz::countOwnedCurses(state) > 0) {
        char curseHud[64];
        std::snprintf(curseHud, sizeof(curseHud), "CURSE PACT ACTIVE (%d)", blitz::countOwnedCurses(state));
        drawText(r, 80, 52, 2, curseHud, 244, 63, 94);
    }

    // Archetype + Turbo + Signature HUD
    drawText(r, 80, 668, 2, spec.name, spec.r, spec.g, spec.b);
    drawText(r, 300, 668, 2, "TURBO", 226, 232, 240);
    drawStatBar(r, 375, 668, 180, 14, state.turboMeter / 100.0f, 249, 115, 22);

    drawText(r, 600, 668, 2, "SIG (Y)", 250, 204, 21);
    const float sigReadyRatio = (spec.signatureCooldown > 0.0f)
        ? 1.0f - (state.signatureCooldown / spec.signatureCooldown)
        : 1.0f;
    drawStatBar(r, 705, 668, 180, 14, sigReadyRatio,
                state.signatureActiveTimer > 0.0f ? 250 : spec.r,
                state.signatureActiveTimer > 0.0f ? 204 : spec.g,
                state.signatureActiveTimer > 0.0f ? 21 : spec.b);

    drawText(r, 930, 668, 2, "TAB/BACK: DRAFT", 148, 163, 184);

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
        SDL_Rect banner{350, 320, 580, 64};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 220);
        SDL_RenderFillRect(r, &banner);
        drawText(r, 388, 344, 2, "PRESS A / SPACE TO SNAP BALL", 250, 204, 21);
    } else if (state.phase == blitz::GamePhase::PlayOver) {
        const char* msg = "PLAY OVER";
        uint8_t mr = 248, mg = 250, mb = 252;
        switch (state.lastOutcome) {
            case blitz::PlayOutcome::Touchdown:
                msg = "TOUCHDOWN! +7";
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
            default:
                break;
        }
        SDL_Rect banner{360, 316, 560, 72};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 235);
        SDL_RenderFillRect(r, &banner);
        drawText(r, 415, 340, 3, msg, mr, mg, mb);
    } else if (state.phase == blitz::GamePhase::MatchOver) {
        SDL_Rect banner{240, 260, 800, 170};
        SDL_SetRenderDrawColor(r, 15, 23, 42, 240);
        SDL_RenderFillRect(r, &banner);
        if (state.tournament.champion) {
            SDL_SetRenderDrawColor(r, 250, 204, 21, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 340, 292, 3, "TOURNAMENT CHAMPION!", 250, 204, 21);
            drawText(r, 370, 356, 2, "PRESS A / SPACE FOR NEW RUN", 226, 232, 240);
        } else if (state.tournament.eliminated) {
            SDL_SetRenderDrawColor(r, 239, 68, 68, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 360, 292, 3, "KNOCKED OUT OF BRACKET!", 239, 68, 68);
            drawText(r, 370, 356, 2, "PRESS A / SPACE TO RETRY", 226, 232, 240);
        } else {
            SDL_SetRenderDrawColor(r, 74, 222, 128, 255);
            SDL_RenderDrawRect(r, &banner);
            drawText(r, 340, 292, 3, "VICTORY! NEXT ROUND!", 74, 222, 128);
            drawText(r, 370, 356, 2, "PRESS A / SPACE FOR BRACKET", 226, 232, 240);
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Blitz Roguelite - Arcade Gridiron",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { controller = SDL_GameControllerOpen(i); break; }
    }

    blitz::GameState state{};
    bool running = true;
    bool prevLeftAxis = false;
    bool prevRightAxis = false;
    uint64_t last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        if (dt > 0.05f) dt = 0.05f;
        last = now;

        blitz::InputState input{};
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_CONTROLLERDEVICEADDED && !controller && SDL_IsGameController(e.cdevice.which)) {
                controller = SDL_GameControllerOpen(e.cdevice.which);
            }
            if (e.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                }
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_LEFT: case SDLK_a: input.navLeftPressed = true; break;
                    case SDLK_RIGHT: case SDLK_d: input.navRightPressed = true; break;
                    case SDLK_SPACE: case SDLK_RETURN: input.actionAPressed = true; break;
                    case SDLK_j: case SDLK_1: input.actionXPressed = true; break;
                    case SDLK_k: case SDLK_2: input.actionBPressed = true; break;
                    case SDLK_l: case SDLK_e: input.actionYPressed = true; break;
                    case SDLK_TAB: input.backToDraftPressed = true; break;
                    default: break;
                }
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: input.navLeftPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: input.navRightPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_A: input.actionAPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_X: input.actionXPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_B: input.actionBPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_Y: input.actionYPressed = true; break;
                    case SDL_CONTROLLER_BUTTON_BACK: input.backToDraftPressed = true; break;
                    default: break;
                }
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) input.moveX -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) input.moveX += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) input.moveY -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) input.moveY += 1.0f;
        if (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) input.turboHeld = true;

        if (controller) {
            const float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            const float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (std::fabs(ax) > 0.2f) input.moveX = ax;
            if (std::fabs(ay) > 0.2f) input.moveY = ay;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) input.moveX = -1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) input.moveX = 1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP)) input.moveY = -1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) input.moveY = 1.0f;

            const int16_t rt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || rt > 8000) {
                input.turboHeld = true;
            }

            // Edge-detect left stick horizontal flicks for draft selection
            const bool leftNow = ax < -0.55f;
            const bool rightNow = ax > 0.55f;
            if (leftNow && !prevLeftAxis) input.navLeftPressed = true;
            if (rightNow && !prevRightAxis) input.navRightPressed = true;
            prevLeftAxis = leftNow;
            prevRightAxis = rightNow;
        }

        blitz::stepGame(state, input, dt);

        if (state.phase == blitz::GamePhase::Draft) {
            renderDraftScreen(renderer, state);
        } else if (state.phase == blitz::GamePhase::Bracket) {
            renderBracketScreen(renderer, state);
        } else if (state.phase == blitz::GamePhase::RelicDraft) {
            renderRelicDraftScreen(renderer, state);
        } else if (state.phase == blitz::GamePhase::CursePact) {
            renderCursePactScreen(renderer, state);
        } else {
            renderField(renderer, state);
        }
        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
