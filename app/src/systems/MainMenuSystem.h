#pragma once

#include "editor/util/ViewportUtil.h"
#include "engine/ecs/System.h"
namespace app
{
    using namespace se;
    class MainMenuSystem : public ecs::AppSystem
    {
        SPARK_SYSTEM()

        static ecs::SystemDeclaration GetSystemDeclaration();

        SPARK_FUNCTION()
        void OnHostPressed();

        SPARK_FUNCTION()
        void OnJoinPressed();
    };
}
