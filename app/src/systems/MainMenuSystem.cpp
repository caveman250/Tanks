#include "MainMenuSystem.h"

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
        app->StartNetworkSession(net::NetworkRole::Server, "0.0.0.0", 27015);
    }

    void MainMenuSystem::OnJoinPressed()
    {
        auto* app = Application::Get();
        auto* world = app->GetWorld();
        world->UnloadAllScenes();
        world->LoadScene("/assets/maps/L_Desert.sass");
        app->StartNetworkSession(net::NetworkRole::Client, "katerandjason.com", 27015);
    }
}
