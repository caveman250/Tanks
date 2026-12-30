#include "TanksApplication.h"
#include "generated/Classes.generated.h"
#include "generated/Systems.generated.h"
#include "engine/ecs/Prefab.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

namespace app
{
    constexpr const char* PlayerPrefab = "/assets/prefabs/player.sass";

    TanksApplication* TanksApplication::GetTemplateApplication()
    {
        return static_cast<TanksApplication*>(Get());
    }

    void TanksApplication::Init()
    {
        Application::Init();
        se::app_InitClassReflection();
        se::app_InitSystems(&m_World);
        StartNetworking();
    }

    void TanksApplication::Shutdown()
    {
        se::net::util::NetworkUtil::Disconnect(m_World.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>());
        Application::Shutdown();
    }

    void TanksApplication::StartNetworking()
    {
#if !SPARK_EDITOR
        const bool host = HasArgument("-host");
        if (!host && !HasArgument("-client"))
        {
            return;
        }

        auto* session = m_World.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
        session->onPeerConnected = [this](const se::net::PeerId peer) { SpawnPlayer(peer); };
        session->onPeerDisconnected = [this, session](const se::net::PeerId peer)
        {
            for (const auto& entity : se::net::util::NetworkUtil::GetEntitiesOwnedBy(session, peer))
            {
                m_World.DestroyEntity(entity);
            }
        };

        se::net::util::NetworkUtil::Connect(session, { .role = host ? se::net::NetworkRole::Server : se::net::NetworkRole::Client });
#endif
    }

    void TanksApplication::SpawnPlayer(const se::net::PeerId peer)
    {
        se::math::Vec3 position(2.35f, 0.42f, 0.f);
        for (const auto& [path, entity] : m_World.GetPrefabInstances())
        {
            if (path == PlayerPrefab)
            {
                position = m_World.GetComponent<se::ecs::components::TransformComponent>(entity)->pos;
                break;
            }
        }
        position.z += 3.f;

        const auto prefab = se::asset::AssetManager::Get()->GetAsset<se::ecs::Prefab>(PlayerPrefab);
        const auto entity = m_World.InstantiatePrefab(m_World.GetDefaultScene(), prefab, &position).GetEntity();
        auto* session = m_World.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();
        se::net::util::NetworkUtil::SetOwner(session, m_World, entity, peer);
    }

    void TanksApplication::CreateInitialSingletonComponents()
    {
        Application::CreateInitialSingletonComponents();

        m_World.AddSingletonComponent<EnemyWorldStateComponent>();
    }
}
