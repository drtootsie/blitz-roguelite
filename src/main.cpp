#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif
#include "archetypes.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Blitz Roguelite - Arcade Sports",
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

    blitz::CaptainState captain;
    float px = 320.0f, py = 360.0f;
    float bx = 640.0f, by = 360.0f, bvx = 220.0f, bvy = 140.0f;
    bool running = true;
    uint64_t last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        if (dt > 0.05f) dt = 0.05f;
        last = now;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_1: captain.selectArchetype(blitz::CaptainArchetype::Speedster); break;
                    case SDLK_2: captain.selectArchetype(blitz::CaptainArchetype::Enforcer); break;
                    case SDLK_3: captain.selectArchetype(blitz::CaptainArchetype::Sharpshooter); break;
                    case SDLK_4: captain.selectArchetype(blitz::CaptainArchetype::Playmaker); break;
                    case SDLK_TAB: captain.cycleArchetype(); break;
                    case SDLK_SPACE: captain.tryActivateSignature(); break;
                    default: break;
                }
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_A) {
                    captain.tryActivateSignature();
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
                    captain.cycleArchetype();
                }
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        float dx = 0.0f, dy = 0.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) dx -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) dx += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) dy -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) dy += 1.0f;
        bool wantsTurbo = keys[SDL_SCANCODE_LSHIFT] != 0;

        if (controller) {
            float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (std::fabs(ax) > 0.2f) dx = ax;
            if (std::fabs(ay) > 0.2f) dy = ay;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) wantsTurbo = true;
        }

        float len = std::hypot(dx, dy);
        if (len > 1.0f) { dx /= len; dy /= len; }
        const bool isMoving = len > 0.01f;

        captain.tick(dt, wantsTurbo, isMoving);
        const float speed = captain.currentSpeed(wantsTurbo, isMoving);

        px = std::clamp(px + dx * speed * dt, 80.0f, 1200.0f);
        py = std::clamp(py + dy * speed * dt, 80.0f, 640.0f);

        bx += bvx * dt;
        by += bvy * dt;
        if (bx < 80.0f || bx > 1200.0f) bvx = -bvx;
        if (by < 80.0f || by > 640.0f) bvy = -bvy;

        if (std::hypot(bx - px, by - py) < captain.currentHitRadius()) {
            const float impulse = captain.currentHitImpulse();
            bvx = (bx - px) * impulse;
            bvy = (by - py) * impulse;
        }

        SDL_SetRenderDrawColor(renderer, 16, 24, 40, 255);
        SDL_RenderClear(renderer);

        SDL_Rect field{60, 60, 1160, 600};
        SDL_SetRenderDrawColor(renderer, 20, 83, 45, 255);
        SDL_RenderFillRect(renderer, &field);
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &field);
        SDL_RenderDrawLine(renderer, 640, 60, 640, 660);

        // Top HUD: 4 captain archetype pips, Turbo bar, and Signature bar
        const auto& specs = blitz::allCaptainSpecs();
        for (std::size_t i = 0; i < specs.size(); ++i) {
            SDL_Rect pip{60 + static_cast<int>(i) * 44, 16, 36, 28};
            const auto c = specs[i].primaryColor;
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
            SDL_RenderFillRect(renderer, &pip);
            if (specs[i].archetype == captain.archetype) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderDrawRect(renderer, &pip);
            }
        }

        SDL_Rect turboBg{260, 18, 200, 10};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &turboBg);
        SDL_Rect turboFill{260, 18, static_cast<int>(200.0f * captain.turbo), 10};
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        SDL_RenderFillRect(renderer, &turboFill);

        SDL_Rect sigBg{260, 34, 200, 10};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &sigBg);
        const float sigFrac = captain.isSignatureActive()
            ? (captain.signatureActiveRemaining / captain.spec().signatureDuration)
            : captain.signatureCooldownProgress();
        SDL_Rect sigFill{260, 34, static_cast<int>(200.0f * std::clamp(sigFrac, 0.0f, 1.0f)), 10};
        if (captain.isSignatureActive()) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        } else {
            const auto c = captain.spec().primaryColor;
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        }
        SDL_RenderFillRect(renderer, &sigFill);

        if (captain.isSignatureActive()) {
            SDL_Rect auraRect{static_cast<int>(px - 24), static_cast<int>(py - 24), 48, 48};
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDrawRect(renderer, &auraRect);
        }

        SDL_Rect playerRect{static_cast<int>(px - 18), static_cast<int>(py - 18), 36, 36};
        const bool usingTurbo = wantsTurbo && isMoving && captain.turbo > 0.0f;
        const auto c = captain.spec().primaryColor;
        SDL_SetRenderDrawColor(renderer, usingTurbo ? 249 : c.r, usingTurbo ? 115 : c.g, usingTurbo ? 22 : c.b, 255);
        SDL_RenderFillRect(renderer, &playerRect);

        SDL_Rect ballRect{static_cast<int>(bx - 10), static_cast<int>(by - 10), 20, 20};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderFillRect(renderer, &ballRect);

        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
