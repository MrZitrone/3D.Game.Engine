 3D Game Engine — OpenGL Renderer Documentation

## Table of Contents
1. [Architecture Overview](#architecture-overview)
2. [The Extension Loader](#1-the-extension-loader)
3. [The Shader Pipeline](#2-the-shader-pipeline)
4. [Mesh Lifecycle](#3-mesh-lifecycle)
5. [How to Extend the Engine](#how-to-extend-the-engine)
   - [Change Shading / Visual Effects](#-change-shading--visual-effects)
   - [Add a New Uniform Parameter](#-add-a-new-uniform--parameter-to-a-shader)
   - [Add a New Mesh Type](#-add-a-new-mesh-type--object)
   - [Add a New Shader Program](#-add-a-new-shader-program)
6. [Key Pitfalls & Tips](#key-pitfalls--tips)
7. [File Reference](#file-reference)

---

## Architecture Overview

The engine uses a **hardware-accelerated OpenGL rendering backend** that replaced the original CPU software rasterizer.
Each frame follows this pipeline:

```
clear()
  └─► renderGrid()          — static pre-baked grid geometry, fog shader
  └─► renderMesh() × N      — platforms, ball, shadows
  └─► renderParticles()     — dynamic stream buffer
  └─► swapBuffers()         — presents the frame to the screen
```

The renderer is encapsulated in the `Renderer` class (`renderer.h` / `renderer.cpp`).
Modern OpenGL functions are loaded at runtime via the lightweight extension loader
(`opengl_lite.h` / `opengl_lite.cpp`) using Win32's `wglGetProcAddress` — no GLAD or GLEW required.

---

## 1. The Extension Loader

### Why it exists
Windows ships a very old version of OpenGL (`1.1`) in `opengl32.dll`.
All modern features (shaders, vertex buffers, VAOs, etc.) live in the GPU driver and must be
loaded at runtime by querying function pointers.

### How it works

`opengl_lite.h` defines a macro table of every needed function:

```cpp
#define GL_FUNCTIONS \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
    ...
```

The `X(type, name)` trick is expanded **three times** with different macro definitions to:
1. **Declare** the function pointer as `extern` (in the header)
2. **Define** it as `nullptr` (in the `.cpp`)
3. **Load** it via `wglGetProcAddress` in `init_opengl_extensions()`

### To add a new OpenGL function

Simply add one line to the `GL_FUNCTIONS` macro in `opengl_lite.h`:

```cpp
X(PFNGLPOLYGONMODEPROC, glPolygonMode)
```

That's it — declaration, definition, and loading are all handled automatically.

---

## 2. The Shader Pipeline

The engine compiles **3 GLSL shader programs** at startup inside the `Renderer` constructor.

| Program | Variable | Purpose |
|---|---|---|
| Mesh Shader | `meshShader` | Phong-lit solid geometry + blended shadows |
| Line Shader | `lineShader` | Ground grid lines with depth-based fog |
| Particle Shader | `particleShader` | Screen-space point sprites with alpha fade |

### Shader source location

All shader sources are `const char*` strings at the **top of `renderer.cpp`** (lines ~44–145).
They are plain GLSL — you can edit them directly and recompile to change any visual effect.

### Mesh Shader — Phong Lighting

The vertex shader transforms each vertex into world/clip space and passes attributes to the
fragment shader. The fragment shader computes:

```
finalColor = baseColor × (ambient + diffuse) + white × specular
```

Shadow meshes flip `isShadow = true`, which makes the fragment shader multiply the background
color by a `shadowFactor` (derived from the ball's height) instead of drawing a lit color.

### Line Shader — Grid Fog

The fog factor is computed from the camera distance to each vertex in world space:

```
f = 1.0 - (distance - fogNear) / (fogFar - fogNear)
finalColor = mix(bgColor, gridColor, clamp(f, 0.0, 1.0))
```

### Particle Shader — Point Sprites

Uses `gl_PointSize` set per-vertex from `aSize` to render particles as screen-space squares.
Alpha is derived from the remaining particle lifetime (`lifePct = life / maxLife`).

---

## 3. Mesh Lifecycle

```
CPU side                          GPU side
─────────────────────────────────────────────────────────
Mesh (vertices + triangles)
        │
        ▼
  uploadMesh()   ────────────►  MeshGPU { VAO, VBO, EBO }
                                         │
                               renderMesh() each frame
                                         │
                                    draw call
                                         │
  destroyMesh()  ◄────────────  free GPU memory on exit
```

### Vertex Attribute Layout

The VAO records the following attribute bindings, used by all mesh shaders:

| Location | Attribute | Type |
|---|---|---|
| `0` | `pos` | `vec3` (position) |
| `1` | `normal` | `vec3` |
| `2` | `color` | `vec3` |

> **Important:** Your GLSL shaders must declare `layout(location = N)` matching these same
> numbers or nothing will render correctly.

### Dynamic Platform Colors

Platform cubes share a single `MeshGPU` (`cubeGPU`). Before each platform is drawn, its
vertex colors are updated on the CPU and re-uploaded to the GPU VBO:

```cpp
glBindBuffer(GL_ARRAY_BUFFER, cubeGPU.VBO);
glBufferData(GL_ARRAY_BUFFER, ..., GL_STATIC_DRAW);
```

> **Tip:** If you add many unique platform types, give each its own `MeshGPU` to avoid
> per-frame GPU uploads.

---

## How to Extend the Engine

### 🎨 Change Shading / Visual Effects

Edit the GLSL source strings at the top of `renderer.cpp` and recompile.

**Example — Add a rim light:**

In `meshFragmentShader`, before the final output line:

```glsl
float rim = 1.0 - max(dot(V, N), 0.0);
rim = pow(rim, 3.0);
finalColor += vec3(0.3, 0.6, 1.0) * rim;
```

**Example — Add a time-based color pulse:**

1. Add `uniform float time;` to the fragment shader.
2. In `renderMesh()`, pass the value before the draw call:
   ```cpp
   glUniform1f(glGetUniformLocation(meshShader, "time"), currentTime);
   ```
3. Use it in the shader:
   ```glsl
   finalColor *= 0.8 + 0.2 * sin(time * 3.0);
   ```

---

### ➕ Add a New Uniform / Parameter to a Shader

1. Declare in GLSL: `uniform float myValue;`
2. In the corresponding C++ render method, set it before the draw call:
   ```cpp
   glUniform1f(glGetUniformLocation(meshShader, "myValue"), someFloat);
   ```

Common uniform setter functions:

| Function | Use for |
|---|---|
| `glUniform1f(loc, f)` | `float` |
| `glUniform1i(loc, i)` | `int` or `bool` |
| `glUniform3fv(loc, 1, &v.x)` | `vec3` |
| `glUniform4fv(loc, 1, ptr)` | `vec4` |
| `glUniformMatrix4fv(loc, 1, GL_TRUE, &mat.m[0][0])` | `mat4` (note `GL_TRUE` = row-major) |

---

### 🆕 Add a New Mesh Type / Object

1. **Create** a `Mesh` using an existing generator or write a new one in `mesh.cpp`:
   ```cpp
   Mesh myMesh = createSphere(0.5f, 16, 24, Vec3(1, 0.5f, 0));
   ```

2. **Upload** to GPU once at startup (after `Renderer` is initialized):
   ```cpp
   MeshGPU myMeshGPU = renderer.uploadMesh(myMesh);
   ```

3. **Render** in the game loop:
   ```cpp
   Mat4 myWorld = Mat4::translation(Vec3(3, 1, 0));
   renderer.renderMesh(myMesh, myMeshGPU, myWorld, view, proj,
                       lightDir, camEye, false, 0, false);
   ```

4. **Destroy** GPU resources before exiting:
   ```cpp
   renderer.destroyMesh(myMeshGPU);
   ```

---

### 🆕 Add a New Shader Program

1. Write two GLSL source strings (vertex + fragment) as `const char*` at the top of `renderer.cpp`.

2. Add a private member to `Renderer` in `renderer.h`:
   ```cpp
   GLuint myShader;
   ```

3. Compile in the constructor:
   ```cpp
   myShader = createShaderProgram(myVertexSrc, myFragmentSrc);
   ```

4. Delete in the destructor:
   ```cpp
   glDeleteProgram(myShader);
   ```

5. Add a public method to `Renderer`:
   ```cpp
   void renderMyThing(...);
   ```

---

## Key Pitfalls & Tips

### ⚠️ Attribute locations must match
If a mesh renders blank/black, check that `layout(location = N)` in your GLSL shader matches
the `glVertexAttribPointer(N, ...)` call in `uploadMesh()`.

### ⚠️ Matrix upload is row-major
Our `Mat4` stores data in row-major order. When uploading to GLSL (which expects column-major),
`GL_TRUE` is passed as the transpose flag:
```cpp
glUniformMatrix4fv(loc, 1, GL_TRUE, &mat.m[0][0]);
```
Forgetting `GL_TRUE` will result in a completely wrong transform.

### 💡 Shader errors show in the terminal
If something renders blank or incorrectly, run the engine from a terminal window to see any
shader compilation messages. The error log is printed to `stderr`:
```
Shader compilation failed:
0(12): error C1008: undefined variable "myVar"
```

### 💡 Depth mask and blending
Shadow and transparent objects require special state:
- **Before drawing transparent/shadow**: `glDepthMask(GL_FALSE)` + set blending mode
- **After**: restore with `glDepthMask(GL_TRUE)` and `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`

The renderer already handles this for built-in shadow and particle rendering.

### 💡 The grid is pre-baked
The grid geometry is uploaded to a static VAO/VBO **once** in the constructor.
If you want to change the grid size or step at runtime, you'll need to rebind and re-upload
the grid VBO. Currently these values are hardcoded to `size=20`, `step=1`.

---

## File Reference

| File | Role |
|---|---|
| `opengl_lite.h` | Declares all modern OpenGL function pointers + `init_opengl_extensions()` |
| `opengl_lite.cpp` | Defines and loads the function pointers at runtime via `wglGetProcAddress` |
| `renderer.h` | `Renderer` class interface + `MeshGPU` structure |
| `renderer.cpp` | Full OpenGL renderer implementation + GLSL shader sources |
| `particles.h` | `ParticleSystem` class (delegates render to `Renderer::renderParticles`) |
| `particles.cpp` | Particle update logic + render delegation |
| `mesh.h` | `Vertex`, `Triangle`, `Mesh` structures |
| `mesh.cpp` | Mesh generators: sphere, cube, shadow disc |
| `main.cpp` | Game loop, camera, physics integration, HUD overlay |
| `build.bat` | MinGW compile + link script |
