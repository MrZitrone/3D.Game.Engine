#include "renderer.h"
#include <algorithm>
#include <cmath>

SoftwareRenderer::SoftwareRenderer(int w, int h) : width(w), height(h) {
  colorBuffer.resize(w * h);
  zBuffer.resize(w * h);
  bgCached.resize(w * h);
  for (int y = 0; y < h; ++y) {
    float t = (float)y / h;
    int r = (int)((1.0f - t) * 5.0f + t * 15.0f);
    int g = (int)((1.0f - t) * 5.0f + t * 10.0f);
    int b = (int)((1.0f - t) * 15.0f + t * 30.0f);
    uint32_t gradColor = (r << 16) | (g << 8) | b;
    std::fill_n(bgCached.begin() + y * w, w, gradColor);
  }
}

void SoftwareRenderer::clear(uint32_t clearColor) {
  std::copy(bgCached.begin(), bgCached.end(), colorBuffer.begin());
  std::fill(zBuffer.begin(), zBuffer.end(), 1.0f);
}

float SoftwareRenderer::edge(const Vec3 &a, const Vec3 &b, const Vec3 &c) {
  return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

void SoftwareRenderer::drawLine3D(Vec3 start, Vec3 end, uint32_t color, const Mat4 &view,
                                  const Mat4 &proj, float fogNear, float fogFar) {
  // Transform to view space for near clipping
  Vec3 vA = (view * Vec4(start, 1.0f)).toVec3();
  Vec3 vB = (view * Vec4(end, 1.0f)).toVec3();

  float nearZ = -0.1f;
  if (vA.z > nearZ && vB.z > nearZ)
    return; // Behind camera

  // Clip line against near plane
  if (vA.z > nearZ || vB.z > nearZ) {
    float t = (nearZ - vA.z) / (vB.z - vA.z);
    Vec3 intersect = vA + (vB - vA) * t;
    if (vA.z > nearZ)
      vA = intersect;
    else
      vB = intersect;
  }

  // Project
  Vec4 clipA = proj * Vec4(vA, 1.0f);
  Vec4 clipB = proj * Vec4(vB, 1.0f);

  // NDC
  Vec3 ndcA(clipA.x / clipA.w, clipA.y / clipA.w, clipA.z / clipA.w);
  Vec3 ndcB(clipB.x / clipB.w, clipB.y / clipB.w, clipB.z / clipB.w);

  // Screen coordinates
  int x0 = (int)((ndcA.x + 1.0f) * 0.5f * width);
  int y0 = (int)((1.0f - ndcA.y) * 0.5f * height);
  int x1 = (int)((ndcB.x + 1.0f) * 0.5f * width);
  int y1 = (int)((1.0f - ndcB.y) * 0.5f * height);

  // Fog calculations
  float d0 = vA.length();
  float d1 = vB.length();
  float f0 = 1.0f - (d0 - fogNear) / (fogFar - fogNear);
  float f1 = 1.0f - (d1 - fogNear) / (fogFar - fogNear);
  f0 = std::max(0.0f, std::min(1.0f, f0));
  f1 = std::max(0.0f, std::min(1.0f, f1));

  // Line rasterization (Bresenham)
  int dx = std::abs(x1 - x0);
  int dy = std::abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx - dy;

  int x = x0;
  int y = y0;
  float totalSteps = (float)std::sqrt(dx * dx + dy * dy);
  float step = 0.0f;
  float invSteps = (totalSteps > 0.0f) ? 1.0f / totalSteps : 1.0f;

  while (true) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
      float t = step * invSteps;
      float z = ndcA.z + (ndcB.z - ndcA.z) * t;
      int idx = y * width + x;

      if (z < zBuffer[idx]) {
        zBuffer[idx] = z;

        // Interpolate fog
        float f = f0 + (f1 - f0) * t;
        int r = (int)(((color >> 16) & 0xFF) * f);
        int g = (int)(((color >> 8) & 0xFF) * f);
        int b = (int)((color & 0xFF) * f);

        // Blend line color slightly with background gradient
        uint32_t currentBg = colorBuffer[idx];
        int bgR = (currentBg >> 16) & 0xFF;
        int bgG = (currentBg >> 8) & 0xFF;
        int bgB = currentBg & 0xFF;

        int blendedR = std::min(255, (int)(r * 0.8f + bgR * 0.2f));
        int blendedG = std::min(255, (int)(g * 0.8f + bgG * 0.2f));
        int blendedB = std::min(255, (int)(b * 0.8f + bgB * 0.2f));

        colorBuffer[idx] = (blendedR << 16) | (blendedG << 8) | blendedB;
      }
    }

    if (x == x1 && y == y1)
      break;
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      x += sx;
    }
    if (e2 < dx) {
      err += dx;
      y += sy;
    }
    step += 1.0f;
  }
}

