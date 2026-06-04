#ifndef PHYSICS_H
#define PHYSICS_H

#include <vector>
#include "math_3d.h"

struct Platform {
  Vec3 pos;
  Vec3 size; // half-extents (width, height, depth from center)
  Vec3 color;
};

struct BallPhysics {
  Vec3 pos;
  Vec3 vel;
  float radius;
  float gravity;
  float restitution; // Bounciness
  float friction;    // Air/Rolling resistance

  BallPhysics();

  void update(float dt, const Vec3 &forceInput,
              const std::vector<Platform> &platforms, bool &isOnGround);
};

#endif // PHYSICS_H
