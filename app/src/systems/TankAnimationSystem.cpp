#include "TankAnimationSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

#include "EnemyMovementSystem.h"
#include "EnemyTurretSystem.h"
#include "PlayerInputSystem.h"
#include "PlayerTurretSystem.h"
#include "components/EnemyComponent.h"
#include "components/EnemyTurretComponent.h"
#include "components/HealthComponent.h"
#include "components/PlayerComponent.h"
#include "components/PlayerTurretComponent.h"
#include "util/TankAnimationUtil.h"
#include "engine/animation/util/AnimatorUtil.h"
#include "engine/ecs/components/AnimatorComponent.h"

namespace app
{
    const std::string IdleClip = "Idle";
    const std::string DriveClip = "Drive";
    const std::string ShootClip = "Shoot";

    constexpr size_t BaseLayer = 0;
    constexpr size_t ShootLayer = 2;
    constexpr float DriveSpeedPerMoveSpeed = 0.4f;

    static std::optional<float> GetDriveSpeed(const PlayerComponent& player)
    {
        if (player.isMovingUp || player.isMovingDown || player.isMovingLeft || player.isMovingRight)
        {
            return player.moveSpeed * DriveSpeedPerMoveSpeed;
        }
        return std::nullopt;
    }

    static std::optional<float> GetDriveSpeed(const EnemyComponent& enemy)
    {
        if (enemy.isMoving)
        {
            return enemy.moveSpeed * DriveSpeedPerMoveSpeed;
        }
        return std::nullopt;
    }

    static constexpr float PredictedDamageMemory = 3.f;

    static bool TakeUnseenDamage(HealthComponent& health, const float dt)
    {
        health.predictedDamageAge += dt;
        if (health.predictedDamageAge > PredictedDamageMemory)
        {
            health.predictedDamage = 0.f;
        }

        const float drop = health.animatedHealth - health.health;
        health.animatedHealth = health.health;
        if (drop <= 0.f)
        {
            return false;
        }
        const float seen = std::min(drop, health.predictedDamage);
        health.predictedDamage -= seen;
        return drop > seen;
    }

    static void UpdateBodyAnimation(ecs::components::AnimatorComponent& body, const std::optional<float>& driveSpeed)
    {
        const auto& clip = driveSpeed ? DriveClip : IdleClip;
        if (body.layers.size() <= BaseLayer || body.layers[BaseLayer].clip.name != clip || !body.layers[BaseLayer].playing)
        {
            animation::util::Play(body, BaseLayer, clip);
        }
        body.layers[BaseLayer].speed = driveSpeed.value_or(1.f);
    }

    static void UpdateTurretAnimation(ecs::components::AnimatorComponent& turret,
                                      ecs::components::AnimatorComponent& body,
                                      const uint32_t fireCount,
                                      uint32_t& animatedFireCount,
                                      const bool damaged)
    {
        if (turret.layers.size() <= BaseLayer)
        {
            turret.layers.resize(BaseLayer + 1);
        }
        turret.layers[BaseLayer] = body.layers[BaseLayer];

        if (damaged)
        {
            animation::util::Play(turret, util::DamageLayer, util::DamageClip, false, animation::AnimationBlendMode::Additive);
        }

        if (animatedFireCount != fireCount)
        {
            animatedFireCount = fireCount;
            animation::util::Play(body, ShootLayer, ShootClip, false, animation::AnimationBlendMode::Additive);
            animation::util::Play(turret, ShootLayer, ShootClip, false, animation::AnimationBlendMode::Additive);
        }
    }

    ecs::SystemDeclaration TankAnimationSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<ecs::components::AnimatorComponent>()
               .WithComponent<HealthComponent>()
               .WithVariantComponent<PlayerComponent, EnemyComponent>(ecs::ComponentMutability::Immutable)
               .WithHeirachyQuery<PlayerTurretComponent>()
               .WithHeirachyQuery<EnemyTurretComponent>()
               .WithDependency<PlayerInputSystem>()
               .WithDependency<PlayerTurretSystem>()
               .WithDependency<EnemyMovementSystem>()
               .WithDependency<EnemyTurretSystem>();
    }

    void TankAnimationSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [this](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* animators = updateData.GetComponentArray<ecs::components::AnimatorComponent>();
            auto* healthComps = updateData.GetComponentArray<HealthComponent>();
            const auto* session = updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>();

            const auto turretQuery = ecs::HeirachyQueryDeclaration()
                .WithComponent<ecs::components::AnimatorComponent>()
                .WithVariantComponent<PlayerTurretComponent, EnemyTurretComponent>(ecs::ComponentMutability::Mutable);

            std::visit([&](auto* drivers)
            {
                for (size_t i = 0; i < entities.size(); ++i)
                {
                    auto& body = animators[i];
                    const auto driveSpeed = GetDriveSpeed(drivers[i]);
                    UpdateBodyAnimation(body, driveSpeed);

                    // The authority plays the damage clip where the damage is dealt.
                    auto& health = healthComps[i];
                    const bool unseen = TakeUnseenDamage(health, updateData.GetDeltaTime());
                    const bool damaged = unseen && !se::net::util::NetworkUtil::HasAuthority(session);
                    if (damaged)
                    {
                        animation::util::Play(body, util::DamageLayer, util::DamageClip, false, animation::AnimationBlendMode::Additive);
                    }

                    RunChildQuery(entities[i], turretQuery, [&body, damaged](const ecs::SystemUpdateData& childData)
                    {
                        auto* turret = childData.GetComponentArray<ecs::components::AnimatorComponent>();
                        std::visit([turret, &body, damaged](auto* gun)
                        {
                            UpdateTurretAnimation(*turret, body, gun->fireCount, gun->animatedFireCount, damaged);
                        }, childData.GetVariantComponentArray<PlayerTurretComponent, EnemyTurretComponent>());
                        return false;
                    });
                }
            }, updateData.GetVariantComponentArray<const PlayerComponent, const EnemyComponent>());
        });
    }
}
