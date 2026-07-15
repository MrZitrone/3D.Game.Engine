#include "renderer.h"
#include "particles.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>

// Helper to compile a shader and check for compilation errors
static GLuint compileShader(GLenum type, const char *source) {
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &source, NULL);
  glCompileShader(shader);
  GLint success;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetShaderInfoLog(shader, 512, NULL, infoLog);
    // gg failed
    std::cerr << "Shader compilation failed:\n" << infoLog << std::endl;
  }
  return shader;
}

// Helper to link a shader program and check for linking errors
static GLuint createShaderProgram(const char *vsSource, const char *fsSource) {
  GLuint vs = compileShader(GL_VERTEX_SHADER, vsSource);
  GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSource);
  GLuint program = glCreateProgram();
  glAttachShader(program, vs);
  glAttachShader(program, fs);
  glLinkProgram(program);
  GLint success;
  glGetProgramiv(program, GL_LINK_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetProgramInfoLog(program, 512, NULL, infoLog);
    std::cerr << "Shader program linking failed:\n" << infoLog << std::endl;
  }
  glDeleteShader(vs);
  glDeleteShader(fs);
  return program;
}

// Shader sources
const char *meshVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

out vec3 FragPos;
out vec3 Normal;
out vec3 Color;

uniform mat4 world;
uniform mat4 view;
uniform mat4 proj;

void main() {
    FragPos = vec3(world * vec4(aPos, 1.0));
    Normal = normalize(vec3(world * vec4(aNormal, 0.0)));
    Color = aColor;
    gl_Position = proj * view * vec4(FragPos, 1.0);
}
)";

const char *meshFragmentShader = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec3 Color;

uniform vec3 lightDir;
uniform vec3 camEye;
uniform bool isShadow;
uniform float shadowFactor;
uniform vec3 colorMultiplier;

void main() {
    if (isShadow) {
        FragColor = vec4(vec3(shadowFactor), 1.0);
    } else {
        vec3 N = normalize(Normal);
        vec3 L = normalize(lightDir);
        vec3 V = normalize(camEye - FragPos);

        // Ambient
        float ambient = 0.20;

        // Diffuse
        float diff = max(dot(N, L), 0.0);
        float diffusePart = 0.65 * diff;

        // Specular
        vec3 R = reflect(-L, N);
        float spec = pow(max(dot(V, R), 0.0), 24.0);
        float specularPart = 0.35 * spec;

        vec3 finalColor = (Color * colorMultiplier) * (ambient + diffusePart) + vec3(1.0) * specularPart;
        FragColor = vec4(finalColor, 1.0);
    }
}
)";

const char *lineVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 proj;

out vec3 WorldPos;

void main() {
    WorldPos = aPos;
    gl_Position = proj * view * vec4(aPos, 1.0);
}
)";

const char *lineFragmentShader = R"(
#version 330 core
out vec4 FragColor;

in vec3 WorldPos;

uniform vec3 color;
uniform vec3 camEye;
uniform float fogNear;
uniform float fogFar;

void main() {
    float d = distance(camEye, WorldPos);
    float f = 1.0 - (d - fogNear) / (fogFar - fogNear);
    f = clamp(f, 0.0, 1.0);
    vec3 bgColor = vec3(0.067, 0.067, 0.094); // RGB matching 0x111118
    vec3 finalColor = mix(bgColor, color, f);
    FragColor = vec4(finalColor, 1.0);
}
)";

const char *particleVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
layout(location = 2) in float aSize;

out vec4 Color;

uniform mat4 view;
uniform mat4 proj;

void main() {
    gl_Position = proj * view * vec4(aPos, 1.0);
    Color = aColor;
    gl_PointSize = aSize;
}
)";

const char *particleFragmentShader = R"(
#version 330 core
out vec4 FragColor;
in vec4 Color;

