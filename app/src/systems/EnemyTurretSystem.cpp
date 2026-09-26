#include "EnemyTurretSystem.h"

#include "EnemyWorldStateSystem.h"
#include "engine/ecs/components/TransformComponent.h"
#include "components/EnemyTurretComponent.h"
#include "engine/geo/components/AABBColliderComponent.h"
#include "engine/geo/util/CollisionUtil.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "components/HealthComponent.h"
#include "components/BulletComponent.h"

namespace app
{
    ecs::SystemDeclaration EnemyTurretSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithComponent<EnemyTurretComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithSingletonComponent<const EnemyWorldStateComponent>()
               .WithDependency<EnemyWorldStateSystem>();
    }

    void EnemyTurretSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* turrets = updateData.GetComponentArray<EnemyTurretComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            const auto* worldState = updateData.GetSingletonComponent<const EnemyWorldStateComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                auto& transform = transforms[i];
                auto& turret = turrets[i];

                if (transform.parent)
                {
                    math::Vec3 worldPos = math::Vec3{ transform.worldTransform[3].x, transform.worldTransform[3].y, transform.worldTransform[3].z };
                    if (worldPos == std::numeric_limits<float>::max())
                    {
                        continue;
                    }

                    math::Vec3 playerLocalPos = math::Inverse(transform.parent->worldTransform) * math::Vec4{ worldState->playerPos.x, worldState->playerPos.y, worldState->playerPos.z, 1.f };
                    math::Vec3 dir = playerLocalPos - transform.pos;
                    transform.rot.y = math::Degrees(std::atan2(dir.x, dir.z));

                    math::Vec3 f = math::Normalized(dir);

                    worldPos = math::Vec3{ transform.worldTransform[3].x, transform.worldTransform[3].y, transform.worldTransform[3].z };
                    auto* world = Application::Get()->GetWorld();

                    math::Vec3 forward = transform.parent->worldTransform * math::Vec4(f, 0.f);
                    auto bulletPos = worldPos + forward * 2;

                    turret.fireTimer += Application::Get()->GetDeltaTime();
                    if (turret.fireTimer >= turret.fireInterval)
                    {
                        turret.fireTimer = 0.f;

                        auto newPrefab = world->InstantiatePrefab(world->GetDefaultScene(), asset::AssetManager::Get()->GetAsset<ecs::Prefab>("/assets/prefabs/enemy_bullet.sass"), &bulletPos, nullptr, nullptr, false);
                        std::function func = [forward, parent = entity](const ecs::Id&, BulletComponent* bullet, geo::components::AABBColliderComponent* aabb)
                        {
                            bullet->velocity = forward;

                            aabb->onCollisionEnter.Subscribe([](ecs::Id bullet, ecs::Id other)
                            {
                                auto* world = Application::Get()->GetWorld();
                                world->DestroyEntity(bullet);
                                if (world->HasComponent<HealthComponent>(other))
                                {
                                    auto* health = world->GetComponent<HealthComponent>(other);
                                    health->health -= 20;
                                }
                            });

                        };
                        newPrefab.ForEachEntity<BulletComponent, geo::components::AABBColliderComponent>(func);
                    }
                }
            }
        });
    }
}
