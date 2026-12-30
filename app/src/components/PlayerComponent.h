#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct PlayerComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        SPARK_MEMBER(Serialized)
        float moveSpeed = 5.f;

        SPARK_MEMBER(Replicated, OwnerAuthority)
        bool isMovingUp = false;

        SPARK_MEMBER(Replicated, OwnerAuthority)
        bool isMovingDown = false;

        SPARK_MEMBER(Replicated, OwnerAuthority)
        bool isMovingLeft = false;

        SPARK_MEMBER(Replicated, OwnerAuthority)
        bool isMovingRight = false;
    };
}