void main() {
    FragColor = Color;
}
)";
struct GPUParticle {
  Vec3 pos;
  float r, g, b, a;
  float size;
};

Renderer::Renderer(int w, int h, HDC hdc)
    : width(w), height(h), hglrc(nullptr), particleVAO(0), particleVBO(0), maxParticles(0) {
  // Setup pixel format descriptor
  PIXELFORMATDESCRIPTOR pfd = {0};
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 24;
  pfd.cDepthBits = 24;

  int pixelFormat = ChoosePixelFormat(hdc, &pfd);
  SetPixelFormat(hdc, pixelFormat, &pfd);

  // Create and activate OpenGL context
  hglrc = wglCreateContext(hdc);
  wglMakeCurrent(hdc, hglrc);

  // Load OpenGL extensions
  if (!init_opengl_extensions()) {
    std::cerr << "Failed to initialize OpenGL extension loader!" << std::endl;
  }

  // Set states
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glViewport(0, 0, width, height);

  // Compile shaders
  meshShader = createShaderProgram(meshVertexShader, meshFragmentShader);
  lineShader = createShaderProgram(lineVertexShader, lineFragmentShader);
  particleShader =
      createShaderProgram(particleVertexShader, particleFragmentShader);

  // Cache uniforms for meshShader
  uMeshWorld = glGetUniformLocation(meshShader, "world");
  uMeshView = glGetUniformLocation(meshShader, "view");
  uMeshProj = glGetUniformLocation(meshShader, "proj");
  uMeshLightDir = glGetUniformLocation(meshShader, "lightDir");
  uMeshCamEye = glGetUniformLocation(meshShader, "camEye");
  uMeshIsShadow = glGetUniformLocation(meshShader, "isShadow");
  uMeshShadowFactor = glGetUniformLocation(meshShader, "shadowFactor");
  uMeshColorMultiplier = glGetUniformLocation(meshShader, "colorMultiplier");

  // Cache uniforms for lineShader
  uLineView = glGetUniformLocation(lineShader, "view");
  uLineProj = glGetUniformLocation(lineShader, "proj");
  uLineColor = glGetUniformLocation(lineShader, "color");
  uLineCamEye = glGetUniformLocation(lineShader, "camEye");
  uLineFogNear = glGetUniformLocation(lineShader, "fogNear");
  uLineFogFar = glGetUniformLocation(lineShader, "fogFar");

  // Cache uniforms for particleShader
  uParticleView = glGetUniformLocation(particleShader, "view");
  uParticleProj = glGetUniformLocation(particleShader, "proj");

  // Pre-bake the ground grid lines
  std::vector<float> gridVertices;
  float size = 20.0f;
  float step = 1.0f;
  for (float z = -size; z <= size; z += step) {
    gridVertices.push_back(-size);
    gridVertices.push_back(0.0f);
    gridVertices.push_back(z);
    gridVertices.push_back(size);
    gridVertices.push_back(0.0f);
    gridVertices.push_back(z);
  }
  for (float x = -size; x <= size; x += step) {
    gridVertices.push_back(x);
    gridVertices.push_back(0.0f);
    gridVertices.push_back(-size);
    gridVertices.push_back(x);
    gridVertices.push_back(0.0f);
    gridVertices.push_back(size);
  }
  gridVertexCount = (int)(gridVertices.size() / 3);

  glGenVertexArrays(1, &gridVAO);
  glGenBuffers(1, &gridVBO);

  glBindVertexArray(gridVAO);
  glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
  glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float),
               gridVertices.data(), GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glBindVertexArray(0);

  // Setup dynamic particles buffer
  maxParticles = 10000;
  glGenVertexArrays(1, &particleVAO);
  glGenBuffers(1, &particleVBO);

  glBindVertexArray(particleVAO);
  glBindBuffer(GL_ARRAY_BUFFER, particleVBO);
  glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(GPUParticle), NULL, GL_DYNAMIC_DRAW);

  // pos (layout 0)
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GPUParticle), (void *)0);

  // color (layout 1)
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GPUParticle),
                        (void *)offsetof(GPUParticle, r));

  // size (layout 2)
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GPUParticle),
                        (void *)offsetof(GPUParticle, size));

  glBindVertexArray(0);
}

