#ifndef RENDERER_H
#define RENDERER_H

#include "math_3d.h"
#include "mesh.h"
#include "opengl_lite.h"
#include <cstdint>
#include <vector>
#include <windows.h>

struct MeshGPU {
  GLuint VAO, VBO, EBO;
  int maxParticles;
};

struct Particle;

class Renderer {
public:
  int width, height;

  Renderer(int w, int h, HDC hdc);
  ~Renderer();

  void clear(uint32_t clearColor = 0x111118);
  void renderMesh(const Mesh &mesh, const MeshGPU &meshGPU, const Mat4 &world,
                  const Mat4 &view, const Mat4 &proj, Vec3 lightDir, Vec3 camEye,
                  bool isShadow, float ballHeight, bool wireframe,
                  Vec3 colorMultiplier = Vec3(1.0f, 1.0f, 1.0f));
  void renderGrid(float size, float step, const Mat4 &view, const Mat4 &proj,
                  float fogNear, float fogFar, uint32_t color = 0x00ECEF);
  void renderParticles(const std::vector<Particle> &particles, const Mat4 &view,
                       const Mat4 &proj);

  MeshGPU uploadMesh(const Mesh &mesh);
  void destroyMesh(MeshGPU &gpuMesh);

  void swapBuffers(HDC hdc);

private:
  HGLRC hglrc;
  GLuint meshShader;
  GLuint lineShader;
  GLuint particleShader;
  GLuint gridVAO, gridVBO;
  int gridVertexCount;

  GLuint particleVAO, particleVBO;
  int maxParticles;

  // Cached mesh shader uniforms
  GLint uMeshWorld, uMeshView, uMeshProj;
  GLint uMeshLightDir, uMeshCamEye;
  GLint uMeshIsShadow, uMeshShadowFactor;
  GLint uMeshColorMultiplier;

  // Cached line shader uniforms
  GLint uLineView, uLineProj;
  GLint uLineColor, uLineCamEye;
  GLint uLineFogNear, uLineFogFar;

  // Cached particle shader uniforms
  GLint uParticleView, uParticleProj;
};

#endif // RENDERER_H
