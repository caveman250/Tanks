#include "EnemyWorldStateSystem.h"

#include "PlayerMovementSystem.h"
#include "components/PlayerTurretComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"
#include "engine/ui/Rect.h"
#include "components/BulletComponent.h"
#include "components/EnemyTurretComponent.h"
#include "components/HealthComponent.h"
#include "components/PlayerComponent.h"
#include "engine/ecs/Signal.h"
#include "engine/geo/components/OBBColliderComponent.h"
#include "engine/geo/singleton_components/CollisionComponent.h"
#include "platform/IWindow.h"
#include "singleton_components/EnemyWorldStateComponent.h"

namespace app
{
    ecs::SystemDeclaration EnemyWorldStateSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithComponent<const PlayerComponent>()
               .WithComponent<const geo::components::OBBColliderComponent>()
               .WithSingletonComponent<EnemyWorldStateComponent>()
               .WithSingletonComponent<const geo::singleton_components::CollisionComponent>()
               .WithDependency<PlayerMovementSystem>();
    }

    void EnemyWorldStateSystem::OnUpdate(const ecs::QueryResults& results)
    {
        auto* worldState = results.updateData.GetSingletonComponent<EnemyWorldStateComponent>();

        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* worldState = updateData.GetSingletonComponent<EnemyWorldStateComponent>();
            const auto* collision = updateData.GetSingletonComponent<const geo::singleton_components::CollisionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto record = collision->colliders.find(entities[i]);
                if (record == collision->colliders.end()) continue;

                if (worldState->playerId == ecs::InvalidEntity)
                {
                    worldState->playerId = entities[i];
                }
                worldState->playerPos = math::Vec3(record->second.worldTransform[3]);
                worldState->playerOBB = record->second.obb;
            }
        });

        for (auto& alert : worldState->alerts | std::views::reverse)
        {
            alert.timeRemaining -= Application::Get()->GetDeltaTime();
            if (alert.timeRemaining < 0.f)
            {
                std::erase(worldState->alerts, alert);
            }
        }
    }
}
