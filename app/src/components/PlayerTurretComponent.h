#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct PlayerTurretComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        bool hasFired = false;
    };
}
