#include "physics.h"
#include <algorithm>
#include <cmath>

BallPhysics::BallPhysics() {
  pos = Vec3(0, 5.0f, 0); // Start high
  vel = Vec3(0, 0, 0);
  radius = 1.0f;
  gravity = -12.0f;
  restitution = 0.70f;
  friction = 0.985f;
}

void BallPhysics::update(float dt, const Vec3 &forceInput,
                         const std::vector<Platform> &platforms,
                         bool &isOnGround) {
  // Apply horizontal user input forces
  vel.x += forceInput.x * dt;
  vel.z += forceInput.z * dt;

  // Apply gravity
  vel.y += gravity * dt;

  // Update position
  pos += vel * dt;

  // Collision with floor (y = 0)
  float floorY = radius;
  if (pos.y < floorY) {
    pos.y = floorY;
    vel.y = -vel.y * restitution;

    // Stop tiny bounces
    if (std::abs(vel.y) < 0.25f)
      vel.y = 0;

    // Apply friction/drag on collision with floor
    vel.x *= friction;
    vel.z *= friction;

    isOnGround = true;
  }

  // Platform collision detection and resolution
  for (const auto &plat : platforms) {
    Vec3 closestPoint;
    closestPoint.x = std::max(plat.pos.x - plat.size.x,
                              std::min(pos.x, plat.pos.x + plat.size.x));
    closestPoint.y = std::max(plat.pos.y - plat.size.y,
                              std::min(pos.y, plat.pos.y + plat.size.y));
    closestPoint.z = std::max(plat.pos.z - plat.size.z,
                              std::min(pos.z, plat.pos.z + plat.size.z));

    Vec3 diff = pos - closestPoint;
    float dist = diff.length();
    if (dist < radius) {
      Vec3 normal;
      if (dist > 0.0001f) {
        normal = diff / dist;
      } else {
        normal = Vec3(0, 1, 0);
        dist = 0;
      }

      // Push ball out of platform
      pos = closestPoint + normal * radius;

      // Velocity reflection
      float velNormal = vel.dot(normal);
      if (velNormal < 0) {
        vel = vel - normal * velNormal * (1.0f + restitution);

        // If landing on top of the platform
        if (normal.y > 0.7f) {
          vel.x *= friction;
          vel.z *= friction;
          isOnGround = true;
        }
      }
    }
  }

  // Keep inside bounds of the grid
  float boundary = 19.5f;
  if (pos.x > boundary) {
    pos.x = boundary;
    vel.x = -vel.x * restitution;
  }
  if (pos.x < -boundary) {
    pos.x = -boundary;
    vel.x = -vel.x * restitution;
  }
  if (pos.z > boundary) {
    pos.z = boundary;
    vel.z = -vel.z * restitution;
  }
  if (pos.z < -boundary) {
    pos.z = -boundary;
    vel.z = -vel.z * restitution;
  }
}
