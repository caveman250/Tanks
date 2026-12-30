#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"

namespace app
{
    struct HealthComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        SPARK_MEMBER(Serialized, Replicated)
        float health = 100;

        float animatedHealth = 100;
        float predictedDamage = 0;
        float predictedDamageAge = 0;
    };
}
