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

    void BulletSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            if (!se::net::util::NetworkUtil::HasAuthority(updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()))
            {
                return;
            }

            const auto& entities = updateData.GetEntities();
            const auto* bullets = updateData.GetComponentArray<const BulletComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            float dt = Application::Get()->GetDeltaTime();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& transform = transforms[i];
                const auto& bullet = bullets[i];

                transform.pos += bullet.velocity * dt;
            }
        });
    }
}
