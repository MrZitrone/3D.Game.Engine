#include "particles.h"
#include <algorithm>
#include <cmath>

void ParticleSystem::emit(Vec3 pos, Vec3 vel, uint32_t color, float maxLife) {
  Particle p;
  p.pos = pos;
  p.vel = vel;
  p.life = maxLife;
  p.maxLife = maxLife;
  p.color = color;
  particles.push_back(p);
}

void ParticleSystem::update(float dt) {
  for (auto it = particles.begin(); it != particles.end();) {
    it->pos += it->vel * dt;
    it->life -= dt;
    if (it->life <= 0) {
      it = particles.erase(it);
    } else {
      ++it;
    }
  }
}

void ParticleSystem::render(Renderer &renderer, const Mat4 &view, const Mat4 &proj) {
  renderer.renderParticles(particles, view, proj);
}
