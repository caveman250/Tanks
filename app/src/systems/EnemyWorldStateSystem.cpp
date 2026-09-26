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
#include "engine/geo/components/AABBColliderComponent.h"
#include "engine/geo/singleton_components/CollisionComponent.h"
#include "engine/geo/util/CollisionUtil.h"
#include "platform/IWindow.h"
#include "singleton_components/EnemyWorldStateComponent.h"

namespace app
{
    ecs::SystemDeclaration EnemyWorldStateSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithComponent<const PlayerComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithSingletonComponent<EnemyWorldStateComponent>()
               .WithDependency<PlayerMovementSystem>();
    }

    void EnemyWorldStateSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            auto* worldState = updateData.GetSingletonComponent<EnemyWorldStateComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& transform = transforms[i];

                worldState->playerPos = transform.pos;
            }
        });
    }
}
