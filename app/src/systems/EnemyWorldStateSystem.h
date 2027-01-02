#pragma once

#include "editor/util/ViewportUtil.h"
#include "engine/ecs/System.h"
namespace app
{
    using namespace se;
    class EnemyWorldStateSystem : public ecs::AppSystem
    {
        SPARK_SYSTEM()

        static ecs::SystemDeclaration GetSystemDeclaration();
        void OnFixedUpdate(const ecs::QueryResults& results) override;
    };
}
