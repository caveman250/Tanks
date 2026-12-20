#pragma once

#include "engine/geo/Ray.h"
#include "engine/math/math.h"

namespace app::util
{
    namespace math = se::math;
    namespace geo = se::geo;

    struct PlayerTurretAim
    {
        float yawDegrees = 0.f;
        math::Vec3 worldForward = {};
    };

    inline bool IsFinite(const math::Vec3& vec)
    {
        return std::isfinite(vec.x) && std::isfinite(vec.y) && std::isfinite(vec.z);
    }

    inline std::optional<PlayerTurretAim> CalculatePlayerTurretAim(const geo::Ray& ray,
                                                                    const math::Vec3& turretWorldPosition,
                                                                    const math::Mat4& parentWorldTransform)
    {
        if (!IsFinite(ray.origin) || !IsFinite(ray.direction) || !IsFinite(turretWorldPosition) ||
            math::MagnitudeSquared(ray.direction) < 1e-12f || std::abs(ray.direction.y) < 1e-6f)
        {
            return std::nullopt;
        }

        const float distance = (turretWorldPosition.y - ray.origin.y) / ray.direction.y;
        if (!std::isfinite(distance) || distance < 0.f)
        {
            return std::nullopt;
        }

        const math::Vec3 targetWorldPosition = ray.origin + ray.direction * distance;
        const math::Vec3 worldDirection = targetWorldPosition - turretWorldPosition;
        if (!IsFinite(worldDirection))
        {
            return std::nullopt;
        }

        const math::Vec3 x(parentWorldTransform[0]);
        const math::Vec3 y(parentWorldTransform[1]);
        const math::Vec3 z(parentWorldTransform[2]);
        const math::Vec3 yz = math::Cross(y, z);
        const math::Vec3 zx = math::Cross(z, x);
        const math::Vec3 xy = math::Cross(x, y);
        const float determinant = math::Dot(x, yz);
        if (!std::isfinite(determinant) || std::abs(determinant) < 1e-8f)
        {
            return std::nullopt;
        }

        const math::Vec3 localDirection(
            math::Dot(worldDirection, yz) / determinant,
            math::Dot(worldDirection, zx) / determinant,
            math::Dot(worldDirection, xy) / determinant);
        if (!IsFinite(localDirection) || localDirection.x * localDirection.x + localDirection.z * localDirection.z < 1e-12f)
        {
            return std::nullopt;
        }

        const float yawRadians = std::atan2(localDirection.x, localDirection.z);
        const float yawDegrees = math::Degrees(yawRadians);
        const math::Vec3 localForward(std::sin(yawRadians), 0.f, std::cos(yawRadians));
        const math::Vec3 worldForward = parentWorldTransform * math::Vec4(localForward, 0.f);
        const float forwardLengthSquared = math::MagnitudeSquared(worldForward);
        if (!IsFinite(worldForward) || !std::isfinite(forwardLengthSquared) || forwardLengthSquared < 1e-12f)
        {
            return std::nullopt;
        }

        return PlayerTurretAim{ yawDegrees, math::Normalized(worldForward) };
    }
}