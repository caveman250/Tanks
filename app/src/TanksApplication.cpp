#include "TanksApplication.h"
#include "generated/Classes.generated.h"
#include "generated/Systems.generated.h"
#include "engine/ecs/Prefab.h"
#include "singleton_components/EnemyWorldStateComponent.h"

namespace app
{
    TanksApplication* TanksApplication::GetTemplateApplication()
    {
        return static_cast<TanksApplication*>(Get());
    }

    void TanksApplication::Init()
    {
        Application::Init();
        se::app_InitClassReflection();
        se::app_InitSystems(&m_World);

#if !SPARK_EDITOR
        m_World.LoadScene("/assets/maps/L_Simple.sass");
#endif
    }

    void TanksApplication::CreateInitialSingletonComponents()
    {
        Application::CreateInitialSingletonComponents();

        m_World.AddSingletonComponent<EnemyWorldStateComponent>();
    }
}
