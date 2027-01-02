#include "RespawnSystem.h"

#include "TanksApplication.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"
#include "singleton_components/RespawnComponent.h"
#include "singleton_components/LocalPlayerStatsComponent.h"

namespace app
{
    ecs::SystemDeclaration RespawnSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<se::net::singleton_components::NetworkSessionComponent>()
               .WithSingletonComponent<RespawnComponent>()
               .WithSingletonComponent<LocalPlayerStatsComponent>();
    }

    void RespawnSystem::OnFixedUpdate(const ecs::QueryResults& results)
    {
        auto* session = results.updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
        auto* respawn = results.updateData.GetSingletonComponent<RespawnComponent>();
        auto* localStats = results.updateData.GetSingletonComponent<LocalPlayerStatsComponent>();
        const auto dt = Application::Get()->GetDeltaTime();
        const bool hasAuthority = se::net::util::NetworkUtil::HasAuthority(session);

        localStats->respawnTime = 0.f;
        for (auto& pendingRespawn : respawn->pendingRespawns)
        {
            if (hasAuthority)
            {
                pendingRespawn.timer -= dt;
            }

            if (pendingRespawn.peer == session->localPeer)
            {
                localStats->respawnTime = pendingRespawn.timer;
            }

            if (hasAuthority && pendingRespawn.timer <= 0.0f)
            {
                TanksApplication::GetTanksApplication()->SpawnPlayer(session, pendingRespawn.peer);
            }
        }

        if (se::net::util::NetworkUtil::HasAuthority(session))
        {
            std::erase_if(respawn->pendingRespawns, [](const PendingRespawn& pendingRespawn) { return pendingRespawn.timer <= 0.0f; });
        }
    }
}
