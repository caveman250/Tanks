#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct EnemyComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        SPARK_MEMBER(Serialized)
        float moveSpeed = 5.f;

        std::deque<math::Vec3> path;
        float repathThresholdSq = 4.f;
    };
}
