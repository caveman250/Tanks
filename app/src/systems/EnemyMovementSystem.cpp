#include "EnemyMovementSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

#include "EnemyWorldStateSystem.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/geo/components/OBBColliderComponent.h"
#include "engine/geo/util/CollisionUtil.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "components/EnemyComponent.h"
#include "engine/navigation/RecastNavMesh.h"
#include "engine/navigation/singleton_components/NavMeshComponent.h"

namespace app
{
    ecs::SystemDeclaration EnemyMovementSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<EnemyComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithComponent<const geo::components::OBBColliderComponent>()
               .WithSingletonComponent<EnemyWorldStateComponent>()
               .WithSingletonComponent<const navigation::singleton_components::NavMeshComponent>()
               .WithSingletonComponent<const geo::singleton_components::CollisionComponent>()
               .WithDependency<EnemyWorldStateSystem>();
    }

    void EnemyMovementSystem::OnFixedUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            if (!se::net::util::NetworkUtil::HasAuthority(updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()))
            {
                return;
            }

            const auto& entities = updateData.GetEntities();
            auto* enemies = updateData.GetComponentArray<EnemyComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            auto* worldState = updateData.GetSingletonComponent<EnemyWorldStateComponent>();
            const auto* navMesh = updateData.GetSingletonComponent<const navigation::singleton_components::NavMeshComponent>();
            const auto* collision = updateData.GetSingletonComponent<const geo::singleton_components::CollisionComponent>();

            if (!navMesh || !collision)
            {
                return;
            }

            float dt = Application::Get()->GetDeltaTime();
            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                auto& enemy = enemies[i];
                auto& transform = transforms[i];
                enemy.isMoving = false;
                const auto collider = collision->colliders.find(entities[i]);
                if (collider == collision->colliders.end() || worldState->players.empty()) continue;

                auto& memory = worldState->enemyMemory[entity];

                const math::Vec3 enemyPos(collider->second.worldTransform[3]);
                const auto target = std::ranges::min_element(worldState->players, {}, [&enemyPos](const PlayerTarget& player)
                {
                    return math::MagnitudeSquared(player.pos - enemyPos);
                });
                const math::Vec3 playerPos = target->pos;
                memory.targetPos = playerPos;

                memory.hasLOS = false;

                static string::Symbol playerChannel = "Player";
                static string::Symbol enemyChannel = "Enemy";

                if (MagnitudeSquared(memory.hurtFromDir) > 0.f)
                {
                    transform.worldTransform[2] = math::Vec4(memory.hurtFromDir, transform.worldTransform[2].w);
                    memory.hurtFromDir = {};
                }

                const auto targetHeading = math::DirToYawDegrees(playerPos - transform.pos);
                const auto currentHeading = math::DirToYawDegrees(transform.worldTransform[2]);
                if (std::abs(math::SignedDeltaDegrees(targetHeading, currentHeading)) < 90.f)
                {
                    memory.hasLOS = geo::util::HasLineOfSight(enemyPos, target->obb, collision, { playerChannel, enemyChannel });
                }

                if (!memory.hasLOS)
                {
                    for (const auto& alert : worldState->alerts)
                    {
                        if (math::MagnitudeSquared(transform.pos - alert.pos) < alert.radius * alert.radius)
                        {
                            memory.lastTargetPos = alert.pos;
                            break;
                        }
                    }
                }

                float targetDeltaSq = math ::MagnitudeSquared(playerPos - memory.lastTargetPos);
                if ((enemy.path.empty() || (memory.hasLOS && targetDeltaSq > enemy.repathThresholdSq)))
                {
                    if (memory.hasLOS)
                    {
                        constexpr float EnemyPathStoppingDistance = 1.5f;
                        enemy.path = navigation::util::FindPath(navMesh->navMesh, enemyPos, playerPos, EnemyPathStoppingDistance, true);
                        memory.lastPlayerPos = playerPos;
                    }
                    else
                    {
                        float distSq = math::MagnitudeSquared(memory.lastTargetPos - enemyPos);
                        if (distSq > 0.2f * 0.2f)
                        {
                            enemy.path = navigation::util::FindPath(navMesh->navMesh, enemyPos, memory.lastTargetPos, 0.f, true);
                        }
                    }
                }

                if (!enemy.path.empty())
                {
                    math::Vec3 dest = enemy.path.front();
                    memory.lastTargetPos = dest;
                    math::Vec3 dir = dest - enemyPos;
                    dir.y = 0.0f;

                    float distSq = math::MagnitudeSquared(dir);
                    float dist = std::sqrt(distSq);

                    if (distSq > FLT_EPSILON)
                    {
                        dir = math::Normalized(dir);
                    }

                    float moveDist = enemy.moveSpeed * dt;
                    const math::Vec3 worldDisplacement = dir * std::min(moveDist, dist);
                    const math::Mat4 parentWorldTransform = transform.parent ? transform.parent->worldTransform : math::Mat4(1.f);
                    if (const auto localDisplacement = geo::util::WorldVectorToLocal(worldDisplacement, parentWorldTransform))
                    {
                        transform.pos += *localDisplacement;
                        enemy.isMoving = math::MagnitudeSquared(worldDisplacement) > 1e-8f;
                    }

                    const float arrivalRadius = 0.2f;
                    if (dist < arrivalRadius)
                    {
                        enemy.path.pop_front();
                    }
                    else
                    {
                        transform.rot.y = math::Degrees(std::atan2(dir.x, dir.z));
                    }
                }
            }
        });
    }
}
