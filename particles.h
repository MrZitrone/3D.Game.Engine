#ifndef PARTICLES_H
#define PARTICLES_H

#include <vector>
#include <cstdint>
#include "math_3d.h"
#include "renderer.h"

struct Particle {
  Vec3 pos;
  Vec3 vel;
  float life;
  float maxLife;
  uint32_t color;
};

class ParticleSystem {
public:
  std::vector<Particle> particles;

  void emit(Vec3 pos, Vec3 vel, uint32_t color, float maxLife);
  void update(float dt);
  void render(SoftwareRenderer &renderer, const Mat4 &view, const Mat4 &proj);
};

#endif // PARTICLES_H
