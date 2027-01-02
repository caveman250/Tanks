#pragma once
#include "engine/ecs/System.h"

namespace app
{
    using namespace se;
    class PlayerCameraSystem : public ecs::AppSystem
    {
        SPARK_SYSTEM()

        static ecs::SystemDeclaration GetSystemDeclaration();

        void OnLateUpdate(const ecs::QueryResults&) override;
    };
}
