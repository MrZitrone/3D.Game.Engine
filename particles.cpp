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

void ParticleSystem::render(SoftwareRenderer &renderer, const Mat4 &view, const Mat4 &proj) {
  for (const auto &p : particles) {
    // Project particle position
    Vec3 viewPos = (view * Vec4(p.pos, 1.0f)).toVec3();
    if (viewPos.z > -0.1f)
      continue; // Behind camera

    Vec4 clipPos = proj * Vec4(viewPos, 1.0f);
    float w = clipPos.w;
    if (w < 0.001f)
      continue;

    float ndcX = clipPos.x / w;
    float ndcY = clipPos.y / w;
    int sx = (int)((ndcX + 1.0f) * 0.5f * renderer.width);
    int sy = (int)((1.0f - ndcY) * 0.5f * renderer.height);

    // Interpolate size based on life
    float lifePct = p.life / p.maxLife;
    int size = (int)(6.0f * lifePct);
    if (size < 1)
      size = 1;

    // Draw as a filled square or point
    for (int dy = -size / 2; dy <= size / 2; ++dy) {
      for (int dx = -size / 2; dx <= size / 2; ++dx) {
        int px = sx + dx;
        int py = sy + dy;
        if (px >= 0 && px < renderer.width && py >= 0 &&
            py < renderer.height) {
          int idx = py * renderer.width + px;
          // Draw with alpha fade based on life
          uint32_t currentBg = renderer.colorBuffer[idx];
          int bgR = (currentBg >> 16) & 0xFF;
          int bgG = (currentBg >> 8) & 0xFF;
          int bgB = currentBg & 0xFF;

          int pR = (p.color >> 16) & 0xFF;
          int pG = (p.color >> 8) & 0xFF;
          int pB = p.color & 0xFF;

          int blendedR = (int)(pR * lifePct + bgR * (1.0f - lifePct));
          int blendedG = (int)(pG * lifePct + bgG * (1.0f - lifePct));
          int blendedB = (int)(pB * lifePct + bgB * (1.0f - lifePct));

          renderer.colorBuffer[idx] =
              (blendedR << 16) | (blendedG << 8) | blendedB;
        }
      }
    }
  }
}
