#include "archetypes.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

void requireImpl(bool cond, int line) {
    if (!cond) {
        std::fprintf(stderr, "Test failure at line %d\n", line);
        std::abort();
    }
}

#define require(cond) requireImpl((cond), __LINE__)

void testBallStepMath() {
    float bx = 640.0f;
    float bvx = 220.0f;
    const float dt = 1.0f / 60.0f;
    bx += bvx * dt;
    require(std::abs(bx - (640.0f + 220.0f / 60.0f)) < 1e-4f);
}

void testCaptainCatalog() {
    const auto& specs = blitz::allCaptainSpecs();
    require(specs.size() == 4);

    for (std::size_t i = 0; i < specs.size(); ++i) {
        require(specs[i].name != nullptr && std::strlen(specs[i].name) > 0);
        require(specs[i].signatureName != nullptr && std::strlen(specs[i].signatureName) > 0);
        require(specs[i].baseSpeed > 0.0f);
        require(specs[i].turboSpeed > specs[i].baseSpeed);
        require(specs[i].signatureDuration > 0.0f);
        require(specs[i].signatureCooldown >= specs[i].signatureDuration);
        require(specs[i].hitRadius > 0.0f);
        require(specs[i].hitImpulse > 0.0f);

        for (std::size_t j = i + 1; j < specs.size(); ++j) {
            require(std::strcmp(specs[i].name, specs[j].name) != 0);
            require(std::strcmp(specs[i].signatureName, specs[j].signatureName) != 0);
        }
    }

    // Speedster should be faster than Enforcer; Enforcer should hit harder than Speedster.
    const auto& speedster = blitz::getCaptainSpec(blitz::CaptainArchetype::Speedster);
    const auto& enforcer = blitz::getCaptainSpec(blitz::CaptainArchetype::Enforcer);
    require(speedster.baseSpeed > enforcer.baseSpeed);
    require(enforcer.hitImpulse > speedster.hitImpulse);
}

void testArchetypeSelectionAndCycling() {
    blitz::CaptainState state;
    require(state.archetype == blitz::CaptainArchetype::Speedster);

    state.cycleArchetype();
    require(state.archetype == blitz::CaptainArchetype::Enforcer);
    state.cycleArchetype();
    require(state.archetype == blitz::CaptainArchetype::Sharpshooter);
    state.cycleArchetype();
    require(state.archetype == blitz::CaptainArchetype::Playmaker);
    state.cycleArchetype();
    require(state.archetype == blitz::CaptainArchetype::Speedster);

    state.selectArchetype(blitz::CaptainArchetype::Sharpshooter);
    require(state.archetype == blitz::CaptainArchetype::Sharpshooter);
}

void testSignatureLifecycleAndBoosts() {
    blitz::CaptainState state;
    state.selectArchetype(blitz::CaptainArchetype::Enforcer);
    const float baseImpulse = state.currentHitImpulse();
    const float baseRadius = state.currentHitRadius();

    require(!state.isSignatureActive());
    require(std::abs(state.signatureCooldownProgress() - 1.0f) < 1e-5f);

    require(state.tryActivateSignature());
    require(state.isSignatureActive());
    require(state.currentHitImpulse() > baseImpulse);
    require(state.currentHitRadius() > baseRadius);

    // Cannot re-trigger while active or on cooldown.
    require(!state.tryActivateSignature());

    // Advance past signatureDuration (2.0s) but before signatureCooldown (6.5s).
    state.tick(2.1f, false, false);
    require(!state.isSignatureActive());
    require(!state.tryActivateSignature());
    require(state.signatureCooldownProgress() > 0.0f && state.signatureCooldownProgress() < 1.0f);

    // Advance past remaining cooldown.
    state.tick(5.0f, false, false);
    require(std::abs(state.signatureCooldownProgress() - 1.0f) < 1e-5f);
    require(state.tryActivateSignature());
}

void testTurboDrainAndRegen() {
    blitz::CaptainState state;
    state.selectArchetype(blitz::CaptainArchetype::Speedster);
    const float baseSpeed = state.currentSpeed(false, true);
    const float turboSpeed = state.currentSpeed(true, true);
    require(turboSpeed > baseSpeed);

    // Drain turbo completely over 5 seconds of sprinting.
    for (int i = 0; i < 50; ++i) {
        state.tick(0.1f, true, true);
    }
    require(state.turbo == 0.0f);
    require(std::abs(state.currentSpeed(true, true) - baseSpeed) < 1e-4f);

    // Regenerate turbo when not sprinting.
    state.tick(1.0f, false, false);
    require(state.turbo > 0.0f && state.turbo <= 1.0f);
}

} // namespace

int main() {
    testBallStepMath();
    testCaptainCatalog();
    testArchetypeSelectionAndCycling();
    testSignatureLifecycleAndBoosts();
    testTurboDrainAndRegen();
    return 0;
}
