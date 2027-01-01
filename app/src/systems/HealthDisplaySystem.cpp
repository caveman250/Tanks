#include "HealthDisplaySystem.h"

#include "LocalPlayerStatsSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"
#include "components/HealthDisplayComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/ui/components/TextComponent.h"
#include "singleton_components/LocalPlayerStatsComponent.h"

namespace app
{
    ecs::SystemDeclaration HealthDisplaySystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const LocalPlayerStatsComponent>()
               .WithComponent<const HealthDisplayComponent>()
               .WithComponent<ui::components::TextComponent>()
               .WithDependency<LocalPlayerStatsSystem>();
    }

    void HealthDisplaySystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* textComps = updateData.GetComponentArray<ui::components::TextComponent>();
            const auto* stats = updateData.GetSingletonComponent<const LocalPlayerStatsComponent>();
            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& text = textComps[i];
                text.text = std::to_string(stats->health);
                text.textColour.x = std::lerp(0.0f, 1.0f, 1.f - (stats->health / 100.0f));
            }
        });
    }
}
