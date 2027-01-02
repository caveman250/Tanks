#include "PlayerTurretSystem.h"
#include "engine/net/singleton_components/NetworkSessionComponent.h"
#include "engine/net/util/NetworkUtil.h"

#include "engine/Application.h"
#include "components/PlayerTurretComponent.h"
#include "engine/ecs/components/TransformComponent.h"
#include "engine/input/InputComponent.h"
#include "engine/camera/ActiveCameraComponent.h"
#include "engine/math/util/ViewportUtil.h"
#include "engine/input/InputUtil.h"
#include "PlayerTurretAim.h"

#include "util/TankAnimationUtil.h"
#include "components/BulletComponent.h"
#include "components/EnemyComponent.h"
#include "components/HealthComponent.h"
#include "singleton_components/EnemyWorldStateComponent.h"
#include "engine/ecs/util/TransformUtil.h"
#include "engine/geo/components/OBBColliderComponent.h"
#include "engine/net/util/SimulationUtil.h"
#include "engine/particles/util/ParticleUtil.h"
#include "engine/physics/util/PhysicsUtil.h"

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

    constexpr float BulletDamage = 20.f;
    constexpr float BulletKnockback = 4.f;

    static void OnBulletHit(const ecs::Id& bullet, const ecs::Id& other)
    {
        auto* world = Application::Get()->GetWorld();
        // Signals run at the end of the frame, by which time the bullet may be gone.
        if (!world->IsAlive(bullet))
        {
            return;
        }

        auto* session = world->GetSingletonComponent<net::singleton_components::NetworkSessionComponent>();
        auto* transform = world->GetComponent<ecs::components::TransformComponent>(bullet);
        if (!net::util::SimulationUtil::SpawnEffect(session, bullet, "/assets/particles/bullet_impact.sass", transform->pos,
                                                    math::Vec3(0.f, 0.f, 1.f)))
        {
            world->DestroyEntity(bullet);
            return;
        }

        const bool authority = net::util::NetworkUtil::HasAuthority(session);
        if (world->HasComponent<HealthComponent>(other))
        {
            auto* health = world->GetComponent<HealthComponent>(other);
            util::PlayDamageAnim(other);
            if (authority)
            {
                health->health -= BulletDamage;
            }
            else
            {
                health->predictedDamage += BulletDamage;
                health->predictedDamageAge = 0.f;
                if (health->health - health->predictedDamage <= 0)
                {
                    const math::Vec3 position(world->GetComponent<ecs::components::TransformComponent>(other)->worldTransform[3]);
                    net::util::SimulationUtil::SpawnEffect(session, other, "/assets/particles/tank_explosion.sass", position,
                                                           math::Vec3(0.f, 0.f, 1.f));
                }
            }
        }

        const auto& velocity = world->GetComponent<BulletComponent>(bullet)->velocity;
        physics::util::ApplyImpulse(*world, other, velocity * BulletKnockback, transform->pos);

        if (authority && world->HasComponent<EnemyComponent>(other))
        {
            auto* worldState = world->GetSingletonComponent<EnemyWorldStateComponent>();
            auto& memory = worldState->enemyMemory[other];
            memory.hurtFromDir = -transform->worldTransform[2];
            worldState->alerts.emplace_back(Alert(transform->pos -  memory.hurtFromDir * 10, 20.f, 1.f));
        }

        world->DestroyEntity(bullet);
    }

    static void FireShot(se::net::singleton_components::NetworkSessionComponent* session,
                         const ecs::SystemUpdateData& updateData,
                         const ecs::components::TransformComponent& transform,
                         const math::Mat4& parentWorldTransform,
                         const asset::AssetReference<ecs::Prefab>& bulletPrefab)
    {
        const float yaw = math::Radians(transform.rot.y);
        const math::Vec3 forward = math::Normalized(math::Vec3(parentWorldTransform * math::Vec4(std::sin(yaw), 0.f, std::cos(yaw), 0.f)));
        const math::Vec3 position = ecs::util::BuildWorldPosition(transform, parentWorldTransform) + forward * 1.5f;

        auto bullet = se::net::util::SimulationUtil::SpawnPredicted(session, updateData, bulletPrefab, position);
        if (!bullet)
        {
            return;
        }

        const std::function<void(const ecs::Id&, BulletComponent*, geo::components::OBBColliderComponent*)> launch =
            [forward](const ecs::Id&, BulletComponent* component, geo::components::OBBColliderComponent* obb)
            {
                component->velocity = forward * 25.f;
                obb->onCollisionEnter.Subscribe(OnBulletHit);
            };
        bullet->ForEachEntity(launch);

        se::net::util::SimulationUtil::SpawnPredicted(session, updateData, [&position, &forward]
        {
            auto* world = Application::Get()->GetWorld();
            return particles::util::SpawnParticleSystem(world->GetDefaultScene(), "/assets/particles/muzzle_smoke.sass", position, forward, true);
        });
    }

    static void AimAndFire(const ecs::Id& entity,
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

        turret.aimYaw = aim->yawDegrees;

        if (turret.fireCooldown <= 0.f)
        {
            input::InputUtil::ProcessMouseEvents(entity, input, [&turret](const input::MouseEvent& mouseEvent)
            {
                if (mouseEvent.button != input::MouseButton::Left || mouseEvent.state != input::KeyState::Down)
                {
                    return false;
                }

                ++turret.fireCount;
                turret.fireCooldown = turret.fireRate;
                return true;
            });
        }
        else
        {
            turret.fireCooldown -= Application::Get()->GetDeltaTime();
        }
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
            const auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                const auto& entity = entities[i];
                const auto& transform = transforms[i];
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

                if (viewportSize.x > 0 && viewportSize.y > 0 && se::net::util::NetworkUtil::IsLocallyOwned(session, entity))
                {
                    AimAndFire(entity, turrets[i], input, camera, worldPos, parentWorldTransform, viewportSize);
                }
            }
        });
    }

    void PlayerTurretSystem::OnLateUpdate(const ecs::QueryResults& results)
    {
        SPARK_PROFILE_FUNCTION();

        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            const auto* turrets = updateData.GetComponentArray<PlayerTurretComponent>();
            const auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                if (se::net::util::NetworkUtil::IsLocallyOwned(session, entities[i]))
                {
                    transforms[i].rot.y = turrets[i].aimYaw;
                }
            }
        });
    }

    void PlayerTurretSystem::OnSimulate(const ecs::QueryResults& results)
    {
        SPARK_PROFILE_FUNCTION();

        ecs::ForEachArcheType(results, ecs::UpdateMode::SingleThreaded, false, [](const ecs::SystemUpdateData& updateData)
        {
            const auto& entities = updateData.GetEntities();
            auto* transforms = updateData.GetComponentArray<ecs::components::TransformComponent>();
            auto* turrets = updateData.GetComponentArray<PlayerTurretComponent>();
            auto* session = updateData.GetSingletonComponent<se::net::singleton_components::NetworkSessionComponent>();

            for (size_t i = 0; i < entities.size(); ++i)
            {
                auto& transform = transforms[i];
                auto& turret = turrets[i];
                if (!se::net::util::NetworkUtil::HasAuthority(session, updateData, entities[i]))
                {
                    continue;
                }

                transform.rot.y = turret.aimYaw;
                const bool parentReady = !transform.parent || transform.parent->worldTransform[3].x != std::numeric_limits<float>::max();
                if (!updateData.IsReplay() && parentReady && turret.spawnedFireCount != turret.fireCount)
                {
                    turret.spawnedFireCount = turret.fireCount;
                    FireShot(session, updateData, transform, transform.parent ? transform.parent->worldTransform : math::Mat4(1.f), turret.bulletPrefab);
                }
            }
        });
    }
}
