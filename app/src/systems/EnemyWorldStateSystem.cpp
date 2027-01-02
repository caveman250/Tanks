#include "EnemyWorldStateSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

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
               .WithSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<const PlayerComponent>()
               .WithComponent<const geo::components::OBBColliderComponent>()
               .WithSingletonComponent<EnemyWorldStateComponent>()
               .WithSingletonComponent<const geo::singleton_components::CollisionComponent>()
               .WithDependency<PlayerMovementSystem>();
    }

    void EnemyWorldStateSystem::OnFixedUpdate(const ecs::QueryResults& results)
    {
        if (!se::net::util::NetworkUtil::HasAuthority(results.updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()))
        {
            return;
        }

        auto* worldState = results.updateData.GetSingletonComponent<EnemyWorldStateComponent>();

        worldState->players.clear();

        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* worldState = updateData.GetSingletonComponent<EnemyWorldStateComponent>();
            const auto* collision = updateData.GetSingletonComponent<const geo::singleton_components::CollisionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto record = collision->colliders.find(entities[i]);
                if (record == collision->colliders.end()) continue;

                worldState->players.push_back({ math::Vec3(record->second.worldTransform[3]), record->second.obb });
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
