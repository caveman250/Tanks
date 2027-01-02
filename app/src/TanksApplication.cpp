#include "TanksApplication.h"
#include "generated/Classes.generated.h"
#include "generated/Components.generated.h"
#include "generated/Systems.generated.h"
#include "engine/ecs/Prefab.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "singleton_components/LocalPlayerStatsComponent.h"
#include "singleton_components/RespawnComponent.h"

namespace app
{
    constexpr const char* PlayerPrefab = "/assets/prefabs/player";
    constexpr const char* PlayerPrefabFullPath = "/assets/prefabs/player.sass";

    TanksApplication* TanksApplication::GetTanksApplication()
    {
        return static_cast<TanksApplication*>(Get());
    }

    void TanksApplication::Init()
    {
        Application::Init();
        se::app_InitClassReflection();
        se::app_InitSystems(&m_World);
    }

    void TanksApplication::RegisterAppComponents()
    {
        se::app_RegisterComponents(&m_World);
    }

    void TanksApplication::OnPeerConnected(const se::net::PeerId peer)
    {
        auto* session = m_World.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
        SpawnPlayer(session, peer);
    }

    void TanksApplication::CreateInitialSingletonComponents()
    {
        Application::CreateInitialSingletonComponents();

        m_World.AddSingletonComponent<EnemyWorldStateComponent>();
        m_World.AddSingletonComponent<LocalPlayerStatsComponent>();
        m_World.AddSingletonComponent<RespawnComponent>();
    }

    void TanksApplication::SpawnPlayer(net::singleton_components::NetworkSessionComponent* session, se::net::PeerId peer)
    {
        std::array<se::math::Vec3, 16> positions =
        {
            math::Vec3(2, 0.42f, 0.f),
            math::Vec3(7, 0.42f, 0.f),
            math::Vec3(12, 0.42f, 0.f),
            math::Vec3(17, 0.42f, 0.f),
            math::Vec3(2, 0.42f, 5.f),
            math::Vec3(7, 0.42f, 5.f),
            math::Vec3(12, 0.42f, 5.f),
            math::Vec3(17, 0.42f, 5.f),
            math::Vec3(2, 0.42f, 10.f),
            math::Vec3(7, 0.42f, 10.f),
            math::Vec3(12, 0.42f, 10.f),
            math::Vec3(17, 0.42f, 10.f),
            math::Vec3(2, 0.42f, 15.f),
            math::Vec3(7, 0.42f, 15.f),
            math::Vec3(12, 0.42f, 15.f),
            math::Vec3(17, 0.42f, 15.f),
        };

        const auto prefab = se::asset::AssetManager::Get()->GetAsset<se::ecs::Prefab>(std::format("{}_team{}.sass", PlayerPrefab, peer));
        const auto entity = m_World.InstantiatePrefab(m_World.GetDefaultScene(), prefab, &positions[peer]).GetEntity();
        se::net::util::NetworkUtil::SetOwner(session, m_World, entity, peer);
    }
}
