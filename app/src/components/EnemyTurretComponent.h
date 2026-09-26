#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct EnemyTurretComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        float fireTimer = 0.f;

        SPARK_MEMBER(Serialized)
        float fireInterval = 1.f;
    };
}
