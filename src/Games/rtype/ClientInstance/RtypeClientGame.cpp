#include "RtypeClientGame.hpp"
#include "../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../Engine/engine_core/ECS/Components/Player.hpp"
#include "../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../Engine/engine_core/ECS/Components/Camera.hpp"
#include "../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
#include "../../../Engine/engine_core/ECS/Components/Tags.hpp"
#include "../../../Engine/engine_core/ECS/InputsHandler/InputManager.hpp"
#include "../../../Engine/engine_core/ECS/Systems/GravitySystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/CameraUpdateSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/SnapshotReceiveSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/InputStateSendSystem.hpp"
#include "../ServerInstance/Components/Chrono.hpp"
#include "../ServerInstance/Systems/TagEnum.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>
#include <array>
#include <sstream>
#if defined(_WIN32)
#include <windows.h>
#endif

namespace {

struct ParallaxLayer {
    float speedX = 0.f;
    float minX = 0.f;
    float maxX = 0.f;
};

struct BackgroundLayer {
    int group = 0;
    float startX = 0.f;
    float startY = 0.f;
    float startScale = 1.f;
};

struct CastorAnimationState {
    int phase = 0;
    int transitionCol = 0;
};

struct ScoreHud {
    ecs::entity entity;
};

constexpr float kScoreMargin = 32.f;
constexpr uint16_t kScoreFontId = 1;
constexpr unsigned int kScoreFontSize = 32;
constexpr const char* kScoreFontPath = "./src/Games/rtype/assets/BlackOpsOne-Regular.ttf";
constexpr float kTransitionFadeInDuration = 1.2f;
constexpr float kTransitionSpaceDuration = 0.8f;
constexpr float kTransitionAccelDuration = 1.1f;
constexpr float kTransitionTravelDuration = 2.6f;
constexpr float kTransitionDecelDuration = 1.0f;
constexpr float kTransitionTextFadeInDuration = 0.6f;
constexpr float kTransitionTextHoldDuration = 0.7f;
constexpr float kTransitionTextFadeOutDuration = 0.6f;
constexpr float kTransitionFadeOutDuration = 1.0f;
constexpr uint16_t kTransitionFontId = 2;
constexpr unsigned int kTransitionFontSize = 72;
constexpr const char* kTransitionFontPath = kScoreFontPath;
constexpr float kLaserChargeDuration = 2.0f;
constexpr float kLaserFireDuration = 5.0f;
constexpr float kLaserCooldownDuration = 0.8f;
constexpr float kLaserChargeRadiusMin = 3.f;
constexpr float kLaserChargeRadiusMax = 22.f;
constexpr float kLaserChargeGlowScale = 1.9f;
constexpr float kLaserCompressStart = 0.78f;
constexpr float kLaserCompressLength = 180.f;
constexpr float kLaserCompressThickness = 7.f;
constexpr float kLaserBeamCoreWidth = 16.f;
constexpr float kLaserBeamMidWidth = 34.f;
constexpr float kLaserBeamGlowWidth = 70.f;
constexpr float kLaserBeamLengthScale = 1.6f;
constexpr float kLaserMuzzleForwardBias = 4.f;
constexpr float kLaserShakeMax = 10.f;
constexpr const char* kLaserSoundPath = "./src/Games/rtype/assets/laser_charged_shot.ogg";
constexpr int kStarCount = 900;
constexpr float kStarDepthMin = 0.2f;
constexpr float kStarDepthMax = 1.0f;
constexpr float kStarIdleSpeedMin = 6.f;
constexpr float kStarIdleSpeedMax = 32.f;
constexpr float kStarSpeedMax = 2800.f;
constexpr float kStarLineMin = 0.8f;
constexpr float kStarLineMax = 360.f;
constexpr float kStarThickMin = 1.0f;
constexpr float kStarThickMax = 5.0f;
constexpr float kStarCenterFadeRadius = 0.14f;
constexpr int kParallaxGroupBlue = 0;
constexpr int kParallaxGroupOld = 1;
constexpr int kParallaxGroupCount = 2;

struct BackgroundState {
    int activeGroup = kParallaxGroupBlue;
    int groupCount = kParallaxGroupCount;
};

enum class TransitionStage {
    None,
    FadeIn,
    Space,
    Accelerate,
    HyperspaceLoop,
    Decelerate,
    NewLevelText,
    FadeOut
};

enum class LaserPhase {
    Idle,
    Charging,
    Firing,
    Cooldown
};

struct StarParticle {
    sf::Vector2f dir;
    float distance = 0.f;
    float depth = 1.f;
    float speed = 0.f;
};

struct TransitionState {
    bool active = false;
    TransitionStage stage = TransitionStage::None;
    float timer = 0.f;
    int nextGroup = kParallaxGroupBlue;
    float viewWidth = 0.f;
    float viewHeight = 0.f;
    std::vector<StarParticle> stars;
    sf::Vector2f shakeOffset;
};

struct LaserState {
    LaserPhase phase = LaserPhase::Idle;
    float timer = 0.f;
    float viewWidth = 0.f;
    float viewHeight = 0.f;
    bool soundReady = false;
    bool soundPlayed = false;
    sf::Vector2f shakeOffset;
};

struct LaserSoundShoot {
	bool laserSoundLoaded = false;
	sf::SoundBuffer soundBuffer;
    std::unique_ptr<sf::Sound> sound;
};

int count_divisible_times(int n, int x)
{
    if (x == 0)
        return 0;
    if (n == 0)
        return 0;

    n = std::abs(n);
    x = std::abs(x);

    int count = 0;
    while (n % x == 0) {
        n /= x;
        ++count;
    }
    return count;
}

float compute_cover_scale(const sf::Texture* texture, float targetWidth, float targetHeight) {
    if (!texture) {
        return 1.f;
    }
    auto size = texture->getSize();
    if (size.x == 0 || size.y == 0) {
        return 1.f;
    }
    const float scaleX = targetWidth / static_cast<float>(size.x);
    const float scaleY = targetHeight / static_cast<float>(size.y);
    return std::max(scaleX, scaleY);
}

ParallaxLayer make_parallax_layer(const sf::Texture* texture, float scale, float viewWidth, float speedX) {
    float halfWidth = 0.f;
    if (texture) {
        auto size = texture->getSize();
        halfWidth = static_cast<float>(size.x) * scale * 0.5f;
    }
    const float halfView = viewWidth * 0.5f;
    return ParallaxLayer{speedX, -halfView - halfWidth, halfView + halfWidth};
}

void parallax_layer_system(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& trans,
    ecs::sparse_array<ParallaxLayer>& layers,
    ecs::sparse_array<BackgroundLayer>& backgrounds,
    ecs::sparse_array<Renderable>& renderables)
{
    const int activeGroup = w.ctx().get<BackgroundState>().activeGroup;
    for (size_t i = 0; i < layers.size(); ++i) {
        if (!layers[i] || !trans[i])
            continue;

        if (backgrounds[i] && backgrounds[i]->group != activeGroup)
            continue;
        if (renderables[i] && !renderables[i]->toDraw)
            continue;

        auto& layer = *layers[i];
        auto& tr = *trans[i];
        tr.x += layer.speedX * dt;

        if (layer.speedX < 0.f && tr.x < layer.minX) {
            tr.x = layer.maxX;
        } else if (layer.speedX > 0.f && tr.x > layer.maxX) {
            tr.x = layer.minX;
        }
    }
}

float clamp01(float value)
{
    if (value < 0.f)
        return 0.f;
    if (value > 1.f)
        return 1.f;
    return value;
}

std::mt19937& transition_rng()
{
    static std::mt19937 rng(std::random_device{}());
    return rng;
}

void apply_background_group(ecs::World& w, int group)
{
    auto& backgrounds = w.registry.get_components<BackgroundLayer>();
    auto& renderables = w.registry.get_components<Renderable>();
    auto& transforms = w.registry.get_components<Transform>();

    for (size_t i = 0; i < backgrounds.size(); ++i) {
        if (!backgrounds[i] || !renderables[i] || !transforms[i])
            continue;

        const bool active = backgrounds[i]->group == group;
        renderables[i]->toDraw = active;
        if (active) {
            transforms[i]->x = backgrounds[i]->startX;
            transforms[i]->y = backgrounds[i]->startY;
            transforms[i]->scale = backgrounds[i]->startScale;
        }
    }
}

void hide_backgrounds(ecs::World& w)
{
    auto& backgrounds = w.registry.get_components<BackgroundLayer>();
    auto& renderables = w.registry.get_components<Renderable>();

    for (size_t i = 0; i < backgrounds.size(); ++i) {
        if (!backgrounds[i] || !renderables[i])
            continue;
        renderables[i]->toDraw = false;
    }
}

float smoothstep(float value)
{
    const float t = clamp01(value);
    return t * t * (3.f - 2.f * t);
}

float lerp_float(float a, float b, float t)
{
    return a + (b - a) * t;
}

sf::Color lerp_color(const sf::Color& a, const sf::Color& b, float t)
{
    return sf::Color(
        static_cast<std::uint8_t>(lerp_float(static_cast<float>(a.r), static_cast<float>(b.r), t)),
        static_cast<std::uint8_t>(lerp_float(static_cast<float>(a.g), static_cast<float>(b.g), t)),
        static_cast<std::uint8_t>(lerp_float(static_cast<float>(a.b), static_cast<float>(b.b), t)),
        static_cast<std::uint8_t>(lerp_float(static_cast<float>(a.a), static_cast<float>(b.a), t))
    );
}

void reset_star(StarParticle& star, std::mt19937& rng, float maxRadius, bool randomDistance)
{
    constexpr float kTwoPi = 6.28318530718f;
    std::uniform_real_distribution<float> angleDist(0.f, kTwoPi);
    std::uniform_real_distribution<float> depthDist(kStarDepthMin, kStarDepthMax);
    const float angle = angleDist(rng);

    star.dir = sf::Vector2f(std::cos(angle), std::sin(angle));
    star.depth = depthDist(rng);

    const float distanceScale = randomDistance ? 1.0f : 0.05f;
    std::uniform_real_distribution<float> distDist(0.f, 1.f);
    star.distance = std::sqrt(distDist(rng)) * maxRadius * distanceScale;

    const float depthFactor = 1.f - star.depth;
    const float baseSpeed = lerp_float(kStarIdleSpeedMin, kStarIdleSpeedMax, depthFactor);
    star.speed = baseSpeed * 0.15f;
}

void init_starfield(TransitionState& state)
{
    state.stars.clear();
    state.stars.reserve(kStarCount);

    auto& rng = transition_rng();
    const float halfW = state.viewWidth * 0.5f;
    const float halfH = state.viewHeight * 0.5f;
    const float maxRadius = std::sqrt(halfW * halfW + halfH * halfH) + 200.f;

    for (int i = 0; i < kStarCount; ++i) {
        StarParticle star;
        reset_star(star, rng, maxRadius, true);
        state.stars.push_back(star);
    }

    state.shakeOffset = sf::Vector2f(0.f, 0.f);
}

void update_starfield(TransitionState& state, const float dt)
{
    auto& rng = transition_rng();
    const float halfW = state.viewWidth * 0.5f;
    const float halfH = state.viewHeight * 0.5f;
    const float maxRadius = std::sqrt(halfW * halfW + halfH * halfH) + 200.f;

    float speedFactor = 0.f;
    float shakeFactor = 0.f;

    if (state.stage == TransitionStage::Accelerate) {
        speedFactor = smoothstep(state.timer / kTransitionAccelDuration);
        shakeFactor = speedFactor;
    } else if (state.stage == TransitionStage::HyperspaceLoop) {
        speedFactor = 1.f;
        shakeFactor = 1.f;
    } else if (state.stage == TransitionStage::Decelerate) {
        const float decelT = smoothstep(state.timer / kTransitionDecelDuration);
        speedFactor = 1.f - decelT;
        shakeFactor = speedFactor;
    }

    const float shakeStrength = 4.8f * shakeFactor;

    std::uniform_real_distribution<float> shakeDist(-1.f, 1.f);
    const sf::Vector2f shakeTarget(
        shakeDist(rng) * shakeStrength,
        shakeDist(rng) * shakeStrength
    );
    const float shakeBlend = 1.f - std::exp(-dt * 12.f);
    state.shakeOffset += (shakeTarget - state.shakeOffset) * shakeBlend;

    for (auto& star : state.stars) {
        const float depthFactor = 1.f - star.depth;
        const float baseSpeed = lerp_float(kStarIdleSpeedMin, kStarIdleSpeedMax, depthFactor);
        const float idleSpeed = baseSpeed * 0.12f;
        const float hyperSpeed = (1200.f + depthFactor * 900.f) + (1600.f + depthFactor * 1100.f);
        const float targetSpeed = lerp_float(idleSpeed, hyperSpeed, speedFactor * speedFactor);

        star.speed += (targetSpeed - star.speed) * dt * 3.4f;
        if (star.speed > kStarSpeedMax)
            star.speed = kStarSpeedMax;
        star.distance += star.speed * dt;

        if (star.distance > maxRadius) {
            reset_star(star, rng, maxRadius, false);
            star.distance = 0.f;
        }
    }
}

bool get_player_muzzle(ecs::World& w, sf::Vector2f& muzzle, float& scaleOut, size_t player)
{
    if (!w.ctx().has<ClientOwnInfo>()) {
        return false;
    }

    const auto& cltInfo = w.ctx().get<ClientOwnInfo>();
    auto& plys = w.registry.get_components<PlayerStat>();
    auto& trans = w.registry.get_components<Transform>();
    auto& texs = w.registry.get_components<Texture>();
    if (!plys[player] || !trans[player])
        return false;

    const Transform& tr = *trans[player];
    scaleOut = tr.scale;

    float halfW = 16.f;
    float halfH = 8.f;
    if (texs.size() > player && texs[player]) {
        const sf::IntRect rect = texs[player]->rect;
        float width = static_cast<float>(rect.size.x);
        float height = static_cast<float>(rect.size.y);
        if (width < 0.f)
            width = -width;
        if (height < 0.f)
            height = -height;
        if (width > 0.f && height > 0.f) {
            halfW = width * 0.5f;
            halfH = height * 0.5f;
        }
    }

    const float muzzleX = tr.x + (halfW * 0.9f * tr.scale) + kLaserMuzzleForwardBias;
    const float muzzleY = tr.y - (halfH * 0.05f * tr.scale);
    muzzle = sf::Vector2f(muzzleX, muzzleY);
    return true;
}

// bool ensure_laser_sound(LaserState& state)
// {
//     if (state.soundReady) {
//         return state.sound != nullptr;
//     }

//     if (!state.soundBuffer.loadFromFile(kLaserSoundPath)) {
//         state.soundReady = false;
//         return false;
//     }

//     state.sound = std::make_unique<sf::Sound>(state.soundBuffer);
//     state.soundReady = true;
//     return true;
// }

void update_laser_shake(LaserState& state, const float dt)
{
    float shakeStrength = 0.f;
    if (state.phase == LaserPhase::Firing) {
        const float spike = 1.f - smoothstep(std::min(state.timer / 0.2f, 1.f));
        const float sustain = 1.f - smoothstep(std::min(state.timer / 1.2f, 1.f));
        shakeStrength = kLaserShakeMax * (0.35f * sustain + 0.65f * spike);
    } else if (state.phase == LaserPhase::Cooldown) {
        const float fade = 1.f - smoothstep(state.timer / kLaserCooldownDuration);
        shakeStrength = kLaserShakeMax * 0.3f * fade;
    }

    auto& rng = transition_rng();
    std::uniform_real_distribution<float> shakeDist(-1.f, 1.f);
    const sf::Vector2f shakeTarget(
        shakeDist(rng) * shakeStrength,
        shakeDist(rng) * shakeStrength
    );
    const float shakeBlend = 1.f - std::exp(-dt * 18.f);
    state.shakeOffset += (shakeTarget - state.shakeOffset) * shakeBlend;
}

void laser_effect_system(ecs::World& w, const float dt,
	ecs::sparse_array<PlayerStat>& plys,
	ecs::sparse_array<LaserState>& lasersts)
{
	auto& laserSound = w.ctx().get<LaserSoundShoot>();

	for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i])
            continue;

        const bool on = plys[i]->laserOn;

    	if (!lasersts[i]) {
    		auto &laser = w.registry.emplace_component<LaserState>(w.registry.entity_from_index(i));
    		laser->viewWidth = 1920.f;
		    laser->viewHeight = 1080.f;
    	}
    	auto &laser = lasersts[i];

    	switch (laser->phase) {
	        case LaserPhase::Idle:
	        	if (on) {
	                laser->phase = LaserPhase::Charging;
	                laser->timer = 0.f;
	                laser->soundPlayed = false;
	            }
	            break;
	        case LaserPhase::Charging:
	            laser->timer += dt;
	            if (!on && laser->timer < kLaserChargeDuration) {
	                laser->phase = LaserPhase::Idle;
	                laser->timer = 0.f;
	                break;
	            }
	            if (laser->timer >= kLaserChargeDuration) {
	                laser->phase = LaserPhase::Firing;
	                laser->timer = 0.f;
	                laser->soundPlayed = false;
	                if (laserSound.laserSoundLoaded && !laser->soundPlayed) {
	                    laserSound.sound->play();
	                    laser->soundPlayed = true;
	                }
	            }
	            break;
	        case LaserPhase::Firing:
	            laser->timer += dt;
	            if (!laser->soundPlayed) {
	                if (laserSound.laserSoundLoaded) {
	                    laserSound.sound->play();
	                    laser->soundPlayed = true;
	                }
	            }
	            if (laser->timer >= kLaserFireDuration) {
	                laser->phase = LaserPhase::Cooldown;
	                laser->timer = 0.f;
	            }
	            break;
	        case LaserPhase::Cooldown:
	            laser->timer += dt;
	            if (laser->timer >= kLaserCooldownDuration) {
	                laser->phase = LaserPhase::Idle;
	                laser->timer = 0.f;
	                laser->soundPlayed = false;
	            }
	            break;
	        default:
	            laser->phase = LaserPhase::Idle;
	            laser->timer = 0.f;
	            break;
	    }

	    update_laser_shake(*laser, dt);
    }
}

