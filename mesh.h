#ifndef MESH_H
#define MESH_H

#include <vector>
#include "math_3d.h"

struct Vertex {
  Vec3 pos;
  Vec3 normal;
  Vec3 color;
};

struct Triangle {
  int idx[3];
};

struct Mesh {
  std::vector<Vertex> vertices;
  std::vector<Triangle> triangles;
};

// Mesh Generators
Mesh createSphere(float radius, int rings, int sectors, Vec3 color);
Mesh createShadowMesh(float radius);
Mesh createCubeMesh(float size, Vec3 color);

#endif // MESH_H
