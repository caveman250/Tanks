#pragma once
#include "engine/ecs/Component.h"

namespace app
{
    struct PlayerTurretComponent : se::ecs::Component
    {
        SPARK_COMPONENT()

        SPARK_MEMBER(Replicated, OwnerAuthority)
        float aimYaw = 0.f;

        SPARK_MEMBER(Replicated, OwnerAuthority)
        uint32_t fireCount = 0;

        SPARK_MEMBER(Serialized)
        float fireRate = 0.5f;

        SPARK_MEMBER(Serialized)
        asset::AssetReference<ecs::Prefab> bulletPrefab = {};

        float fireCooldown = 0.f;
        uint32_t spawnedFireCount = 0;
        uint32_t animatedFireCount = 0;
    };
}
