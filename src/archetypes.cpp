#include "archetypes.hpp"

#include <algorithm>

namespace blitz {

namespace {

constexpr std::array<CaptainSpec, 4> kCaptainSpecs{{
    {
        CaptainArchetype::Speedster,
        "Speedster",
        "Burst Dash",
        SignatureId::BurstDash,
        RgbColor{56, 189, 248},
        340.0f,
        520.0f,
        0.35f,
        0.28f,
        32.0f,
        14.0f,
        1.6f,
        5.5f,
        1.35f,
        1.05f,
    },
    {
        CaptainArchetype::Enforcer,
        "Enforcer",
        "Power Blitz",
        SignatureId::PowerBlitz,
        RgbColor{239, 68, 68},
        275.0f,
        430.0f,
        0.30f,
        0.24f,
        40.0f,
        20.0f,
        2.0f,
        6.5f,
        1.10f,
        1.60f,
    },
    {
        CaptainArchetype::Sharpshooter,
        "Sharpshooter",
        "Laser Pass",
        SignatureId::LaserPass,
        RgbColor{250, 204, 21},
        300.0f,
        460.0f,
        0.32f,
        0.26f,
        34.0f,
        18.0f,
        1.8f,
        6.0f,
        1.12f,
        1.45f,
    },
    {
        CaptainArchetype::Playmaker,
        "Playmaker",
        "Juke Pulse",
        SignatureId::JukePulse,
        RgbColor{168, 85, 247},
        315.0f,
        480.0f,
        0.28f,
        0.34f,
        36.0f,
        15.0f,
        2.2f,
        5.0f,
        1.25f,
        1.25f,
    },
}};

} // namespace

const std::array<CaptainSpec, 4>& allCaptainSpecs() {
    return kCaptainSpecs;
}

const CaptainSpec& getCaptainSpec(CaptainArchetype archetype) {
    const auto idx = static_cast<std::size_t>(archetype);
    if (idx < kCaptainSpecs.size()) {
        return kCaptainSpecs[idx];
    }
    return kCaptainSpecs[0];
}

void CaptainState::selectArchetype(CaptainArchetype next) {
    if (archetype == next) {
        return;
    }
    archetype = next;
    turbo = 1.0f;
    signatureActiveRemaining = 0.0f;
    signatureCooldownRemaining = 0.0f;
}

void CaptainState::cycleArchetype() {
    const auto nextIdx = (static_cast<std::size_t>(archetype) + 1) % kCaptainSpecs.size();
    selectArchetype(static_cast<CaptainArchetype>(nextIdx));
}

bool CaptainState::tryActivateSignature() {
    if (signatureActiveRemaining > 0.0f || signatureCooldownRemaining > 0.0f) {
        return false;
    }
    const auto& s = spec();
    signatureActiveRemaining = s.signatureDuration;
    signatureCooldownRemaining = s.signatureCooldown;
    return true;
}

bool CaptainState::isSignatureActive() const {
    return signatureActiveRemaining > 0.0f;
}

float CaptainState::signatureCooldownProgress() const {
    const float cooldown = spec().signatureCooldown;
    if (cooldown <= 0.0f || signatureCooldownRemaining <= 0.0f) {
        return 1.0f;
    }
    return std::clamp(1.0f - (signatureCooldownRemaining / cooldown), 0.0f, 1.0f);
}

void CaptainState::tick(float dt, bool wantsTurbo, bool isMoving) {
    if (dt <= 0.0f) {
        return;
    }
    const auto& s = spec();

    if (signatureActiveRemaining > 0.0f) {
        signatureActiveRemaining = std::max(0.0f, signatureActiveRemaining - dt);
    }
    if (signatureCooldownRemaining > 0.0f) {
        signatureCooldownRemaining = std::max(0.0f, signatureCooldownRemaining - dt);
    }

    if (wantsTurbo && isMoving) {
        if (turbo > 0.0f) {
            turbo = std::max(0.0f, turbo - s.turboDrainPerSec * dt);
        }
    } else {
        turbo = std::min(1.0f, turbo + s.turboRegenPerSec * dt);
    }
}

const CaptainSpec& CaptainState::spec() const {
    return getCaptainSpec(archetype);
}

float CaptainState::currentSpeed(bool wantsTurbo, bool isMoving) const {
    const auto& s = spec();
    const bool usingTurbo = wantsTurbo && isMoving && turbo > 0.0f;
    float speed = usingTurbo ? s.turboSpeed : s.baseSpeed;
    if (isSignatureActive()) {
        speed *= s.signatureSpeedMultiplier;
    }
    return speed;
}

float CaptainState::currentHitRadius() const {
    const auto& s = spec();
    return isSignatureActive() ? s.hitRadius * 1.15f : s.hitRadius;
}

float CaptainState::currentHitImpulse() const {
    const auto& s = spec();
    return isSignatureActive() ? s.hitImpulse * s.signatureImpulseMultiplier : s.hitImpulse;
}

} // namespace blitz
