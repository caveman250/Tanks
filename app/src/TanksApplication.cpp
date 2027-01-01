#include "TanksApplication.h"
#include "generated/Classes.generated.h"
#include "generated/Systems.generated.h"
#include "engine/ecs/Prefab.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "singleton_components/LocalPlayerStatsComponent.h"

namespace app
{
    constexpr const char* PlayerPrefab = "/assets/prefabs/player";
    constexpr const char* PlayerPrefabFullPath = "/assets/prefabs/player.sass";

    TanksApplication* TanksApplication::GetTemplateApplication()
    {
        return static_cast<TanksApplication*>(Get());
    }

    void TanksApplication::Init()
    {
        Application::Init();
        se::app_InitClassReflection();
        se::app_InitSystems(&m_World);
    }

    void TanksApplication::OnPeerConnected(const se::net::PeerId peer)
    {
        static int team = 1;
        se::math::Vec3 position(2.35f, 0.42f, 0.f);
        for (const auto& [path, entity] : m_World.GetPrefabInstances())
        {
            if (path == PlayerPrefabFullPath)
            {
                position = m_World.GetComponent<se::ecs::components::TransformComponent>(entity)->pos;
                break;
            }
        }
        position.z += 5.f * static_cast<float>(peer);

        const auto prefab = se::asset::AssetManager::Get()->GetAsset<se::ecs::Prefab>(std::format("{}_team{}.sass", PlayerPrefab, team++));
        const auto entity = m_World.InstantiatePrefab(m_World.GetDefaultScene(), prefab, &position).GetEntity();
        auto* session = m_World.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
        se::net::util::NetworkUtil::SetOwner(session, m_World, entity, peer);
    }

    void TanksApplication::CreateInitialSingletonComponents()
    {
        Application::CreateInitialSingletonComponents();

        m_World.AddSingletonComponent<EnemyWorldStateComponent>();
        m_World.AddSingletonComponent<LocalPlayerStatsComponent>();
    }
}
