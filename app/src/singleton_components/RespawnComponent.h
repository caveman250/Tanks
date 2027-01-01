#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"
#include "engine/geo/OBB.h"
#include "engine/net/NetworkTypes.h"

using namespace se;
namespace app
{
    struct PendingRespawn
    {
        SPARK_POD_CLASS()

        SPARK_MEMBER(Replicated)
        net::PeerId peer = net::InvalidPeer;

        SPARK_MEMBER(Replicated)
        float timer = 5.f;
    };

    struct RespawnComponent : se::ecs::Component
    {
        SPARK_SINGLETON_COMPONENT()

        SPARK_MEMBER(Replicated)
        std::vector<PendingRespawn> pendingRespawns;
    };
}
