#include "BulletSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

#include "engine/Application.h"
#include "components/BulletComponent.h"
#include "components/PlayerTurretComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"

namespace app
{
    ecs::SystemDeclaration BulletSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<const BulletComponent>()
               .WithComponent<ecs::components::TransformComponent>();
    }

    void BulletSystem::OnFixedUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            const auto* bullets = updateData.GetComponentArray<const BulletComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            const float dt = updateData.GetDeltaTime();
            const auto* session = updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& transform = transforms[i];
                const auto& bullet = bullets[i];

                if (se::net::util::NetworkUtil::HasAuthority(session, updateData, entities[i]))
                {
                    transform.pos += bullet.velocity * dt;
                }
            }
        });
    }
}
