#ifndef RENDERER_H
#define RENDERER_H

#include <vector>
#include <cstdint>
#include <windows.h>
#include "math_3d.h"
#include "mesh.h"

class SoftwareRenderer {
public:
  int width;
  int height;
  std::vector<uint32_t> colorBuffer;
  std::vector<float> zBuffer;
  std::vector<uint32_t> bgCached;

  SoftwareRenderer(int w, int h);

  void clear(uint32_t clearColor);

  float edge(const Vec3 &a, const Vec3 &b, const Vec3 &c);

  void drawLine3D(Vec3 start, Vec3 end, uint32_t color, const Mat4 &view,
                  const Mat4 &proj, float fogNear, float fogFar);

  void drawTriangle(const Vec3 &p0, const Vec3 &p1, const Vec3 &p2,
                    const Vec3 &c0, const Vec3 &c1, const Vec3 &c2,
                    bool isShadow, float ballHeight);

  void renderMesh(const Mesh &mesh, const Mat4 &world, const Mat4 &view,
                  const Mat4 &proj, Vec3 lightDir, Vec3 camEye, bool isShadow,
                  float ballHeight, bool wireframe);

  void renderGrid(float size, float step, const Mat4 &view, const Mat4 &proj,
                  float fogNear, float fogFar, uint32_t color);
};

#endif // RENDERER_H
