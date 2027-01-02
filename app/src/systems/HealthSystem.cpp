#include "HealthSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"

#include "components/BulletComponent.h"
#include "components/HealthComponent.h"
#include "components/PlayerTurretComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"
#include "singleton_components/RespawnComponent.h"

namespace app
{
    ecs::SystemDeclaration HealthSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<se::net::singleton_components::NetworkSessionComponent>()
               .WithSingletonComponent<RespawnComponent>()
               .WithComponent<const HealthComponent>()
               .WithComponent<const ecs::components::TransformComponent>();
    }

    void HealthSystem::OnFixedUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
            if (!se::net::util::NetworkUtil::HasAuthority(session))
            {
                return;
            }

            const auto& entities = updateData.GetEntities();
            const auto* healthComps = updateData.GetComponentArray<const HealthComponent>();
            const auto* transforms = updateData.GetComponentArray<const ecs::components::TransformComponent>();
            auto* respawn = updateData.GetSingletonComponent<RespawnComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                const auto& health = healthComps[i];

                if (health.health <= 0)
                {
                    auto* world = Application::Get()->GetWorld();
                    const math::Vec3 position(transforms[i].worldTransform[3]);
                    se::net::util::SimulationUtil::SpawnEffect(session, entity, "/assets/particles/tank_explosion.sass", position,
                                                               math::Vec3(0.f, 0.f, 1.f));
                    respawn->pendingRespawns.emplace_back(net::util::NetworkUtil::GetOwner(session, entity));
                    world->DestroyEntity(entity);
                }
            }
        });
    }
}
