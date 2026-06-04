#include "mesh.h"
#include <cmath>

// create a sphere out of triangles/polygons
Mesh createSphere(float radius, int rings, int sectors, Vec3 color) {
  Mesh mesh;
  for (int r = 0; r <= rings; ++r) {
    float theta = r * M_PI / rings;
    float sinTheta = sinf(theta);
    float cosTheta = cosf(theta);

    for (int s = 0; s <= sectors; ++s) {
      float phi = s * 2.0f * M_PI / sectors;
      float x = cosf(phi) * sinTheta;
      float y = cosTheta;
      float z = sinf(phi) * sinTheta;

      Vertex v;
      v.pos = Vec3(x * radius, y * radius, z * radius);
      v.normal = Vec3(x, y, z);
      v.color = color;
      mesh.vertices.push_back(v);
    }
  }

  for (int r = 0; r < rings; ++r) {
    for (int s = 0; s < sectors; ++s) {
      int first = r * (sectors + 1) + s;
      int second = first + sectors + 1;

      Triangle t1, t2;
      t1.idx[0] = first;
      t1.idx[1] = second;
      t1.idx[2] = first + 1;

      t2.idx[0] = second;
      t2.idx[1] = second + 1;
      t2.idx[2] = first + 1;

      mesh.triangles.push_back(t1);
      mesh.triangles.push_back(t2);
    }
  }
  return mesh;
}

Mesh createShadowMesh(float radius) {
  Mesh mesh;
  int segments = 24;

  Vertex center;
  center.pos = Vec3(0, 0, 0);
  center.normal = Vec3(0, 1, 0);
  center.color = Vec3(0, 0, 0);
  mesh.vertices.push_back(center);

  for (int i = 0; i < segments; ++i) {
    float angle = i * 2.0f * M_PI / segments;
    Vertex v;
    v.pos = Vec3(cosf(angle) * radius, 0, sinf(angle) * radius);
    v.normal = Vec3(0, 1, 0);
    v.color = Vec3(0, 0, 0);
    mesh.vertices.push_back(v);
  }

  for (int i = 0; i < segments; ++i) {
    Triangle t;
    t.idx[0] = 0;
    t.idx[1] = i + 1;
    t.idx[2] = ((i + 1) % segments) + 1;
    mesh.triangles.push_back(t);
  }
  return mesh;
}

Mesh createCubeMesh(float size, Vec3 color) {
  Mesh mesh;
  Vec3 a = Vec3(-size, -size, -size);
  Vec3 b = Vec3(size, -size, -size);
  Vec3 c = Vec3(size, size, -size);
  Vec3 d = Vec3(-size, size, -size);
  Vec3 e = Vec3(-size, -size, size);
  Vec3 f = Vec3(size, -size, size);
  Vec3 g = Vec3(size, size, size);
  Vec3 h = Vec3(-size, size, size);

  mesh.vertices.push_back({a, a.normalize(), color});
  mesh.vertices.push_back({b, b.normalize(), color});
  mesh.vertices.push_back({c, c.normalize(), color});
  mesh.vertices.push_back({d, d.normalize(), color});
  mesh.vertices.push_back({e, e.normalize(), color});
  mesh.vertices.push_back({f, f.normalize(), color});
  mesh.vertices.push_back({g, g.normalize(), color});
  mesh.vertices.push_back({h, h.normalize(), color});

  mesh.triangles.push_back({0, 1, 2});
  mesh.triangles.push_back({0, 2, 3});
  mesh.triangles.push_back({4, 5, 6});
  mesh.triangles.push_back({4, 6, 7});
  mesh.triangles.push_back({0, 1, 5});
  mesh.triangles.push_back({0, 5, 4});
  mesh.triangles.push_back({1, 2, 6});
  mesh.triangles.push_back({1, 6, 5});
  mesh.triangles.push_back({2, 3, 7});
  mesh.triangles.push_back({2, 7, 6});
  mesh.triangles.push_back({3, 0, 4});
  mesh.triangles.push_back({3, 4, 7});

  return mesh;
}
