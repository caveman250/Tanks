

#include <iostream>
#include <platform/PlatformRunLoop.h>

#include "TanksApplication.h"
#include "engine/Application.h"

int main(int argc, char* argv[])
{
    se::Application::CreateInstance<app::TanksApplication>();
    se::Application::Get()->SetArguments(argc, argv);
    auto runLoop = se::PlatformRunLoop::CreatePlatformRunloop();
    runLoop->Run();
    runLoop->Shutdown();
}