void draw_laser_beam(sf::RenderWindow& window, const sf::Vector2f& start,
    const sf::Vector2f& dir, float length, float thickness, const sf::Color& color)
{
    const sf::Vector2f end = start + dir * length;
    const sf::Vector2f perp(-dir.y, dir.x);
    const sf::Vector2f offset = perp * (thickness * 0.5f);

    sf::VertexArray tri(sf::PrimitiveType::Triangles, 6);
    tri[0].position = start + offset;
    tri[1].position = end + offset;
    tri[2].position = end - offset;
    tri[3].position = start + offset;
    tri[4].position = end - offset;
    tri[5].position = start - offset;

    for (size_t i = 0; i < tri.getVertexCount(); ++i) {
        tri[i].color = color;
    }

    window.draw(tri);
}

void draw_laser_overlay(ecs::World& w, const float /*dt*/)
{
	auto &plys = w.registry.get_components<PlayerStat>();
	auto &lasersts = w.registry.get_components<LaserState>();

    for (size_t i = 0; i < plys.size(); ++i) {
        if (plys[i] && lasersts[i]) {
        	auto &laser = *lasersts[i];
        	if (laser.phase == LaserPhase::Idle)
		        return;

		    sf::Vector2f muzzle;
		    float scale = 1.f;
		    if (!get_player_muzzle(w, muzzle, scale, i))
		        return;

		    auto& window = w.gfx().window();
		    const sf::Vector2f forward(1.f, 0.f);
		    const sf::Vector2f perp(0.f, 1.f);
		    const sf::Vector2f basePos = muzzle + laser.shakeOffset;
		    const float beamLength = laser.viewWidth * kLaserBeamLengthScale;

		    if (laser.phase == LaserPhase::Charging) {
		        const float chargeT = clamp01(laser.timer / kLaserChargeDuration);
		        const float pulse = 1.f + 0.08f * std::sin(laser.timer * 10.f);
		        const float coreRadius = lerp_float(kLaserChargeRadiusMin, kLaserChargeRadiusMax, chargeT) * pulse;
		        const float glowRadius = coreRadius * kLaserChargeGlowScale;

		        const float coreAlpha = 160.f + 80.f * chargeT;
		        const float glowAlpha = 60.f + 80.f * chargeT;

		        sf::CircleShape glow(glowRadius);
		        glow.setOrigin(sf::Vector2f(glowRadius, glowRadius));
		        glow.setPosition(basePos);
		        glow.setFillColor(sf::Color(255, 40, 40, static_cast<std::uint8_t>(glowAlpha)));
		        window.draw(glow);

		        sf::CircleShape core(coreRadius);
		        core.setOrigin(sf::Vector2f(coreRadius, coreRadius));
		        core.setPosition(basePos);
		        core.setFillColor(sf::Color(255, 90, 90, static_cast<std::uint8_t>(coreAlpha)));
		        window.draw(core);

		        if (chargeT >= kLaserCompressStart) {
		            const float compressT = smoothstep((chargeT - kLaserCompressStart) / (1.f - kLaserCompressStart));
		            const float jitter = std::sin(laser.timer * 40.f) * (2.f * compressT);
		            const sf::Vector2f jitterPos = basePos + perp * jitter;

		            const float thinLength = kLaserCompressLength * compressT;
		            const float thinThickness = 2.f + (kLaserCompressThickness - 2.f) * compressT;
		            const sf::Color coreColor(255, 230, 230, static_cast<std::uint8_t>(170.f + 50.f * compressT));
		            const sf::Color glowColor(255, 60, 60, static_cast<std::uint8_t>(90.f + 40.f * compressT));

		            draw_laser_beam(window, jitterPos, forward, thinLength, thinThickness * 1.4f, glowColor);
		            draw_laser_beam(window, jitterPos, forward, thinLength, thinThickness, coreColor);
		        }
		        return;
		    }

		    if (laser.phase == LaserPhase::Firing || laser.phase == LaserPhase::Cooldown) {
		        float fade = 1.f;
		        float shrink = 1.f;
		        if (laser.phase == LaserPhase::Cooldown) {
		            const float coolT = smoothstep(laser.timer / kLaserCooldownDuration);
		            fade = 1.f - coolT;
		            shrink = 1.f - 0.25f * coolT;
		        }

		        const float spike = 1.f - smoothstep(std::min(laser.timer / 0.18f, 1.f));
		        const float coreAlpha = std::min(255.f, (210.f * fade) + spike * 45.f);
		        const float midAlpha = 140.f * fade;
		        const float glowAlpha = 90.f * fade;

		        const sf::Color coreColor(255, 250, 245, static_cast<std::uint8_t>(coreAlpha));
		        const sf::Color midColor(255, 110, 110, static_cast<std::uint8_t>(midAlpha));
		        const sf::Color glowColor(255, 50, 50, static_cast<std::uint8_t>(glowAlpha));

		        draw_laser_beam(window, basePos, forward, beamLength, kLaserBeamGlowWidth * shrink, glowColor);
		        draw_laser_beam(window, basePos, forward, beamLength, kLaserBeamMidWidth * shrink, midColor);
		        draw_laser_beam(window, basePos, forward, beamLength, kLaserBeamCoreWidth * shrink, coreColor);

		        const float flashRadius = (kLaserBeamCoreWidth * 0.9f) * (1.f + spike * 0.4f);
		        sf::CircleShape flash(flashRadius);
		        flash.setOrigin(sf::Vector2f(flashRadius, flashRadius));
		        flash.setPosition(basePos);
		        flash.setFillColor(sf::Color(255, 220, 220, static_cast<std::uint8_t>(coreAlpha)));
		        window.draw(flash);
		    }
        }
    }
}

