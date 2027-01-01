#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"
#include "engine/geo/OBB.h"

using namespace se;
namespace app
{
    struct LocalPlayerStatsComponent : se::ecs::Component
    {
        SPARK_SINGLETON_COMPONENT()

        int health = 0;

        float respawnTime = 0.0f;
    };
}
