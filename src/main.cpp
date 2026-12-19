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

    SDL_SetRenderDrawColor(r, 226, 232, 240, 255);
    SDL_RenderDrawRect(r, &field);

    // Defense players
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
            SDL_SetRenderDrawColor(r, 220, 38, 38, 255);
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
    char hudBuf[96];
    const int toGo = static_cast<int>(std::max(1.0f, std::round(state.firstDownLineYards - state.lineOfScrimmageYards)));
    std::snprintf(hudBuf, sizeof(hudBuf), "OFF %d - %d DEF   DOWN %d & %d   YD %d",
                  state.scoreOffense, state.scoreDefense, state.down, toGo,
                  static_cast<int>(std::round(state.lineOfScrimmageYards)));
    drawText(r, 80, 24, 2, hudBuf, 248, 250, 252);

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
    if (state.phase == blitz::GamePhase::PreSnap) {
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
