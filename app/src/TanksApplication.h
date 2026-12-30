#pragma once

#include "engine/Application.h"
#include "engine/net/NetworkTypes.h"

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
        static TanksApplication* GetTemplateApplication();

        void Init() override;

        void CreateInitialSingletonComponents() override;

    protected:
        void OnPeerConnected(se::net::PeerId peer) override;
    };
}
