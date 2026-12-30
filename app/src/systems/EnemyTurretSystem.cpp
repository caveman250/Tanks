#include "EnemyTurretSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

#include "EnemyMovementSystem.h"
#include "util/TankAnimationUtil.h"
#include "engine/ecs/util/TransformUtil.h"
#include "EnemyWorldStateSystem.h"
#include "engine/ecs/components/TransformComponent.h"
#include "components/EnemyTurretComponent.h"
#include "engine/geo/components/OBBColliderComponent.h"
#include "engine/geo/util/CollisionUtil.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "components/HealthComponent.h"
#include "components/BulletComponent.h"
#include "engine/navigation/RecastNavMesh.h"

namespace app
{
    ecs::SystemDeclaration EnemyTurretSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<EnemyTurretComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithSingletonComponent<EnemyWorldStateComponent>()
               .WithSingletonComponent<const geo::singleton_components::CollisionComponent>()
               .WithDependency<EnemyWorldStateSystem>()
               .WithDependency<EnemyMovementSystem>();
    }

    struct TurretAim
    {
        float localYawDegrees = 0.f;
        math::Vec3 worldForward = {};
    };

    TurretAim WorldDirToLocalYaw(const math::Vec3& worldHeading, const math::Mat4& parentWorldTransform)
    {
        const auto heading = Normalized(worldHeading);

        const math::Vec3 parentX(parentWorldTransform[0]);
        const math::Vec3 parentZ(parentWorldTransform[2]);
        const float determinant = parentX.x * parentZ.z - parentZ.x * parentX.z;

        const float localX = (heading.x * parentZ.z - parentZ.x * heading.z) / determinant;
        const float localZ = (parentX.x * heading.z - heading.x * parentX.z) / determinant;

        const float yawRadians = std::atan2(localX, localZ);
        const float yawDegrees = math::Degrees(yawRadians);
        const math::Vec3 localForward(std::sin(yawRadians), 0.f, std::cos(yawRadians));
        const math::Vec3 worldForward = parentWorldTransform * math::Vec4(localForward, 0.f);
        const float worldForwardLengthSquared = math::MagnitudeSquared(worldForward);

        return TurretAim{ yawDegrees, worldForward / std::sqrt(worldForwardLengthSquared) };
    }

    TurretAim CalculateAim(const math::Vec3& previousWorldForward,
                             const math::Vec3& targetWorldDirection,
                             const math::Mat4& parentWorldTransform,
                             const float maxTurnDegrees)
    {
        const auto currentHeading = math::DirToYawDegrees(previousWorldForward);
        const auto targetHeading = math::DirToYawDegrees(targetWorldDirection);

        const float delta = math::SignedDeltaDegrees(targetHeading, currentHeading);
        const float turn = std::clamp(delta, -std::max(0.f, maxTurnDegrees), std::max(0.f, maxTurnDegrees));
        const float newHeadingRadians = math::Radians(currentHeading + turn);
        const math::Vec3 newWorldHeading(std::sin(newHeadingRadians), 0.f, std::cos(newHeadingRadians));
        return WorldDirToLocalYaw(newWorldHeading, parentWorldTransform);
    }

    void EnemyTurretSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            if (!se::net::util::NetworkUtil::HasAuthority(updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>()))
            {
                return;
            }

            auto* world = Application::Get()->GetWorld();
            auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
            const auto& entities = updateData.GetEntities();
            auto* turrets = updateData.GetComponentArray<EnemyTurretComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            auto* worldState = updateData.GetSingletonComponent<EnemyWorldStateComponent>();
            const auto* collision = updateData.GetSingletonComponent<const geo::singleton_components::CollisionComponent>();

            if (!worldState || !collision)
            {
                return;
            }

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                auto& transform = transforms[i];
                auto& turret = turrets[i];

                const auto parentWorldTransform = transform.parent ? ecs::util::BuildWorldTransform(*transform.parent) : math::Mat4(1.f);
                if (transform.worldTransform[3].x == std::numeric_limits<float>::max())
                {
                    continue;
                }

                const auto worldPos = ecs::util::BuildWorldPosition(transform, parentWorldTransform);
                auto& memory = worldState->enemyMemory[world->GetParent(entity)];
                const math::Vec3 targetPos = memory.hasLOS ? memory.targetPos : memory.lastPlayerPos;
                const math::Vec3 previousWorldForward(transform.worldTransform[2]);
                const auto aim = CalculateAim(previousWorldForward, targetPos - worldPos, parentWorldTransform, turret.rotateSpeed);

                transform.rot.y = aim.localYawDegrees;

                if (memory.hasLOS)
                {
                    const auto targetHeading = math::DirToYawDegrees(targetPos - worldPos);
                    const auto currentHeading = math::DirToYawDegrees(aim.worldForward);

                    if (std::abs(math::SignedDeltaDegrees(targetHeading, currentHeading)) <
                            turret.acceptableFireAngleDegrees)
                    {
                        turret.fireTimer += Application::Get()->GetDeltaTime();
                        if (turret.fireTimer >= turret.fireInterval)
                        {
                            // turret.fireTimer = 0.f;
                            // ++turret.fireCount;
                            //
                            // const math::Vec3 forward = aim.worldForward;
                            // const math::Vec3 bulletPos = worldPos + forward * 1.5f;
                            // auto* world = Application::Get()->GetWorld();
                            // auto newPrefab = world->InstantiatePrefab(world->GetDefaultScene(),
                            //     asset::AssetManager::Get()->GetAsset<ecs::Prefab>("/assets/prefabs/enemy_bullet.sass"),
                            //     &bulletPos, nullptr, nullptr, false);
                            // std::function func = [session, forward](const ecs::Id&, BulletComponent* bullet, geo::components::OBBColliderComponent* obb)
                            // {
                            //     bullet->velocity = forward * 10.f;
                            //     obb->onCollisionEnter.Subscribe([session](ecs::Id bullet, ecs::Id other)
                            //     {
                            //         auto* world = Application::Get()->GetWorld();
                            //         const auto* transform = world->GetComponent<ecs::components::TransformComponent>(bullet);
                            //         se::net::util::NetworkUtil::SpawnParticleSystem(session, *world, "/assets/particles/bullet_impact.sass", transform->pos);
                            //         world->DestroyEntity(bullet);
                            //         if (world->HasComponent<HealthComponent>(other))
                            //         {
                            //             auto* health = world->GetComponent<HealthComponent>(other);
                            //             health->health -= 20;
                            //             util::PlayDamageAnim(other);
                            //         }
                            //     });
                            // };
                            // newPrefab.ForEachEntity<BulletComponent, geo::components::OBBColliderComponent>(func);
                            // se::net::util::NetworkUtil::SpawnParticleSystem(session, *world, "/assets/particles/muzzle_smoke.sass", bulletPos, forward);
                        }
                    }
                }
            }
        });
    }
}
