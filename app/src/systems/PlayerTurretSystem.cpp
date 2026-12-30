#include "PlayerTurretSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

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
#include "engine/geo/components/OBBColliderComponent.h"
#include "PlayerTurretAim.h"
#include "components/EnemyComponent.h"
#include "singleton_components/EnemyWorldStateComponent.h"

namespace app
{
    ecs::SystemDeclaration PlayerTurretSystem::GetSystemDeclaration()
    {
        return ecs::SystemDeclaration()
               .WithSingletonComponent<se::net::singleton_components::NetworkSessionComponent>()
               .WithComponent<PlayerTurretComponent>()
               .WithComponent<ecs::components::TransformComponent>()
               .WithSingletonComponent<input::InputComponent>()
               .WithSingletonComponent<const camera::ActiveCameraComponent>();
    }

    static void SpawnBullet(se::net::singleton_components::NetworkSessionComponent* session, const math::Vec3& position, const math::Vec3& forward)
    {
        auto* world = Application::Get()->GetWorld();
        auto newPrefab = world->InstantiatePrefab(world->GetDefaultScene(), asset::AssetManager::Get()->GetAsset<ecs::Prefab>("/assets/prefabs/bullet.sass"), &position, nullptr, nullptr, false);
        std::function func = [session, forward](const ecs::Id&, BulletComponent* bullet, geo::components::OBBColliderComponent* obb)
        {
            bullet->velocity = forward * 10.f;

            obb->onCollisionEnter.Subscribe([session](ecs::Id bullet, ecs::Id other)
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

                se::net::util::NetworkUtil::SpawnParticleSystem(session, *world, "/assets/particles/bullet_impact.sass", transform->pos);
                world->DestroyEntity(bullet);
            });
        };
        newPrefab.ForEachEntity<BulletComponent, geo::components::OBBColliderComponent>(func);
        se::net::util::NetworkUtil::SpawnParticleSystem(session, *world, "/assets/particles/muzzle_smoke.sass", position, forward);
    }

    static void FireRequestedShots(se::net::singleton_components::NetworkSessionComponent* session,
                                   const ecs::components::TransformComponent& transform,
                                   PlayerTurretComponent& turret,
                                   const math::Vec3& worldPos,
                                   const math::Mat4& parentWorldTransform)
    {
        if (turret.spawnedFireCount == turret.fireCount)
        {
            return;
        }
        turret.spawnedFireCount = turret.fireCount;

        const float yaw = math::Radians(transform.rot.y);
        const math::Vec3 forward = math::Normalized(math::Vec3(parentWorldTransform * math::Vec4(std::sin(yaw), 0.f, std::cos(yaw), 0.f)));
        SpawnBullet(session, worldPos + forward * 1.5f, forward);
    }

    static void AimAndFire(const ecs::Id& entity,
                           ecs::components::TransformComponent& transform,
                           PlayerTurretComponent& turret,
                           input::InputComponent* input,
                           const camera::ActiveCameraComponent* camera,
                           const math::Vec3& worldPos,
                           const math::Mat4& parentWorldTransform,
                           const math::IntVec2& viewportSize)
    {
#if SPARK_EDITOR
        if (!editor::util::PosWithinViewport(input->mouseX, input->mouseY))
        {
            return;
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
            return;
        }

        transform.rot.y = aim->yawDegrees;
        turret.aimYaw = aim->yawDegrees;
        input::InputUtil::ProcessMouseEvents(entity, input, [&turret](const input::MouseEvent& mouseEvent)
        {
            if (mouseEvent.button != input::MouseButton::Left || mouseEvent.state != input::KeyState::Down)
            {
                return false;
            }

            ++turret.fireCount;
            return true;
        });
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
            auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();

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

                const bool ownedLocally = se::net::util::NetworkUtil::IsLocallyOwned(session, entity);
                if (!ownedLocally)
                {
                    transform.rot.y = turrets[i].aimYaw;
                }
                else if (viewportSize.x > 0 && viewportSize.y > 0)
                {
                    AimAndFire(entity, transform, turrets[i], input, camera, worldPos, parentWorldTransform, viewportSize);
                }

                if (se::net::util::NetworkUtil::HasAuthority(session))
                {
                    FireRequestedShots(session, transform, turrets[i], worldPos, parentWorldTransform);
                }
            }
        });
    }
}