void SoftwareRenderer::drawTriangle(const Vec3 &p0, const Vec3 &p1, const Vec3 &p2,
                                    const Vec3 &c0, const Vec3 &c1, const Vec3 &c2,
                                    bool isShadow, float ballHeight) {
  int minX = std::max(0, (int)std::floor(std::min({p0.x, p1.x, p2.x})));
  int maxX =
      std::min(width - 1, (int)std::ceil(std::max({p0.x, p1.x, p2.x})));
  int minY = std::max(0, (int)std::floor(std::min({p0.y, p1.y, p2.y})));
  int maxY =
      std::min(height - 1, (int)std::ceil(std::max({p0.y, p1.y, p2.y})));

  float area = edge(p0, p1, p2);
  if (std::abs(area) < 0.0001f)
    return;
  float invArea = 1.0f / area;

  // Steps for edge equations
  float dy12 = p2.y - p1.y;
  float dx12 = p2.x - p1.x;
  float dy20 = p0.y - p2.y;
  float dx20 = p0.x - p2.x;
  float dy01 = p1.y - p0.y;
  float dx01 = p1.x - p0.x;

  float dw0_dx = dy12 * invArea;
  float dw0_dy = -dx12 * invArea;
  float dw1_dx = dy20 * invArea;
  float dw1_dy = -dx20 * invArea;
  float dw2_dx = dy01 * invArea;
  float dw2_dy = -dx01 * invArea;

  // Calculate initial values at (minX + 0.5f, minY + 0.5f)
  float startX = (float)minX + 0.5f;
  float startY = (float)minY + 0.5f;
  float w0_row = ((startX - p1.x) * dy12 - (startY - p1.y) * dx12) * invArea;
  float w1_row = ((startX - p2.x) * dy20 - (startY - p2.y) * dx20) * invArea;
  float w2_row = ((startX - p0.x) * dy01 - (startY - p0.y) * dx01) * invArea;

  for (int y = minY; y <= maxY; ++y) {
    float w0 = w0_row;
    float w1 = w1_row;
    float w2 = w2_row;
    int rowIdx = y * width;
    for (int x = minX; x <= maxX; ++x) {
      // Support clockwise & counterclockwise rendering robustly
      bool inside = false;
      if (w0 >= -0.0001f && w1 >= -0.0001f && w2 >= -0.0001f)
        inside = true;
      else if (w0 <= 0.0001f && w1 <= 0.0001f && w2 <= 0.0001f)
        inside = true;

      if (inside) {
        float absW0 = std::abs(w0);
        float absW1 = std::abs(w1);
        float absW2 = std::abs(w2);
        float sum = absW0 + absW1 + absW2;
        if (sum > 0.0f) {
          absW0 /= sum;
          absW1 /= sum;
          absW2 /= sum;
        }

        float z = absW0 * p0.z + absW1 * p1.z + absW2 * p2.z;
        int idx = rowIdx + x;

        if (z >= -1.0f && z <= 1.0f && z < zBuffer[idx]) {
          if (isShadow) {
            // Darken background for soft alpha-blended shadow
            uint32_t currentBg = colorBuffer[idx];
            int bgR = (currentBg >> 16) & 0xFF;
            int bgG = (currentBg >> 8) & 0xFF;
            int bgB = currentBg & 0xFF;

            // Shadow strength decreases with height
            float shadowStrength =
                0.55f * (1.0f - std::min(1.0f, ballHeight * 0.12f));
            float factor = 1.0f - shadowStrength;

            int newR = (int)(bgR * factor);
            int newG = (int)(bgG * factor);
            int newB = (int)(bgB * factor);

            colorBuffer[idx] = (newR << 16) | (newG << 8) | newB;
          } else {
            // Write depth for solid objects
            zBuffer[idx] = z;

            float r = absW0 * c0.x + absW1 * c1.x + absW2 * c2.x;
            float g = absW0 * c0.y + absW1 * c1.y + absW2 * c2.y;
            float b = absW0 * c0.z + absW1 * c1.z + absW2 * c2.z;

            r = std::max(0.0f, std::min(1.0f, r));
            g = std::max(0.0f, std::min(1.0f, g));
            b = std::max(0.0f, std::min(1.0f, b));

            uint32_t color = ((int)(r * 255.0f) << 16) |
                             ((int)(g * 255.0f) << 8) | (int)(b * 255.0f);
            colorBuffer[idx] = color;
          }
        }
      }
      w0 += dw0_dx;
      w1 += dw1_dx;
      w2 += dw2_dx;
    }
    w0_row += dw0_dy;
    w1_row += dw1_dy;
    w2_row += dw2_dy;
  }
}

