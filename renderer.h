#ifndef RENDERER_H
#define RENDERER_H

#include <vector>
#include <cstdint>
#include <windows.h>
#include "opengl_lite.h"
#include "math_3d.h"
#include "mesh.h"

struct MeshGPU {
    GLuint VAO, VBO, EBO;
};

struct Particle;

class Renderer {
public:
    int width, height;

    Renderer(int w, int h, HDC hdc);
    ~Renderer();

    void clear(uint32_t clearColor = 0x111118);
    void renderMesh(const Mesh& mesh, const MeshGPU& meshGPU,
                    const Mat4& world, const Mat4& view, const Mat4& proj,
                    Vec3 lightDir, Vec3 camEye,
                    bool isShadow, float ballHeight, bool wireframe);
    void renderGrid(float size, float step,
                    const Mat4& view, const Mat4& proj,
                    float fogNear, float fogFar, uint32_t color = 0x00ECEF);
    void renderParticles(const std::vector<Particle>& particles,
                         const Mat4& view, const Mat4& proj);

    MeshGPU uploadMesh(const Mesh& mesh);
    void destroyMesh(MeshGPU& gpuMesh);

    void swapBuffers(HDC hdc);

private:
    HGLRC hglrc;
    GLuint meshShader;
    GLuint lineShader;
    GLuint particleShader;
    GLuint gridVAO, gridVBO;
    int gridVertexCount;
};

#endif // RENDERER_H