void background_transition_system(ecs::World& w, const float dt)
{
    if (!w.ctx().has<TransitionState>() || !w.ctx().has<BackgroundState>())
        return;

    auto& transition = w.ctx().get<TransitionState>();
    auto& background = w.ctx().get<BackgroundState>();

    if (!transition.active) {
        return;
    }

    transition.timer += dt;
    update_starfield(transition, dt);

    switch (transition.stage) {
        case TransitionStage::FadeIn:
            if (transition.timer >= kTransitionFadeInDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::Space;
            }
            break;
        case TransitionStage::Space:
            if (transition.timer >= kTransitionSpaceDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::Accelerate;
            }
            break;
        case TransitionStage::Accelerate:
            if (transition.timer >= kTransitionAccelDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::HyperspaceLoop;
            }
            break;
        case TransitionStage::HyperspaceLoop:
            if (transition.timer >= kTransitionTravelDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::Decelerate;
            }
            break;
        case TransitionStage::Decelerate:
            if (transition.timer >= kTransitionDecelDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::NewLevelText;
            }
            break;
        case TransitionStage::NewLevelText: {
            const float textDuration = kTransitionTextFadeInDuration
                + kTransitionTextHoldDuration
                + kTransitionTextFadeOutDuration;
            if (transition.timer >= textDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::FadeOut;
            }
            break;
        }
        case TransitionStage::FadeOut:
            if (transition.timer >= kTransitionFadeOutDuration) {
                transition.timer = 0.f;
                transition.stage = TransitionStage::None;
                transition.active = false;
                transition.stars.clear();
                background.activeGroup = transition.nextGroup;
                apply_background_group(w, background.activeGroup);
            }
            break;
        case TransitionStage::None:
        default:
            transition.active = false;
            transition.stars.clear();
            break;
    }
}

