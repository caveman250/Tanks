#pragma once

#include "engine/Application.h"
#include "engine/net/NetworkTypes.h"

namespace se::net::singleton_components
{
    struct NetworkSessionComponent;
}

namespace se::render
{
    class VertexBuffer;
    class Material;
}

namespace app
{
    struct Node;
    struct OtherComp;

    class TanksApplication : public se::Application
    {
    public:
        static TanksApplication* GetTanksApplication();

        void Init() override;
        void RegisterAppComponents() override;

        void CreateInitialSingletonComponents() override;

        void SpawnPlayer(se::net::singleton_components::NetworkSessionComponent* session, se::net::PeerId peer);

    protected:
        void OnPeerConnected(se::net::PeerId peer) override;
    };
}
