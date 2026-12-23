#include "TankAnimationSystem.h"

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
                                      bool& hasFired)
    {
        if (turret.layers.size() <= BaseLayer)
        {
            turret.layers.resize(BaseLayer + 1);
        }
        turret.layers[BaseLayer] = body.layers[BaseLayer];

        if (hasFired)
        {
            hasFired = false;
            animation::util::Play(body, ShootLayer, ShootClip, false, animation::AnimationBlendMode::Additive);
            animation::util::Play(turret, ShootLayer, ShootClip, false, animation::AnimationBlendMode::Additive);
        }
    }

    ecs::SystemDeclaration TankAnimationSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithComponent<ecs::components::AnimatorComponent>()
               .WithComponent<const HealthComponent>()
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

                    RunChildQuery(entities[i], turretQuery, [&body](const ecs::SystemUpdateData& childData)
                    {
                        auto* turret = childData.GetComponentArray<ecs::components::AnimatorComponent>();
                        std::visit([turret, &body](auto* gun)
                        {
                            UpdateTurretAnimation(*turret, body, gun->hasFired);
                        }, childData.GetVariantComponentArray<PlayerTurretComponent, EnemyTurretComponent>());
                        return false;
                    });
                }
            }, updateData.GetVariantComponentArray<const PlayerComponent, const EnemyComponent>());
        });
    }
}
