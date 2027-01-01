#include "RespawnTimerDisplaySystem.h"

#include "LocalPlayerStatsSystem.h"
#include "RespawnSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"
#include "components/HealthDisplayComponent.h"
#include "components/RespawnTimerDisplayComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/ui/components/TextComponent.h"
#include "singleton_components/LocalPlayerStatsComponent.h"

namespace app
{
    ecs::SystemDeclaration RespawnTimerDisplaySystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const LocalPlayerStatsComponent>()
               .WithComponent<const RespawnTimerDisplayComponent>()
               .WithComponent<ui::components::TextComponent>()
               .WithComponent<ui::components::WidgetComponent>()
               .WithDependency<RespawnSystem>();
    }

    void RespawnTimerDisplaySystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* textComps = updateData.GetComponentArray<ui::components::TextComponent>();
            auto* widgetComps = updateData.GetComponentArray<ui::components::WidgetComponent>();
            const auto* stats = updateData.GetSingletonComponent<const LocalPlayerStatsComponent>();
            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& text = textComps[i];
                auto& widget = widgetComps[i];
                if (stats->respawnTime > 0.f)
                {
                    widget.visibility = ui::Visibility::Visible;
                    text.text = std::format("Respawn: {:.1f}", stats->respawnTime);
                }
                else if (widget.visibility == ui::Visibility::Visible)
                {
                    widget.visibility = ui::Visibility::Hidden;
                }

            }
        });
    }
}
