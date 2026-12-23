#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"

namespace app
{
    struct EnemyComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        SPARK_MEMBER(Serialized)
        float moveSpeed = 5.f;

        std::deque<se::math::Vec3> path;
        float repathThresholdSq = 4.f;
        bool isMoving = false;
    };
}
