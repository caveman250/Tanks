#include "LocalPlayerStatsSystem.h"

#include "components/HealthComponent.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"
#include "components/HealthDisplayComponent.h"
#include "components/PlayerComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/ui/components/TextComponent.h"
#include "singleton_components/LocalPlayerStatsComponent.h"

namespace app
{
    ecs::SystemDeclaration LocalPlayerStatsSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<LocalPlayerStatsComponent>()
               .WithSingletonComponent<net::singleton_components::NetworkSessionComponent>()
               .WithComponent<const HealthComponent>()
               .WithComponent<const PlayerComponent>();
    }

    void LocalPlayerStatsSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            const auto* healthComps = updateData.GetComponentArray<const HealthComponent>();
            auto* stats = updateData.GetSingletonComponent<LocalPlayerStatsComponent>();
            auto* session = updateData.GetSingletonComponent<net::singleton_components::NetworkSessionComponent>();
            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& health = healthComps[i];
                if (se::net::util::NetworkUtil::IsLocallyOwned(session, entities[i]))
                {
                    stats->health = health.health;
                    break;
                }
            }
        });
    }
}
