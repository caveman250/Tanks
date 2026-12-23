#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct EnemyTurretComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        bool hasFired = false;

        float fireTimer = 0.f;
        float worldY = 0.f;

        SPARK_MEMBER(Serialized)
        float fireInterval = 100.f;

        SPARK_MEMBER(Serialized)
        float rotateSpeed = 1.f;

        SPARK_MEMBER(Serialized)
        float acceptableFireAngleDegrees = 5.f;
    };
}