void draw_transition_overlay(ecs::World& w, const float /*dt*/)
{
    if (!w.ctx().has<TransitionState>())
        return;

    auto& transition = w.ctx().get<TransitionState>();
    if (!transition.active || transition.stage == TransitionStage::None)
        return;

    auto& window = w.gfx().window();
    const float width = transition.viewWidth;
    const float height = transition.viewHeight;
    const sf::Vector2f size{width, height};

    auto draw_rect = [&](sf::Color color) {
        sf::RectangleShape rect(size);
        rect.setOrigin({size.x * 0.5f, size.y * 0.5f});
        rect.setPosition({0.f, 0.f});
        rect.setFillColor(color);
        window.draw(rect);
    };

    float overlayAlpha = 0.f;
    if (transition.stage == TransitionStage::FadeIn) {
        overlayAlpha = 255.f * (1.f - smoothstep(transition.timer / kTransitionFadeInDuration));
    } else if (transition.stage == TransitionStage::FadeOut) {
        overlayAlpha = 255.f * smoothstep(transition.timer / kTransitionFadeOutDuration);
    }

    draw_rect(sf::Color::Black);

    if (transition.stars.empty())
        return;

    const float halfW = width * 0.5f;
    const float halfH = height * 0.5f;
    const float maxRadius = std::sqrt(halfW * halfW + halfH * halfH) + 200.f;
    const sf::Color hyperBlue(120, 190, 255);
    float accelT = 0.f;
    float decelT = 0.f;
    float streakT = 0.f;

    if (transition.stage == TransitionStage::Accelerate) {
        accelT = smoothstep(transition.timer / kTransitionAccelDuration);
        streakT = accelT;
    } else if (transition.stage == TransitionStage::HyperspaceLoop) {
        streakT = 1.f;
    } else if (transition.stage == TransitionStage::Decelerate) {
        decelT = smoothstep(transition.timer / kTransitionDecelDuration);
        streakT = 1.f - decelT;
    }

    sf::VertexArray quads(sf::PrimitiveType::Triangles, transition.stars.size() * 6);
    for (size_t i = 0; i < transition.stars.size(); ++i) {
        const auto& star = transition.stars[i];
        const float speedNorm = clamp01(star.speed / kStarSpeedMax);
        const float depthFactor = 1.f - star.depth;
        const float lengthScale = std::pow(speedNorm, 1.5f) * (0.5f + 0.5f * depthFactor) * streakT;
        const float thicknessScale = std::pow(speedNorm, 1.15f) * (0.6f + 0.6f * depthFactor) * streakT;

        float length = kStarLineMin + lengthScale * (kStarLineMax - kStarLineMin);
        float thickness = kStarThickMin + thicknessScale * (kStarThickMax - kStarThickMin);

        const float colorT = clamp01(speedNorm * streakT);
        sf::Color color = lerp_color(sf::Color::White, hyperBlue, colorT);

        float centerFade = 1.f;
        if (streakT > 0.f) {
            const float fadeRadius = lerp_float(kStarCenterFadeRadius, 0.04f, streakT);
            centerFade = clamp01(star.distance / (maxRadius * fadeRadius));
        }
        const float depthFade = 0.55f + depthFactor * 0.45f;
        const float alpha = (70.f + speedNorm * 185.f) * centerFade * depthFade;
        color.a = static_cast<std::uint8_t>(alpha > 255.f ? 255.f : alpha);

        const sf::Vector2f start = star.dir * star.distance + transition.shakeOffset;
        const sf::Vector2f end = star.dir * (star.distance + length) + transition.shakeOffset;
        const sf::Vector2f perp(-star.dir.y, star.dir.x);
        const sf::Vector2f offset = perp * (thickness * 0.5f);

        const sf::Vector2f p0 = start + offset;
        const sf::Vector2f p1 = end + offset;
        const sf::Vector2f p2 = end - offset;
        const sf::Vector2f p3 = start - offset;

        const size_t base = i * 6;
        quads[base + 0].position = p0;
        quads[base + 1].position = p1;
        quads[base + 2].position = p2;
        quads[base + 3].position = p0;
        quads[base + 4].position = p2;
        quads[base + 5].position = p3;

        quads[base + 0].color = color;
        quads[base + 1].color = color;
        quads[base + 2].color = color;
        quads[base + 3].color = color;
        quads[base + 4].color = color;
        quads[base + 5].color = color;
    }

    window.draw(quads);

    if (transition.stage == TransitionStage::NewLevelText) {
        const float totalTextDuration = kTransitionTextFadeInDuration
            + kTransitionTextHoldDuration
            + kTransitionTextFadeOutDuration;
        float textAlpha = 0.f;
        if (transition.timer < kTransitionTextFadeInDuration) {
            textAlpha = 255.f * smoothstep(transition.timer / kTransitionTextFadeInDuration);
        } else if (transition.timer < kTransitionTextFadeInDuration + kTransitionTextHoldDuration) {
            textAlpha = 255.f;
        } else if (transition.timer < totalTextDuration) {
            const float fadeT = (transition.timer - kTransitionTextFadeInDuration - kTransitionTextHoldDuration)
                / kTransitionTextFadeOutDuration;
            textAlpha = 255.f * (1.f - smoothstep(fadeT));
        }

        if (textAlpha > 0.f) {
            sf::Font* font = w.gfx().loadFont(kTransitionFontId, kTransitionFontPath);
            if (font) {
                sf::Text text(*font, "NEW LEVEL", kTransitionFontSize);
                text.setFillColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(textAlpha)));
                const sf::FloatRect bounds = text.getLocalBounds();
                text.setOrigin(sf::Vector2f(
                    bounds.position.x + bounds.size.x * 0.5f,
                    bounds.position.y + bounds.size.y * 0.5f
                ));
                text.setPosition(sf::Vector2f(0.f, 0.f));
                window.draw(text);
            }
        }
    }

    if (overlayAlpha > 0.f) {
        draw_rect(sf::Color(0, 0, 0, static_cast<std::uint8_t>(overlayAlpha)));
    }
}

} // namespace

