#include "PlayerMovementSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "components/PlayerComponent.h"
#include "engine/ecs/components/TransformComponent.h"

namespace app
{
    ecs::SystemDeclaration PlayerMovementSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>()
            .WithComponent<const PlayerComponent>()
            .WithComponent<ecs::components::TransformComponent>();
    }

    void PlayerMovementSystem::OnSimulate(const ecs::QueryResults& results)
    {
        SPARK_PROFILE_FUNCTION();

        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto* session = updateData.GetSingletonComponent<const se::net::singleton_components::NetworkSessionComponent>();
            const float dt = updateData.GetDeltaTime();
            const auto& entities = updateData.GetEntities();
            const auto* players = updateData.GetComponentArray<const PlayerComponent>();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                if (!se::net::util::NetworkUtil::HasAuthority(session, updateData, entities[i]))
                {
                    continue;
                }

                const auto& player = players[i];
                auto& transform = transforms[i];

                std::vector<float> desiredRotations = {};

                if (player.isMovingUp)
                {
                    transform.pos.x -= player.moveSpeed * dt;
                    desiredRotations.push_back(270.f);
                }

                if (player.isMovingDown)
                {
                    transform.pos.x += player.moveSpeed * dt;
                    desiredRotations.push_back(90.f);
                }

                if (player.isMovingLeft)
                {
                    transform.pos.z += player.moveSpeed * dt;
                    desiredRotations.push_back(0.f);
                }

                if (player.isMovingRight)
                {
                    transform.pos.z -= player.moveSpeed * dt;
                    desiredRotations.push_back(180.f);
                }

                if (desiredRotations.size() > 0)
                {
                    transform.rot.y = std::accumulate(desiredRotations.begin(), desiredRotations.end(), float{}) / desiredRotations.size();

                    if (player.isMovingUp && player.isMovingLeft)
                    {
                        transform.rot.y += 180.f;
                    }
                }
            }
        });
    }
}
