#include "TankAnimationUtil.h"

#include "engine/Application.h"
#include "engine/animation/util/AnimatorUtil.h"
#include "engine/ecs/components/AnimatorComponent.h"
#include "engine/ecs/components/ParentComponent.h"

namespace app::util
{
    void PlayDamageAnim(const ecs::Id& tank)
    {
        auto* world = Application::Get()->GetWorld();
        std::vector<ecs::Id> parts = { tank };
        if (world->HasComponent<ecs::components::ParentComponent>(tank))
        {
            parts.append_range(world->GetChildren(tank));
        }

        for (const auto& part : parts)
        {
            if (world->HasComponent<ecs::components::AnimatorComponent>(part))
            {
                auto* animator = world->GetComponent<ecs::components::AnimatorComponent>(part);
                se::animation::util::Play(*animator, DamageLayer, DamageClip, false, se::animation::AnimationBlendMode::Additive);
            }
        }
    }
}