RTypeClientGame::~RTypeClientGame() {
    stop();
}

void RTypeClientGame::start(
    NetworkClient* ntwClient,
    asio::ip::udp::endpoint serverEndpoint,
    bool isServer)
{
    if (_running.load()) {
        std::cerr << "[RTypeClientGame] Game is already running!" << std::endl;
        return;
    }
    
    std::cout << "[RTypeClientGame] Starting game" << std::endl;

    _running = true;
#if defined(_WIN32)
    // Qt posts WM_QUIT when its event loop exits; remove it so SFML doesn't close immediately.
    MSG msg;
    while (PeekMessage(&msg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {
    }
#endif
    // NetworkClient* server, asio::ip::udp::endpoint clientEndpoint, bool isServer));
    runGameLoop(ntwClient, serverEndpoint, isServer);
    // _gameThread = std::threadNetworkClient* server, asio::ip::udp::endpoint clientEndpoint, bool isServer));
}

void RTypeClientGame::stop() {
    if (!_running.load()) {
        return;
    }
    
    std::cout << "[RTypeClientGame] Stopping game..." << std::endl;
    _running = false;
    if (_music) {
        _music->stop();
        _music.reset();
    }
    
    if (_gameThread.joinable()) {
        _gameThread.join();
    }
    
    std::cout << "[RTypeClientGame] Game stopped" << std::endl;
}

void RTypeClientGame::handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) {
    if (_inbox == nullptr) {
        // no inbox to store message
        return;
    }

    if (msg.payload.empty()) {
        // basic security check
        return;
    }

    // Find player ID from endpoint
    auto pid = _inbox->getPlayerIDFromEndpoint(sender);
    if (!pid) {
        // message received from unkown player?
        return;
    }

    ecs::PlayerID playerId = *pid;

    // Parse message type
    uint8_t type = msg.payload[0];

    ecs::NetworkMessage netMsg;
    netMsg.type = type;
    netMsg.playerId = playerId;

    // Copy remaining payload as data
    if (msg.payload.size() > 1) {
        netMsg.data.assign(
            msg.payload.begin() + 1,
            msg.payload.end()
        );
    }

    // Push into ECS inbox receiver queue
    _inbox->queues[netMsg.type].push(netMsg);
}


bool RTypeClientGame::isRunning() const {
    return _running.load();
}

void RTypeClientGame::runGameLoop(NetworkClient* ntwClient, asio::ip::udp::endpoint serverEndpoint, bool isServer) {
    std::cout << "[RTypeClientGame] Game loop starting (isServer=" << isServer << ")..." << std::endl;
    
    // Create ECS world
    ecs::Engine engine;
    ecs::World &world = engine.create_world(!isServer);

    ClientNetworkContext &netCtx = world.ctx().emplace<ClientNetworkContext>();
    netCtx.ntwClient = ntwClient;
    netCtx.serverEndpoint = serverEndpoint;
    netCtx.isServer = isServer;

    // stores inbox so the handleUDPMessage method can store user messages
    _inbox = &world.networkInbox();

    _inbox->addPlayerIDFromEndpoint(serverEndpoint);
    
    // Initialize the game
    initializeGame(world, isServer);
    engine.run(world);

    // setd inbox to null to make sure rcv method doesnt stores messages to a dead pointer
    _inbox = nullptr;

    std::cout << "[RTypeClientGame] Game loop ended" << std::endl;
}

void animation_player_ship_system(ecs::World &w, const float dt,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Text>& texts)
{
    auto& cltInfo = w.ctx().get<ClientOwnInfo>();
    auto &gs = w.ctx().get<rtype::GameState>();

    for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i] || !mots[i] || !texs[i])
            continue;

		Motion& m = *mots[i];
        Texture& t = *texs[i];

        const sf::IntRect base = ecs::AssetIDtoPath.at(static_cast<ecs::VisualAssetID>(t.texture_id)).rect;

        int multi = 2;
        if (m.velocityY >= 50)
            multi = 0;
        else if (m.velocityY <= -50)
            multi = 4;

        t.rect = sf::IntRect({base.position.x * multi, base.position.y}, {base.size.x, base.size.y});

        if (!plys[i]->alive) {
	        t.spriteColor = sf::Color(150, 150, 150, 150);
	        if(texts[i]) {
	        	texts[i]->fillColor = sf::Color(150, 150, 150, 255);
	        }
    	}
    }
}

void animation_enemy_basic_system(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<Tag>& tags)
{
    // Base enemy spritesheet layout: 8 columns x 2 rows with padding gaps.
    const int frameWidth = 32;
    const int frameHeight = 28;
    const int columns = 8;
    const int rows = 2;
    const int frameCount = columns * rows;
    const float frameDuration = 0.12f;
    const int startX = 1;
    const int startY = 3;
    const int gapX = 1;
    const int gapY = 5;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i]) {
            continue;
        }

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::EnemyBasic)) {
            continue;
        }

        ecs::entity e = w.registry.entity_from_index(i);
        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_ENEMY);
        }

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        const int currentFrame = static_cast<int>(chrono.elapsed / frameDuration) % frameCount;
        const int col = currentFrame % columns;
        const int row = currentFrame / columns;
        const int rectX = startX + col * (frameWidth + gapX);
        const int rectY = startY + row * (frameHeight + gapY);

        texs[i]->rect = {{rectX, rectY}, {frameWidth, frameHeight}};
    }
}

void animation_tracker_system(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<Tag>& tags)
{
    // Tracker spritesheet layout: 6 columns x 1 row with padding gaps.
    const int frameWidth = 32;
    const int frameHeight = 31;
    const int frameCount = 3;
    const float frameDuration = 0.3f;
    const int startX = 1;
    const int startY = 1;
    const int gapX = 1;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i]) {
            continue;
        }

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::Tracker)) {
            continue;
        }

        ecs::entity e = w.registry.entity_from_index(i);
        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_ENEMY);
        }

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        const int currentFrame = static_cast<int>(chrono.elapsed / frameDuration) % frameCount;
        const int rectX = startX + currentFrame * (frameWidth + gapX);

        texs[i]->rect = {{rectX, startY}, {frameWidth, frameHeight}};
    }
}

void animation_morgot_system(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<Tag>& tags)
{
    // Morgot spritesheet layout: 2 columns x 4 rows with small transparent gaps.
    const int frameWidth = 259;
    const int frameHeight = 141;
    const int columns = 2;
    const int rows = 4;
    const int frameCount = columns * rows;
    const float frameDuration = 0.22f;
    const int startX = 2;
    const int startY = 2;
    const int gapX = 6;
    const int gapY = 2;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i]) {
            continue;
        }

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::Morgot)) {
            continue;
        }

        ecs::entity e = w.registry.entity_from_index(i);
        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_ENEMY);
        }

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        const int currentFrame = static_cast<int>(chrono.elapsed / frameDuration) % frameCount;
        const int col = currentFrame % columns;
        const int row = currentFrame / columns;
        const int rectX = startX + col * (frameWidth + gapX);
        const int rectY = startY + row * (frameHeight + gapY);

        texs[i]->rect = {{rectX, rectY}, {frameWidth, frameHeight}};
    }
}