Renderer::~Renderer() {
  wglMakeCurrent(NULL, NULL);
  if (hglrc) {
    wglDeleteContext(hglrc);
  }

  if (meshShader)
    glDeleteProgram(meshShader);
  if (lineShader)
    glDeleteProgram(lineShader);
  if (particleShader)
    glDeleteProgram(particleShader);
  if (gridVAO)
    glDeleteVertexArrays(1, &gridVAO);
  if (gridVBO)
    glDeleteBuffers(1, &gridVBO);
  if (particleVAO)
    glDeleteVertexArrays(1, &particleVAO);
  if (particleVBO)
    glDeleteBuffers(1, &particleVBO);
}

void Renderer::clear(uint32_t clearColor) {
  float r = ((clearColor >> 16) & 0xFF) / 255.0f;
  float g = ((clearColor >> 8) & 0xFF) / 255.0f;
  float b = (clearColor & 0xFF) / 255.0f;
  glClearColor(r, g, b, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::renderMesh(const Mesh &mesh, const MeshGPU &meshGPU,
                          const Mat4 &world, const Mat4 &view, const Mat4 &proj,
                          Vec3 lightDir, Vec3 camEye, bool isShadow,
                          float ballHeight, bool wireframe,
                          Vec3 colorMultiplier) {
  glUseProgram(meshShader);

  // Set uniform matrices using cached locations
  glUniformMatrix4fv(uMeshWorld, 1, GL_TRUE, &world.m[0][0]);
  glUniformMatrix4fv(uMeshView, 1, GL_TRUE, &view.m[0][0]);
  glUniformMatrix4fv(uMeshProj, 1, GL_TRUE, &proj.m[0][0]);

  // Lighting uniforms
  glUniform3fv(uMeshLightDir, 1, &lightDir.x);
  glUniform3fv(uMeshCamEye, 1, &camEye.x);

  // Color multiplier uniform
  glUniform3fv(uMeshColorMultiplier, 1, &colorMultiplier.x);

  // Shadow uniform
  glUniform1i(uMeshIsShadow, isShadow ? 1 : 0);
  if (isShadow) {
    float shadowStrength = 0.55f * (1.0f - std::min(1.0f, ballHeight * 0.12f));
    float shadowFactor = 1.0f - shadowStrength;
    glUniform1f(uMeshShadowFactor, shadowFactor);

    glEnable(GL_BLEND);
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
    glDepthMask(GL_FALSE);
  } else {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
  }

  if (wireframe) {
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  } else {
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  }

  glBindVertexArray(meshGPU.VAO);
  glDrawElements(GL_TRIANGLES, (GLsizei)mesh.triangles.size() * 3,
                 GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);

  // Restore state
  if (isShadow) {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
  }
  if (wireframe) {
    glEnable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  }
}

void Renderer::renderGrid(float size, float step, const Mat4 &view,
                          const Mat4 &proj, float fogNear, float fogFar,
                          uint32_t color) {
  glUseProgram(lineShader);

  glUniformMatrix4fv(uLineView, 1, GL_TRUE, &view.m[0][0]);
  glUniformMatrix4fv(uLineProj, 1, GL_TRUE, &proj.m[0][0]);

  float r = ((color >> 16) & 0xFF) / 255.0f;
  float g = ((color >> 8) & 0xFF) / 255.0f;
  float b = (color & 0xFF) / 255.0f;
  float c[3] = {r, g, b};
  glUniform3fv(uLineColor, 1, c);

  // Calculate camera eye position from view matrix inversion
  Vec3 camEye;
  camEye.x = -(view.m[0][0] * view.m[0][3] + view.m[1][0] * view.m[1][3] +
               view.m[2][0] * view.m[2][3]);
  camEye.y = -(view.m[0][1] * view.m[0][3] + view.m[1][1] * view.m[1][3] +
               view.m[2][1] * view.m[2][3]);
  camEye.z = -(view.m[0][2] * view.m[0][3] + view.m[1][2] * view.m[1][3] +
               view.m[2][2] * view.m[2][3]);
  float eye[3] = {camEye.x, camEye.y, camEye.z};
  glUniform3fv(uLineCamEye, 1, eye);

  glUniform1f(uLineFogNear, fogNear);
  glUniform1f(uLineFogFar, fogFar);

  glBindVertexArray(gridVAO);
  glDrawArrays(GL_LINES, 0, gridVertexCount);
  glBindVertexArray(0);
}

void Renderer::renderParticles(const std::vector<Particle> &particles,
                               const Mat4 &view, const Mat4 &proj) {
  if (particles.empty())
    return;

  std::vector<GPUParticle> gpuParticles;
  gpuParticles.reserve(particles.size());
  for (const auto &p : particles) {
    float lifePct = p.life / p.maxLife;
    float size = 6.0f * lifePct;
    if (size < 1.0f)
      size = 1.0f;

    float r = ((p.color >> 16) & 0xFF) / 255.0f;
    float g = ((p.color >> 8) & 0xFF) / 255.0f;
    float b = (p.color & 0xFF) / 255.0f;

    GPUParticle gp;
    gp.pos = p.pos;
    gp.r = r;
    gp.g = g;
    gp.b = b;
    gp.a = lifePct;
    gp.size = size;
    gpuParticles.push_back(gp);
  }

  size_t uploadCount = std::min(gpuParticles.size(), (size_t)maxParticles);

  glBindBuffer(GL_ARRAY_BUFFER, particleVBO);
  glBufferSubData(GL_ARRAY_BUFFER, 0, uploadCount * sizeof(GPUParticle), gpuParticles.data());

  glUseProgram(particleShader);

  glUniformMatrix4fv(uParticleView, 1, GL_TRUE, &view.m[0][0]);
  glUniformMatrix4fv(uParticleProj, 1, GL_TRUE, &proj.m[0][0]);

  glEnable(GL_PROGRAM_POINT_SIZE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);

  glBindVertexArray(particleVAO);
  glDrawArrays(GL_POINTS, 0, (GLsizei)uploadCount);

  glDepthMask(GL_TRUE);
  glBindVertexArray(0);
}

MeshGPU Renderer::uploadMesh(const Mesh &mesh) {
  MeshGPU gpu;
  glGenVertexArrays(1, &gpu.VAO);
  glGenBuffers(1, &gpu.VBO);
  glGenBuffers(1, &gpu.EBO);

  glBindVertexArray(gpu.VAO);

  glBindBuffer(GL_ARRAY_BUFFER, gpu.VBO);
  glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex),
               mesh.vertices.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu.EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               mesh.triangles.size() * sizeof(Triangle), mesh.triangles.data(),
               GL_STATIC_DRAW);

  // Vertex attributes
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, pos));

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, normal));

  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, color));

  glBindVertexArray(0);
  return gpu;
}

void Renderer::destroyMesh(MeshGPU &gpuMesh) {
  if (gpuMesh.VAO)
    glDeleteVertexArrays(1, &gpuMesh.VAO);
  if (gpuMesh.VBO)
    glDeleteBuffers(1, &gpuMesh.VBO);
  if (gpuMesh.EBO)
    glDeleteBuffers(1, &gpuMesh.EBO);
  gpuMesh.VAO = 0;
  gpuMesh.VBO = 0;
  gpuMesh.EBO = 0;
}

void Renderer::swapBuffers(HDC hdc) { ::SwapBuffers(hdc); }
