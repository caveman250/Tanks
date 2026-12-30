#pragma once
#include "engine/ecs/Component.h"
#include "engine/math/math.h"
#include "engine/geo/OBB.h"

using namespace se;
namespace app
{
    struct Alert
    {
        math::Vec3 pos = { 0.f, 0.f, 0.f };
        float radius = 0.f;
        float timeRemaining = 1.f;

        bool operator==(const Alert&) const = default;
    };

    struct EnemyMemory
    {
        math::Vec3 lastTargetPos = { 0.f, 0.f, 0.f };
        math::Vec3 lastPlayerPos = { 0.f, 0.f, 0.f };
        math::Vec3 targetPos = { 0.f, 0.f, 0.f };
        bool hasLOS = false;
        math::Vec3 hurtFromDir = { };
    };

    struct PlayerTarget
    {
        math::Vec3 pos = {};
        geo::OBB obb = {};
    };

    struct EnemyWorldStateComponent : se::ecs::Component
    {
        SPARK_SINGLETON_COMPONENT()

        std::vector<PlayerTarget> players = {};
        std::unordered_map<ecs::Id, EnemyMemory> enemyMemory = {};
        std::vector<Alert> alerts = {};
    };
}
