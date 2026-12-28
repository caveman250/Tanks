#include "PlayerTurretSystem.h"

#include "util/TankAnimationUtil.h"

#include "engine/Application.h"
#include "components/PlayerTurretComponent.h"
#include "components/BulletComponent.h"
#include "components/HealthComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"
#include "engine/particles/util/ParticleUtil.h"
#include "engine/geo/components/OBBColliderComponent.h"
#include "PlayerTurretAim.h"
#include "components/EnemyComponent.h"
#include "singleton_components/EnemyWorldStateComponent.h"

namespace app
{
    ecs::SystemDeclaration PlayerTurretSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithComponent<PlayerTurretComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithSingletonComponent<input::InputComponent>()
               .WithSingletonComponent<const camera::ActiveCameraComponent>();
    }

    void PlayerTurretSystem::OnUpdate(const ecs::QueryResults& results)
    {
        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            auto* turrets = updateData.GetComponentArray<PlayerTurretComponent>();
            auto* input = updateData.GetSingletonComponent<input::InputComponent>();
            const auto* camera = updateData.GetSingletonComponent<const camera::ActiveCameraComponent>();
            const auto viewportSize = Application::Get()->GetGameViewportSize();

            if (viewportSize.x <= 0 || viewportSize.y <= 0)
            {
                return;
            }

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                auto& transform = transforms[i];
                const math::Mat4 parentWorldTransform = transform.parent
                    ? transform.parent->worldTransform
                    : math::Mat4(1.f);

                if (transform.parent && transform.parent->worldTransform[3].x == std::numeric_limits<float>::max())
                {
                    continue;
                }

                const math::Vec4 worldPosition = parentWorldTransform * math::Vec4(transform.pos, 1.f);
                if (!std::isfinite(worldPosition.x) || !std::isfinite(worldPosition.y) ||
                    !std::isfinite(worldPosition.z) || !std::isfinite(worldPosition.w) ||
                    std::abs(worldPosition.w) < 1e-6f)
                {
                    continue;
                }

                const math::Vec3 worldPos(worldPosition.x / worldPosition.w,
                                          worldPosition.y / worldPosition.w,
                                          worldPosition.z / worldPosition.w);
                if (!std::isfinite(worldPos.x) || !std::isfinite(worldPos.y) || !std::isfinite(worldPos.z))
                {
                    continue;
                }

#if SPARK_EDITOR
                if (!editor::util::PosWithinViewport(input->mouseX, input->mouseY))
                {
                    continue;
                }
                const math::Vec2 mousePos(editor::util::ScreenSpaceToGameViewportSpace(input->mouseX, input->mouseY));
#else
                const math::Vec2 mousePos(static_cast<float>(input->mouseX), static_cast<float>(input->mouseY));
#endif
                const math::Vec3 rayDirection = math::util::ScreenRay(
                    mousePos,
                    camera->pos,
                    camera->view,
                    camera->proj,
                    math::Vec4(0.f, 0.f, static_cast<float>(viewportSize.x), static_cast<float>(viewportSize.y)));
                const auto aim = util::CalculatePlayerTurretAim(geo::Ray{ camera->pos, rayDirection }, worldPos, parentWorldTransform);
                if (!aim)
                {
                    continue;
                }

                transform.rot.y = aim->yawDegrees;
                const math::Vec3 bulletPos = worldPos + aim->worldForward * 1.5f;
                input::InputUtil::ProcessMouseEvents(entity, input, [turret = &turrets[i], bulletPos, forward = aim->worldForward](const input::MouseEvent& mouseEvent)
                {
                    if (mouseEvent.button != input::MouseButton::Left || mouseEvent.state != input::KeyState::Down)
                    {
                        return false;
                    }

                    turret->hasFired = true;

                    auto* world = Application::Get()->GetWorld();
                    auto newPrefab = world->InstantiatePrefab(world->GetDefaultScene(), asset::AssetManager::Get()->GetAsset<ecs::Prefab>("/assets/prefabs/bullet.sass"), &bulletPos, nullptr, nullptr, false);
                    std::function func = [forward](const ecs::Id&, BulletComponent* bullet, geo::components::OBBColliderComponent* obb)
                    {
                        bullet->velocity = forward * 10.f;

                        obb->onCollisionEnter.Subscribe([](ecs::Id bullet, ecs::Id other)
                        {
                            auto* world = Application::Get()->GetWorld();
                            auto* transform = world->GetComponent<ecs::components::TransformComponent>(bullet);
                            if (world->HasComponent<HealthComponent>(other))
                            {
                                auto* health = world->GetComponent<HealthComponent>(other);
                                health->health -= 20;
                                util::PlayDamageAnim(other);
                            }

                            if (world->HasComponent<EnemyComponent>(other))
                            {
                                auto* worldState = world->GetSingletonComponent<EnemyWorldStateComponent>();
                                auto& memory = worldState->enemyMemory[other];
                                memory.hurtFromDir = -transform->worldTransform[2];
                                worldState->alerts.emplace_back(Alert(transform->pos -  memory.hurtFromDir * 10, 20.f, 1.f));
                            }

                            particles::util::SpawnParticleSystem(world->GetDefaultScene(), "/assets/particles/bullet_impact.sass", transform->pos);
                            world->DestroyEntity(bullet);
                        });
                    };
                    newPrefab.ForEachEntity<BulletComponent, geo::components::OBBColliderComponent>(func);
                    particles::util::SpawnParticleSystem(world->GetDefaultScene(), "/assets/particles/muzzle_smoke.sass", bulletPos, forward);
                    return true;
                });
            }
        });
    }
}