void animation_castor_system(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<CastorAnimationState>& states,
    ecs::sparse_array<Tag>& tags)
{
    // Castor spritesheet layout: 4 columns x 9 rows with uneven separators.
    const std::array<int, 4> colStart = {27, 189, 351, 508};
    const std::array<int, 4> colWidth = {155, 155, 155, 160};
    const std::array<int, 9> rowStart = {2, 217, 430, 644, 861, 1073, 1285, 1498, 1711};
    const int frameHeight = 204;

    const int baseRow = 1;
    const int loopColumns = 3;
    const int finalRow = static_cast<int>(rowStart.size()) - 1;
    const float frameDuration = 0.20f;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i]) {
            continue;
        }

        const auto textureId = static_cast<ecs::VisualAssetID>(texs[i]->texture_id);
        const bool isCastor = (textureId == ecs::VisualAssetID::Castor
            || textureId == ecs::VisualAssetID::CastorPhase2);
        if (!isCastor) {
            continue;
        }

        ecs::entity e = w.registry.entity_from_index(i);
        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!states[i]) {
            w.registry.emplace_component<CastorAnimationState>(e);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_ENEMY);
        }

        Chrono& chrono = *chronos[i];
        CastorAnimationState& state = *states[i];

        int col = 0;
        int row = baseRow;

        const bool wantsPhase2 = (textureId == ecs::VisualAssetID::CastorPhase2);

        if (state.phase == 0) {
            const float nextLoopTime = chrono.elapsed + dt;
            const int nextLoopCol = static_cast<int>(nextLoopTime / frameDuration) % loopColumns;
            if (wantsPhase2) {
                state.phase = 1;
                state.transitionCol = nextLoopCol;
                chrono.elapsed = 0.0f;
            } else {
                chrono.elapsed = nextLoopTime;
                col = nextLoopCol;
                row = baseRow;
            }
        }

        if (state.phase == 1) {
            chrono.elapsed += dt;
            int step = static_cast<int>(chrono.elapsed / frameDuration);
            row = baseRow + step;
            col = state.transitionCol;
            if (row >= finalRow) {
                row = finalRow;
                state.phase = 2;
                chrono.elapsed = 0.0f;
            }
        } else if (state.phase == 2) {
            const float nextLoopTime = chrono.elapsed + dt;
            const int nextLoopCol = static_cast<int>(nextLoopTime / frameDuration) % loopColumns;
            chrono.elapsed = nextLoopTime;
            col = nextLoopCol;
            row = finalRow;
        }

        const int rectX = colStart[col];
        const int rectY = rowStart[row];
        const int rectW = colWidth[col];

        texs[i]->rect = {{rectX, rectY}, {rectW, frameHeight}};
    }
}

void displayPlayersPseudo(ecs::World& w, const float /*dt*/,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Text>& texts,
    ecs::sparse_array<Texture>& texs)
{
    for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i] || !tarr[i] || !texs[i])
            continue;
        if (!texts[i]) {
	        w.registry.add_component<Text>(
	            w.registry.entity_from_index(i),
	            ECS_COMPAT_INIT(
	                Text,
	                0.f, -70.f, 1, "./src/Games/flappy/assets/fonts/SuperPixel.ttf",
	                plys[i]->pseudo, 30, ecs::ColorFromSkin.at(texs[i]->texture_id), 100, nullptr));
	    } else if (texts[i] && texts[i]->fillColor != ecs::ColorFromSkin.at(texs[i]->texture_id)) {
	    	texts[i]->fillColor = ecs::ColorFromSkin.at(texs[i]->texture_id);
	    }
    }
}

void scoreHudSystem(ecs::World& w, const float /*dt*/,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Text>& texts,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Camera>& cams)
{
	auto& gs = w.ctx().get<rtype::GameState>();

	if (!gs.inGame) {
		return;
	}

    auto& hud = w.ctx().get<ScoreHud>();
    const ecs::entity e = hud.entity;

    if (e.id() >= tarr.size() || e.id() >= texts.size())
        return;
    if (!tarr[e.id()] || !texts[e.id()])
        return;

    const Camera* cam = nullptr;
    for (size_t i = 0; i < cams.size(); ++i) {
        if (cams[i]) {
            cam = &(*cams[i]);
            break;
        }
    }

    float left = 0.f;
    float top = 0.f;
    if (cam) {
        const float viewWidth = cam->sizeX * cam->zoom;
        const float viewHeight = cam->sizeY * cam->zoom;
        left = cam->centerX - (viewWidth * 0.5f);
        top = cam->centerY - (viewHeight * 0.5f);
    }

    uint32_t score = 0;
    const auto& cltInfo = w.ctx().get<ClientOwnInfo>();
    for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i])
            continue;
        if (plys[i]->pseudo == cltInfo.pseudo) {
            score = plys[i]->score;
            break;
        }
    }

    Text& txt = *texts[e.id()];
    std::string label = "Score: " + std::to_string(score);
    if (txt.text != label)
        txt.text = std::move(label);

    float textWidth = 0.f;
    float textHeight = 0.f;
    float centerOffsetX = 0.f;
    float centerOffsetY = 0.f;
    if (txt.fontPtr == nullptr) {
        txt.fontPtr = w.gfx().loadFont(txt.fontID, txt.fontPath);
    }
    if (txt.fontPtr) {
        sf::Text measure(*txt.fontPtr, txt.text);
        measure.setCharacterSize(txt.characterSize);
        sf::FloatRect bounds = measure.getLocalBounds();
        textWidth = bounds.size.x;
        textHeight = bounds.size.y;
        centerOffsetX = bounds.position.x + (bounds.size.x * 0.5f);
        centerOffsetY = bounds.position.y + (bounds.size.y * 0.5f);
    }
    if (textWidth <= 0.f || textHeight <= 0.f) {
        textWidth = static_cast<float>(txt.text.size()) * txt.characterSize * 0.6f;
        textHeight = static_cast<float>(txt.characterSize);
        centerOffsetX = textWidth * 0.5f;
        centerOffsetY = textHeight * 0.5f;
    }

    Transform& tr = *tarr[e.id()];
    tr.x = left + kScoreMargin + centerOffsetX;
    tr.y = top + kScoreMargin + centerOffsetY;
}

void forceAnimationSystem(ecs::World &w, const float /*dt*/,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Tag>& tags)
{
    auto& cltInfo = w.ctx().get<ClientOwnInfo>();

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!mots[i] || !texs[i])
            continue;

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::ForceID))
            continue;
        Motion& m = *mots[i];
        Texture& t = *texs[i];

        const sf::IntRect base = ecs::AssetIDtoPath.at(ecs::VisualAssetID::ForceID).rect;

        if (m.velocityY >= 50)
            t.rect = sf::IntRect(
                { 6 * base.size.x, base.position.y },
                { base.size.x, base.size.y }
            );
        else if (m.velocityY <= -50)
            t.rect = sf::IntRect(
                { 4 * base.size.x, base.position.y },
                { base.size.x, base.size.y }
            );
        else {
            t.rect = sf::IntRect(
                { 5 * base.size.x, base.position.y },
                { base.size.x, base.size.y }
            );
        }
    }
}


void playerBulletAnimationSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<Tag>& tags)
{
    constexpr int frameWidth = 34;
    constexpr int frameHeight = 34;
    const int rectX = frameWidth;
    const int rectY = 1;

    constexpr int frames = 3;
    constexpr float frameDuration = 0.10f;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i])
            continue;

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::AllyBullet))
            continue;
        texs[i]->z_index = 10;
        ecs::entity e = w.registry.entity_from_index(i);

        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_PLAYER_BULLET);
        }

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        const int frame = static_cast<int>(chrono.elapsed / frameDuration) % frames;

        texs[i]->rect = sf::IntRect(
            {rectX * frame, rectY},
            {frameWidth, frameHeight}
        );
    }
}

void enemyBulletAnimationSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Texture>& texs,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<Tag>& tags)
{
    constexpr int frameWidth = 34;
    constexpr int frameHeight = 34;
    const int rectX = frameWidth;
    const int rectY = 1;

    constexpr int frames = 3;
    constexpr float frameDuration = 0.10f;

    for (size_t i = 0; i < texs.size(); ++i) {
        if (!texs[i])
            continue;

        if (texs[i]->texture_id != static_cast<uint16_t>(ecs::VisualAssetID::EnemyBullet))
            continue;

        ecs::entity e = w.registry.entity_from_index(i);

        if (!chronos[i]) {
            w.registry.emplace_component<Chrono>(e, 0.0f);
        }
        if (!tags[i]) {
            w.registry.emplace_component<Tag>(e, TAG_ENEMY_BULLET);
        }

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        const int frame = static_cast<int>(chrono.elapsed / frameDuration) % frames;

        texs[i]->rect = sf::IntRect(
            {rectX * frame, rectY},
            {frameWidth, frameHeight}
        );
    }
}

void startMusic(std::unique_ptr<sf::Music>& music, bool enabled)
{
    if (!enabled) {
        if (music) {
            music->stop();
            music.reset();
        }
        return;
    }

    if (!music)
        music = std::make_unique<sf::Music>();

    const char* musicPath = "./src/Games/rtype/assets/space_quest_looped_section.ogg";
    if (music->openFromFile(musicPath)) {
        music->setLooping(true);
        music->play();
    } else {
        std::cerr << "[RTypeClientGame] Failed to load music: " << musicPath << std::endl;
        music.reset();
    }
}

void registerComponents(ecs::World& world)
{
    world.ctx().emplace<ClientOwnInfo>();
    world.ctx().emplace<rtype::GameState>();
    world.registry.register_component<Transform>();
    world.registry.register_component<Motion>();
    world.registry.register_component<Renderable>();
    world.registry.register_component<PlayerStat>();
    world.registry.register_component<Texture>();
    world.registry.register_component<ParallaxLayer>();
    world.registry.register_component<BackgroundLayer>();
    world.registry.register_component<Chrono>();
    world.registry.register_component<Tag>();
    world.registry.register_component<CastorAnimationState>();
    world.registry.register_component<Force>();
    world.registry.register_component<LaserState>();
    world.registry.register_component<Health>();
}

ecs::entity createCamera(ecs::World& world, float viewWidth, float viewHeight)
{
    ecs::entity c = world.registry.spawn_entity();
    world.registry.emplace_component<Camera>(c, viewWidth, viewHeight, 0.f, 0.f, 0.f, 1.f);
    return c;
}

void createBackgrounds(ecs::World& world, float viewWidth, float viewHeight)
{
    auto spawn_background = [&](ecs::VisualAssetID assetId, int group, bool visible, int zIndex) {
        ecs::entity background = world.registry.spawn_entity();
        world.registry.emplace_component<Renderable>(background, visible);

        auto& backgroundTexture = world.registry.emplace_component<Texture>(
            background,
            static_cast<uint16_t>(assetId),
            ecs::AssetIDtoPath.at(assetId).path
        );
        backgroundTexture->z_index = zIndex;

        sf::Texture* backgroundRaw = world.gfx().loadTexture(
            static_cast<uint16_t>(assetId),
            backgroundTexture->texture_path
        );

        const float backgroundScale = compute_cover_scale(backgroundRaw, viewWidth, viewHeight);
        world.registry.emplace_component<Transform>(background, 0.f, 0.f, 0.f, backgroundScale);
        world.registry.emplace_component<BackgroundLayer>(background, group, 0.f, 0.f, backgroundScale);
        return background;
    };

    spawn_background(ecs::VisualAssetID::BackgroundBlue, kParallaxGroupBlue, true, -100);
    spawn_background(ecs::VisualAssetID::OldBackground, kParallaxGroupOld, false, -100);

    ecs::entity bgMenu = world.registry.spawn_entity();

	world.registry.emplace_component<Transform>(bgMenu, 0.f, 0.f, 0.f, 2.2f);
	world.registry.emplace_component<Renderable>(bgMenu, true);
    auto& txtu = world.registry.emplace_component<Texture>(bgMenu, static_cast<uint16_t>(ecs::VisualAssetID::BackgroundMenu), ecs::AssetIDtoPath.at(ecs::VisualAssetID::BackgroundMenu).path);
    txtu->loaded = false;
    txtu->z_index = 100;
}

void createParallaxScenes(ecs::World& world, float viewWidth)
{
    auto spawn_parallax = [&](ecs::VisualAssetID assetId, int group, bool visible,
        float x, float y, float scale, float speedX, int zIndex) {
        ecs::entity e = world.registry.spawn_entity();
        world.registry.emplace_component<Transform>(e, x, y, 0.f, scale);
        world.registry.emplace_component<Renderable>(e, visible);
        auto& tex = world.registry.emplace_component<Texture>(
            e,
            static_cast<uint16_t>(assetId),
            ecs::AssetIDtoPath.at(assetId).path
        );
        tex->z_index = zIndex;
        sf::Texture* raw = world.gfx().loadTexture(static_cast<uint16_t>(assetId), tex->texture_path);
        world.registry.emplace_component<ParallaxLayer>(e, make_parallax_layer(raw, scale, viewWidth, speedX));
        world.registry.emplace_component<BackgroundLayer>(e, group, x, y, scale);
        return e;
    };

    spawn_parallax(ecs::VisualAssetID::PlanetBig, kParallaxGroupBlue, true, 320.f, -260.f, 6.0f, -20.f, -60);
    spawn_parallax(ecs::VisualAssetID::PlanetSmall, kParallaxGroupBlue, true, -520.f, 220.f, 4.0f, -35.f, -55);
    spawn_parallax(ecs::VisualAssetID::Asteroid1, kParallaxGroupBlue, true, 680.f, -120.f, 4.0f, -90.f, -40);
    spawn_parallax(ecs::VisualAssetID::Asteroid2, kParallaxGroupBlue, true, -240.f, 320.f, 3.5f, -120.f, -35);

    spawn_parallax(ecs::VisualAssetID::OldStars, kParallaxGroupOld, false, 0.f, 0.f, 6.0f, -12.f, -90);
    spawn_parallax(ecs::VisualAssetID::OldFarPlanets, kParallaxGroupOld, false, -420.f, 180.f, 4.5f, -20.f, -80);
    spawn_parallax(ecs::VisualAssetID::OldRingPlanet, kParallaxGroupOld, false, 520.f, -220.f, 4.0f, -38.f, -70);
    spawn_parallax(ecs::VisualAssetID::OldBigPlanet, kParallaxGroupOld, false, 300.f, 260.f, 5.5f, -55.f, -60);
}

void setupTransitionEffects(ecs::World& world, float viewWidth, float viewHeight)
{
    auto& backgroundState = world.ctx().emplace<BackgroundState>();
    backgroundState.activeGroup = kParallaxGroupBlue;
    backgroundState.groupCount = kParallaxGroupCount;

    auto& transitionState = world.ctx().emplace<TransitionState>();
    transitionState.viewWidth = viewWidth;
    transitionState.viewHeight = viewHeight;

    world.ctx().emplace<ecs::RenderOverlayHook>(ecs::RenderOverlayHook{
        [](ecs::World& w, float dt) {
            draw_transition_overlay(w, dt);
            draw_laser_overlay(w, dt);
        }
    });
}

void setupLaserEffects(ecs::World& world, float viewWidth, float viewHeight)
{
	auto& laserSound = world.ctx().emplace<LaserSoundShoot>();
    if (!laserSound.soundBuffer.loadFromFile(kLaserSoundPath)) {
        return;
    }
    laserSound.sound = std::make_unique<sf::Sound>(laserSound.soundBuffer);
    laserSound.laserSoundLoaded = true;
    // auto& laserState = world.ctx().emplace<LaserState>();
    // laserState.viewWidth = viewWidth;
    // laserState.viewHeight = viewHeight;
    // ensure_laser_sound(laserState);
}

