#pragma once

#include <array>
#include <cstdint>

namespace blitz {

enum class CaptainArchetype : uint8_t {
    Speedster = 0,
    Enforcer = 1,
    Sharpshooter = 2,
    Playmaker = 3
};

enum class SignatureId : uint8_t {
    BurstDash,
    PowerBlitz,
    LaserPass,
    JukePulse
};

struct RgbColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct CaptainSpec {
    CaptainArchetype archetype;
    const char* name;
    const char* signatureName;
    SignatureId signature;
    RgbColor primaryColor;
    float baseSpeed;
    float turboSpeed;
    float turboDrainPerSec;
    float turboRegenPerSec;
    float hitRadius;
    float hitImpulse;
    float signatureDuration;
    float signatureCooldown;
    float signatureSpeedMultiplier;
    float signatureImpulseMultiplier;
};

const std::array<CaptainSpec, 4>& allCaptainSpecs();
const CaptainSpec& getCaptainSpec(CaptainArchetype archetype);

struct CaptainState {
    CaptainArchetype archetype{CaptainArchetype::Speedster};
    float turbo{1.0f};
    float signatureActiveRemaining{0.0f};
    float signatureCooldownRemaining{0.0f};

    void selectArchetype(CaptainArchetype next);
    void cycleArchetype();
    bool tryActivateSignature();
    bool isSignatureActive() const;
    float signatureCooldownProgress() const;

    void tick(float dt, bool wantsTurbo, bool isMoving);

    const CaptainSpec& spec() const;
    float currentSpeed(bool wantsTurbo, bool isMoving) const;
    float currentHitRadius() const;
    float currentHitImpulse() const;
};

} // namespace blitz
