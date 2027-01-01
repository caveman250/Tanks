#include "MainMenuSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"
#include "engine/net/util/SimulationUtil.h"

#include "components/BulletComponent.h"
#include "components/HealthComponent.h"
#include "components/PlayerTurretComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"
#include "singleton_components/RespawnComponent.h"

namespace app
{
    ecs::SystemDeclaration MainMenuSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration();
    }

    void MainMenuSystem::OnHostPressed()
    {
        auto* app = Application::Get();
        auto* world = app->GetWorld();
        world->UnloadAllScenes();
        world->LoadScene("/assets/maps/L_Desert.sass");
        app->StartNetworkSession(net::NetworkRole::Server, "127.0.0.1", 27015);
    }

    void MainMenuSystem::OnJoinPressed()
    {
        auto* app = Application::Get();
        auto* world = app->GetWorld();
        world->UnloadAllScenes();
        world->LoadScene("/assets/maps/L_Desert.sass");
        app->StartNetworkSession(net::NetworkRole::Client, "127.0.0.1", 27015);
    }
}
