

#include <iostream>
#include <platform/PlatformRunLoop.h>

#include "TanksApplication.h"
#include "engine/Application.h"

int main(int, char*[])
{
    se::Application::CreateInstance<app::TanksApplication>();
    auto runLoop = se::PlatformRunLoop::CreatePlatformRunloop();
    runLoop->Run();
    runLoop->Shutdown();
}