void SoftwareRenderer::renderMesh(const Mesh &mesh, const Mat4 &world, const Mat4 &view,
                                  const Mat4 &proj, Vec3 lightDir, Vec3 camEye, bool isShadow,
                                  float ballHeight, bool wireframe) {
  // Cache view-space vertex positions for near plane check
  std::vector<Vec3> viewPositions(mesh.vertices.size());
  std::vector<Vec4> clipPositions(mesh.vertices.size());
  std::vector<Vec3> screenPositions(mesh.vertices.size());
  std::vector<Vec3> litColors(mesh.vertices.size());

  for (size_t i = 0; i < mesh.vertices.size(); ++i) {
    const Vertex &v = mesh.vertices[i];

    // World transformation
    Vec3 worldPos = (world * Vec4(v.pos, 1.0f)).toVec3();
    Vec3 worldNorm = (world * Vec4(v.normal, 0.0f)).toVec3().normalize();

    // View space transformation
    viewPositions[i] = (view * Vec4(worldPos, 1.0f)).toVec3();

    // Clip space
    clipPositions[i] = proj * Vec4(viewPositions[i], 1.0f);

    // Calculate screen coordinates (deferred division)
    float w = clipPositions[i].w;
    if (w > 0.001f) {
      float ndcX = clipPositions[i].x / w;
      float ndcY = clipPositions[i].y / w;
      float ndcZ = clipPositions[i].z / w;
      screenPositions[i] = Vec3((ndcX + 1.0f) * 0.5f * width,
                                (1.0f - ndcY) * 0.5f * height, ndcZ);
    }

    // Lighting (Phong reflection model)
    if (!isShadow) {
      Vec3 V = (camEye - worldPos).normalize();
      Vec3 L = lightDir;
      Vec3 N = worldNorm;

      // Diffuse (Lambert)
      float diff = std::max(0.0f, N.dot(L));

      // Specular (Phong)
      Vec3 R = reflect(L * -1.0f, N).normalize();
      float spec = std::pow(std::max(0.0f, V.dot(R)), 24.0f);

      float ambient = 0.20f;
      float diffusePart = 0.65f * diff;
      float specularPart = 0.35f * spec;

      litColors[i] = v.color * (ambient + diffusePart) +
                     Vec3(1.0f, 1.0f, 1.0f) * specularPart;
    } else {
      litColors[i] = Vec3(0, 0, 0);
    }
  }

  // Draw faces
  float nearZ = -0.1f;
  for (const auto &t : mesh.triangles) {
    int idx0 = t.idx[0];
    int idx1 = t.idx[1];
    int idx2 = t.idx[2];

    // Reject if behind near plane
    if (viewPositions[idx0].z > nearZ || viewPositions[idx1].z > nearZ ||
        viewPositions[idx2].z > nearZ) {
      continue;
    }

    // Backface culling in world space
    if (!isShadow) {
      Vec3 w0 = (world * Vec4(mesh.vertices[idx0].pos, 1.0f)).toVec3();
      Vec3 w1 = (world * Vec4(mesh.vertices[idx1].pos, 1.0f)).toVec3();
      Vec3 w2 = (world * Vec4(mesh.vertices[idx2].pos, 1.0f)).toVec3();

      Vec3 faceNorm = (w1 - w0).cross(w2 - w0).normalize();
      Vec3 viewDir = (w0 - camEye).normalize();
      if (faceNorm.dot(viewDir) >= 0.0f) {
        continue; // Points away from camera
      }
    }

    // Screen vertices
    Vec3 p0 = screenPositions[idx0];
    Vec3 p1 = screenPositions[idx1];
    Vec3 p2 = screenPositions[idx2];

    if (wireframe) {
      // Render wireframe outline
      uint32_t col = RGB(255, 255, 255);
      drawLine3D(mesh.vertices[idx0].pos, mesh.vertices[idx1].pos, col, view,
                 proj, 5.0f, 40.0f);
      drawLine3D(mesh.vertices[idx1].pos, mesh.vertices[idx2].pos, col, view,
                 proj, 5.0f, 40.0f);
      drawLine3D(mesh.vertices[idx2].pos, mesh.vertices[idx0].pos, col, view,
                 proj, 5.0f, 40.0f);
    } else {
      // Shaded rasterization
      drawTriangle(p0, p1, p2, litColors[idx0], litColors[idx1],
                   litColors[idx2], isShadow, ballHeight);
    }
  }
}

void SoftwareRenderer::renderGrid(float size, float step, const Mat4 &view, const Mat4 &proj,
                                  float fogNear, float fogFar, uint32_t color) {
  // Draw grid lines parallel to X-axis
  for (float z = -size; z <= size; z += step) {
    drawLine3D(Vec3(-size, 0, z), Vec3(size, 0, z), color, view, proj,
               fogNear, fogFar);
  }
  // Draw grid lines parallel to Z-axis
  for (float x = -size; x <= size; x += step) {
    drawLine3D(Vec3(x, 0, -size), Vec3(x, 0, size), color, view, proj,
               fogNear, fogFar);
  }
}