ecs::entity createScoreHud(ecs::World& world, float viewWidth, float viewHeight)
{
    ecs::entity hud = world.registry.spawn_entity();
    world.registry.emplace_component<Transform>(
        hud,
        -viewWidth * 0.5f + kScoreMargin - 1000,
        -viewHeight * 0.5f + kScoreMargin - 1000,
        0.f,
        1.f
    );
    world.registry.emplace_component<Renderable>(hud, true);
    world.registry.emplace_component<Text>(hud, Text{
        0.f,
        0.f,
        kScoreFontId,
        kScoreFontPath,
        "Score: 0",
        kScoreFontSize,
        sf::Color::White,
        200,
        nullptr
    });
    return hud;
}

void GameStateReceiveSystem(ecs::World& w, const float /*dt*/) {
    // auto& netCtx = w.ctx().get<ClientNetworkContext>();
    rtype::GameState &gs = w.ctx().get<rtype::GameState>();
    auto& inbox = w.networkInbox();

    while (auto opt = inbox.queues[rtype::MSG_GAME_STATE].pop()) {
        auto& msg = *opt;

        size_t offset = 0;


        bool oldmenutogame = gs.inMenutoGame;
        bool oldLevelTransition = gs.inLevelTransition;
        bool oldEndTransition = gs.inEndTransition;
        net::read(msg.data, offset, gs.inMenu);
	    net::read(msg.data, offset, gs.inMenutoGame);
	    net::read(msg.data, offset, gs.inGame);
	    net::read(msg.data, offset, gs.inLevelTransition);
	    net::read(msg.data, offset, gs.inEndTransition);
	    net::read(msg.data, offset, gs.inEnd);

	    auto& transition = w.ctx().get<TransitionState>();
	    auto& background = w.ctx().get<BackgroundState>();

	    if ((oldmenutogame == false && gs.inMenutoGame == true) ||
            (!oldLevelTransition && gs.inLevelTransition) ||
            (!oldEndTransition && gs.inEndTransition)) {
		    if (!transition.active) {
	            transition.active = true;
	            transition.stage = TransitionStage::FadeIn;
	            transition.timer = 0.f;
	            transition.nextGroup = (background.activeGroup + 1) % background.groupCount;
	            init_starfield(transition);
	            hide_backgrounds(w);
		    }

		    auto &texs = w.registry.get_components<Texture>();
		    auto &rends = w.registry.get_components<Renderable>();
		    for (size_t i = 0; i < texs.size(); ++i) {
	        	if (texs[i] && texs[i]->texture_id == static_cast<uint16_t>(ecs::VisualAssetID::BackgroundMenu)) {
	        		rends[i]->toDraw = false;
	        		break;
	        	}
			}
		}
    }

    // send ack
}

struct HeartbeatTimer {
	float sinceLastHeartbeat = 0.f;
	float heartbeatTimer = 1.f;
};

void HeartbeatSendSystem(ecs::World& w, const float dt) {
    auto &netCtx = w.ctx().get<ClientNetworkContext>();
    auto &hb = w.ctx().get<HeartbeatTimer>();

    hb.sinceLastHeartbeat += dt;
    
    if (hb.sinceLastHeartbeat < hb.heartbeatTimer)
    	return;
    
    Message msg;
    msg.payload.reserve(4);
    msg.payload.push_back(rtype::MSG_HEARTBEAT);

    msg.length = static_cast<uint128_t>(msg.payload.size());
    msg.crc = 0;

    // std::cout << "sending heartbeat\n";
    netCtx.ntwClient->sendUDP(msg, netCtx.serverEndpoint);

    hb.sinceLastHeartbeat = 0;
}

struct ColorRainbowOffset {
	float t = 0.f;
};

void RedHitSystem(ecs::World& w, const float dt,
	ecs::sparse_array<Health>& healths,
	ecs::sparse_array<Texture>& txts,
	ecs::sparse_array<PlayerStat>& plys)
{
	ColorRainbowOffset tcolor = w.ctx().get<ColorRainbowOffset>();
	tcolor.t += dt * 100;

	for (size_t i = 0; i < healths.size(); ++i) {
        if (!healths[i] || !txts[i]) {
        	continue;
        }

        auto& texture = *txts[i];
        auto& health = *healths[i];

        if (health.invincible) {
        	std::uint8_t r = static_cast<std::uint8_t>(127.f * (std::sin(tcolor.t + 0.f) + 1.f));
			std::uint8_t g = static_cast<std::uint8_t>(127.f * (std::sin(tcolor.t + 2.f) + 1.f));
			std::uint8_t b = static_cast<std::uint8_t>(127.f * (std::sin(tcolor.t + 4.f) + 1.f));
			texture.spriteColor = sf::Color(r, g, b);
        	continue;
        }

        if (health.hit) {
        	if (!plys[i]) {
        		std::cout << "sometjing not player got hit\n";
        	}
        	texture.spriteColor = sf::Color(255, 0, 0);
        } else if (plys[i] && plys[i]->alive) {
        	texture.spriteColor = sf::Color::White;
        } else if (!health.hit && !plys[i]) {
        	texture.spriteColor = sf::Color::White;
        }

    }
}

void registerClientSystems(ecs::World& world)
{
    world.add_system<>(ecs::InputStateSendSystem);
    world.add_system<>(background_transition_system);
    world.add_system<PlayerStat, LaserState>(laser_effect_system);

    // world.add_system<Transform, Motion>(GravitySystem);
    world.add_system<Motion, PlayerStat, Texture, Text>(animation_player_ship_system);
    world.add_system<Transform, ParallaxLayer, BackgroundLayer, Renderable>(parallax_layer_system);

    world.add_system<Transform, PlayerStat, Text, Texture>(displayPlayersPseudo);

    world.add_system<Texture>(ecs::SnapshotReceiveSystem);
    world.add_system<>(GameStateReceiveSystem);
    world.add_system<Transform, Text, PlayerStat, Camera>(scoreHudSystem);
    world.add_system<Texture, Chrono, Tag>(animation_enemy_basic_system);
    world.add_system<Texture, Chrono, Tag>(animation_tracker_system);
    world.add_system<Texture, Chrono, Tag>(animation_morgot_system);
    world.add_system<Texture, Chrono, CastorAnimationState, Tag>(animation_castor_system);
    world.add_system<Texture, Chrono, Tag>(playerBulletAnimationSystem);
    world.add_system<Texture, Chrono, Tag>(enemyBulletAnimationSystem);
    world.add_system<Motion, Texture, Tag>(forceAnimationSystem);
    world.add_system<>(HeartbeatSendSystem);
    world.add_system<Health, Texture, PlayerStat>(RedHitSystem);
}

void RTypeClientGame::initializeGame(ecs::World& world, bool isServer) {
    std::cout << "[RTypeClientGame] Initializing game (isServer=" << isServer << ")..." << std::endl;

    // Toggle musique ici
    const bool enableMusic = true;
    if (!isServer) {
        startMusic(_music, enableMusic);
    }

    registerComponents(world);

    const float viewWidth = 1920.f;
    const float viewHeight = 1080.f;

    createCamera(world, viewWidth, viewHeight);
    createBackgrounds(world, viewWidth, viewHeight);
    createParallaxScenes(world, viewWidth);
    apply_background_group(world, kParallaxGroupBlue);
    setupTransitionEffects(world, viewWidth, viewHeight);
    setupLaserEffects(world, viewWidth, viewHeight);

    ecs::entity scoreHud = createScoreHud(world, viewWidth, viewHeight);
    world.ctx().emplace<ScoreHud>(ScoreHud{scoreHud});
    world.ctx().emplace<HeartbeatTimer>();
    world.ctx().emplace<ColorRainbowOffset>();

    registerClientSystems(world);

    hide_backgrounds(world);

    std::cout << "[RTypeClientGame] Game initialized" << std::endl;
}
