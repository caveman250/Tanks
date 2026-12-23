#pragma once

#include "spark.h"

namespace app::util
{
    using namespace se;

    inline const std::string DamageClip = "Damage";
    constexpr size_t DamageLayer = 1;

    void PlayDamageAnim(const ecs::Id& tank);
}
