#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"

using namespace se;
namespace app
{
    struct EnemyWorldStateComponent : se::ecs::Component
    {
        SPARK_SINGLETON_COMPONENT()

        math::Vec3 playerPos = {};
    };
}
