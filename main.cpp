#define UNICODE
#define _UNICODE
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <windows.h>

#include "Levels/MainMenu.cpp"
#include "Levels/VictoryScreen.cpp"
#include "math_3d.h"
#include "mesh.h"
#include "particles.h"
#include "physics.h"
#include "renderer.h"

// 5. Global State & Win32 Variables

bool keys[256] = {false};
bool isRunning = true;

// Performance and overlay toggles
bool limitFps = false;     // CPU sleep limiter (off by default)
bool vsyncEnabled = true;  // VSync enabled by default
bool showHUD = true;       // HUD display toggle

// Camera configuration
struct Camera {
  float theta = M_PI / 4.0f; // Orbital angle horizontal
  float phi = M_PI / 3.0f;   // Orbital angle vertical
  float radius = 12.0f;      // Orbital distance
  Vec3 target = Vec3(0, 0, 0);

  // Mouse drag controls
  bool isDragging = false;
  POINT lastMousePos;
} camera;

enum RenderMode { SOLID_RED, SOLID_GREEN, SOLID_BLUE, RAINBOW, WIREFRAME };
RenderMode currentMode = SOLID_RED;
GameState currentGameState = STATE_MAIN_MENU;

// Win32 Message Handler
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_CLOSE:
    isRunning = false;
    DestroyWindow(hwnd);
    return 0;
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  case WM_KEYDOWN:
    if (wParam < 256)
      keys[wParam] = true;
    if (wParam == VK_ESCAPE)
      isRunning = false;
    if (wParam == '1')
      currentMode = SOLID_RED;
    if (wParam == '2')
      currentMode = SOLID_GREEN;
    if (wParam == '3')
      currentMode = SOLID_BLUE;
    if (wParam == '4')
      currentMode = RAINBOW;
    if (wParam == '5')
      currentMode = WIREFRAME;
    if (wParam == 'V') {
      vsyncEnabled = !vsyncEnabled;
      if (wglSwapIntervalEXT) {
        wglSwapIntervalEXT(vsyncEnabled ? 1 : 0);
      }
    }
    if (wParam == 'F') {
      limitFps = !limitFps;
    }
    if (wParam == 'H') {
      showHUD = !showHUD;
    }
    return 0;
  case WM_KEYUP:
    if (wParam < 256)
      keys[wParam] = false;
    return 0;
  case WM_LBUTTONDOWN:
    camera.isDragging = true;
    camera.lastMousePos.x = LOWORD(lParam);
    camera.lastMousePos.y = HIWORD(lParam);
    SetCapture(hwnd);
    return 0;
  case WM_LBUTTONUP:
    camera.isDragging = false;
    ReleaseCapture();
    return 0;
  case WM_MOUSEMOVE:
    if (camera.isDragging) {
      int x = LOWORD(lParam);
      int y = HIWORD(lParam);
      int dx = x - camera.lastMousePos.x;
      int dy = y - camera.lastMousePos.y;

      camera.theta -= dx * 0.005f;
      camera.phi -= dy * 0.005f;

      // Clamp phi to avoid flipping camera over the poles
      camera.phi = std::max(0.05f, std::min(M_PI / 2.0f - 0.02f, camera.phi));

      camera.lastMousePos.x = x;
      camera.lastMousePos.y = y;
    }
    return 0;
  case WM_MOUSEWHEEL: {
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    camera.radius -= (delta / 120.0f) * 0.8f;
    camera.radius = std::max(3.0f, std::min(30.0f, camera.radius));
    return 0;
  }
  }
  return DefWindowProc(hwnd, msg, wParam, lParam);
}

struct Level {
  std::wstring name;
  Vec3 startPos;
  std::vector<Platform> platforms;
  Vec3 goalPos;
  Vec3 goalSize;
};

std::vector<Level> allLevels = {
  // Level 1: Original Course
  {
    L"Level 1: The Ascending Steps",
    Vec3(0.0f, 2.0f, 0.0f),
    {
      {Vec3(0.0f, 0.5f, 0.0f), Vec3(3.0f, 0.5f, 3.0f), Vec3(0.3f, 0.3f, 0.3f)}, // Start platform
      {Vec3(0.0f, 2.0f, -7.0f), Vec3(1.5f, 0.4f, 1.5f), Vec3(0.8f, 0.2f, 0.2f)}, // Jump 1
      {Vec3(5.0f, 3.5f, -12.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.2f, 0.8f, 0.2f)}, // Jump 2
      {Vec3(0.0f, 5.0f, -18.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.2f, 0.2f, 0.8f)}, // Jump 3
      {Vec3(-5.0f, 6.5f, -12.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.8f, 0.8f, 0.2f)}, // Jump 4
      {Vec3(-5.0f, 8.0f, -4.0f), Vec3(2.0f, 0.5f, 2.0f), Vec3(0.8f, 0.2f, 0.8f)} // Goal platform
    },
    Vec3(-5.0f, 8.0f, -4.0f),
    Vec3(2.0f, 0.5f, 2.0f)
  },
  // Level 2: The Spiral Ascent
  {
    L"Level 2: The Spiral Ascent",
    Vec3(0.0f, 2.0f, 12.0f),
    {
      {Vec3(0.0f, 0.5f, 12.0f), Vec3(2.5f, 0.5f, 2.5f), Vec3(0.3f, 0.3f, 0.3f)}, // Start platform
      {Vec3(6.0f, 1.8f, 12.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.9f, 0.1f, 0.4f)}, // Jump 1
      {Vec3(10.0f, 3.0f, 6.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.9f, 0.5f, 0.1f)}, // Jump 2
      {Vec3(8.0f, 4.2f, 0.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.8f, 0.8f, 0.1f)},  // Jump 3
      {Vec3(2.0f, 5.4f, -4.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.2f, 0.8f, 0.2f)}, // Jump 4
      {Vec3(-4.0f, 6.6f, -4.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.1f, 0.7f, 0.8f)}, // Jump 5
      {Vec3(-10.0f, 7.8f, 2.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.1f, 0.3f, 0.9f)}, // Jump 6
      {Vec3(-8.0f, 9.0f, 8.0f), Vec3(1.2f, 0.4f, 1.2f), Vec3(0.6f, 0.1f, 0.8f)},  // Jump 7
      {Vec3(0.0f, 10.2f, 5.0f), Vec3(2.0f, 0.5f, 2.0f), Vec3(0.9f, 0.1f, 0.9f)}  // Goal platform
    },
    Vec3(0.0f, 10.2f, 5.0f),
    Vec3(2.0f, 0.5f, 2.0f)
  }
};

void loadLevel(int index, BallPhysics &ball, std::vector<Platform> &platforms, bool &timerStarted, float &gameTimer, bool &gameWon) {
  timerStarted = false;
  gameTimer = 0.0f;
  gameWon = false;

  platforms = allLevels[index].platforms;
  ball.pos = allLevels[index].startPos;
  ball.vel = Vec3(0, 0, 0);
}

// Entry Point / Main Loop
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
  // Set scheduler resolution to 1ms for precise Sleep() calls
  timeBeginPeriod(1);

  const int renderWidth = 1280;
  const int renderHeight = 720;

  // 1. Register Window Class
  WNDCLASS wc = {};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = L"3DEngineWindowClass";
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);

  if (!RegisterClass(&wc)) {
    MessageBox(NULL, L"Window Registration Failed!", L"Error!",
               MB_ICONEXCLAMATION | MB_OK);
    timeEndPeriod(1);
    return 0;
  }

  // Adjust window rect to ensure client area is exactly 1280x720
  RECT wr = {0, 0, renderWidth, renderHeight};
  AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

  // 2. Create Window
  HWND hwnd = CreateWindowEx(0, wc.lpszClassName, L"3D Engine (C++)",
                             WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME &
                                 ~WS_MAXIMIZEBOX, // Disable resizing to keep
                                                  // simple pixelbuffer mapping
                             CW_USEDEFAULT, CW_USEDEFAULT, wr.right - wr.left,
                             wr.bottom - wr.top, NULL, NULL, hInstance, NULL);

  if (hwnd == NULL) {
    MessageBox(NULL, L"Window Creation Failed!", L"Error!",
               MB_ICONEXCLAMATION | MB_OK);
    timeEndPeriod(1);
    return 0;
  }

  ShowWindow(hwnd, nCmdShow);
  UpdateWindow(hwnd);

  // Create OpenGL renderer and physics states
  HDC hdcInit = GetDC(hwnd);
  Renderer renderer(renderWidth, renderHeight, hdcInit);
  if (wglSwapIntervalEXT) {
    wglSwapIntervalEXT(vsyncEnabled ? 1 : 0);
  }
  ReleaseDC(hwnd, hdcInit);
  BallPhysics ball;
  ParticleSystem particleSys;
  bool isOnGround = false;

  MainMenu mainMenu;
  VictoryScreen victoryScreen;
  int currentLevelIndex = 0;
  float totalPlayTime = 0.0f;
  float gameTimer = 0.0f;
  bool timerStarted = false;
  bool gameWon = false;

  std::vector<Platform> platforms;
  loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);

  // Create meshes
  Mesh redBallMesh =
      createSphere(ball.radius, 16, 24, Vec3(0.95f, 0.15f, 0.15f));
  Mesh greenBallMesh =
      createSphere(ball.radius, 16, 24, Vec3(0.15f, 0.85f, 0.15f));
  Mesh blueBallMesh =
      createSphere(ball.radius, 16, 24, Vec3(0.15f, 0.45f, 0.95f));
  Mesh rainbowBallMesh;
  Mesh cubeMesh = createCubeMesh(1.0f, Vec3(1.0f, 1.0f, 1.0f));
  // Generate rainbow colors per vertex
  {
    rainbowBallMesh = createSphere(ball.radius, 16, 24, Vec3(1, 1, 1));
    for (size_t i = 0; i < rainbowBallMesh.vertices.size(); ++i) {
      float normY = (rainbowBallMesh.vertices[i].pos.y + ball.radius) /
                    (2.0f * ball.radius);
      float angle = normY * 2.0f * M_PI;
      rainbowBallMesh.vertices[i].color =
          Vec3(0.5f + 0.5f * sinf(angle),
               0.5f + 0.5f * sinf(angle + 2.0f * M_PI / 3.0f),
               0.5f + 0.5f * sinf(angle + 4.0f * M_PI / 3.0f));
    }
  }
  Mesh shadowMesh = createShadowMesh(ball.radius);

  // Upload meshes to GPU
  MeshGPU redBallGPU = renderer.uploadMesh(redBallMesh);
  MeshGPU greenBallGPU = renderer.uploadMesh(greenBallMesh);
  MeshGPU blueBallGPU = renderer.uploadMesh(blueBallMesh);
  MeshGPU rainbowBallGPU = renderer.uploadMesh(rainbowBallMesh);
  MeshGPU cubeGPU = renderer.uploadMesh(cubeMesh);
  MeshGPU shadowGPU = renderer.uploadMesh(shadowMesh);

  // Setup BITMAPINFO for blitting
  BITMAPINFO bmi = {};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = renderWidth;
  bmi.bmiHeader.biHeight =
      -renderHeight; // Negative height = top-down row ordering
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  bmi.bmiHeader.biSizeImage = 0;
  bmi.bmiHeader.biXPelsPerMeter = 0;
  bmi.bmiHeader.biYPelsPerMeter = 0;
  bmi.bmiHeader.biClrUsed = 0;
  bmi.bmiHeader.biClrImportant = 0;

  // Light direction pointing downwards and to the front-right
  Vec3 lightDir = Vec3(1.0f, 2.0f, 1.0f).normalize();

  // High performance timers
  auto prevTime = std::chrono::high_resolution_clock::now();
  double accumulator = 0.0;
  const double targetDt = 1.0 / 60.0; // Fixed physics step

  int frameCount = 0;
  double fpsTimer = 0.0;
  int currentFps = 0;

  // Frame rate limiting: keep track of execution time
  while (isRunning) {
    // Message Loop
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }

    // Timing
    auto currTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = currTime - prevTime;
    prevTime = currTime;
    double frameTime = elapsed.count();
    if (frameTime > 0.25)
      frameTime = 0.25; // Clamp long frames

    if (currentGameState == STATE_MAIN_MENU) {
      if (keys[VK_RETURN]) {
        currentGameState = STATE_PLAYING;
        currentLevelIndex = 0;
        totalPlayTime = 0.0f;
        loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);
        keys[VK_RETURN] = false;
      }

      HDC hdc = GetDC(hwnd);
      mainMenu.render(hdc, renderWidth, renderHeight);
      ReleaseDC(hwnd, hdc);

      auto frameEndTime = std::chrono::high_resolution_clock::now();
      std::chrono::duration<double> frameDuration = frameEndTime - currTime;
      double frameExecutionTime = frameDuration.count();
      double sleepTarget = (1.0 / 60.0) - frameExecutionTime;
      if (sleepTarget > 0.0) {
        Sleep((DWORD)(sleepTarget * 1000.0));
      }
      continue;
    }

    if (currentGameState == STATE_VICTORY) {
      if (keys[VK_RETURN]) {
        currentGameState = STATE_MAIN_MENU;
        keys[VK_RETURN] = false;
      }

      HDC hdc = GetDC(hwnd);
      victoryScreen.render(hdc, renderWidth, renderHeight, totalPlayTime);
      ReleaseDC(hwnd, hdc);

      auto frameEndTime = std::chrono::high_resolution_clock::now();
      std::chrono::duration<double> frameDuration = frameEndTime - currTime;
      double frameExecutionTime = frameDuration.count();
      double sleepTarget = (1.0 / 60.0) - frameExecutionTime;
      if (sleepTarget > 0.0) {
        Sleep((DWORD)(sleepTarget * 1000.0));
      }
      continue;
    }

    accumulator += frameTime;
    fpsTimer += frameTime;
    frameCount++;

    if (fpsTimer >= 1.0) {
      currentFps = frameCount;
      frameCount = 0;
      fpsTimer -= 1.0;
    }

    // Physics Updates (fixed timestep accumulator)
    bool bouncedThisFrame = false;
    Vec3 prevVel = ball.vel;

    while (accumulator >= targetDt) {
      // Horizontal force controls relative to camera view
      float camX = camera.radius * sinf(camera.phi) * sinf(camera.theta);
      float camZ = camera.radius * sinf(camera.phi) * cosf(camera.theta);
      Vec3 camDir =
          (ball.pos - Vec3(ball.pos.x + camX, ball.pos.y, ball.pos.z + camZ));
      camDir.y = 0;
      camDir = camDir.normalize();
      Vec3 camRight = camDir.cross(Vec3(0, 1, 0)).normalize();

      Vec3 forceInput(0, 0, 0);
      float rollSpeed = 22.0f;
      if (keys['W'] || keys[VK_UP])
        forceInput += camDir * rollSpeed;
      if (keys['S'] || keys[VK_DOWN])
        forceInput -= camDir * rollSpeed;
      if (keys['A'] || keys[VK_LEFT])
        forceInput -= camRight * rollSpeed;
      if (keys['D'] || keys[VK_RIGHT])
        forceInput += camRight * rollSpeed;

      // Spacebar JUMP
      if (keys[VK_SPACE] && isOnGround) {
        ball.vel.y = 6.8f;
        // Emit jump burst particles
        for (int i = 0; i < 15; ++i) {
          float angle = (i / 15.0f) * 2.0f * M_PI;
          float speed = 2.0f + ((float)rand() / RAND_MAX) * 1.5f;
          Vec3 pVel(cosf(angle) * speed,
                    0.2f + ((float)rand() / RAND_MAX) * 1.0f,
                    sinf(angle) * speed);
          particleSys.emit(
              Vec3(ball.pos.x, ball.pos.y - ball.radius, ball.pos.z), pVel,
              0x00FFFF, 0.6f + ((float)rand() / RAND_MAX) * 0.4f);
        }
      }

      // Update physics
      isOnGround = false;
      ball.update((float)targetDt, forceInput, platforms, isOnGround);

      // Roll particle emissions
      if (isOnGround && ball.vel.length() > 0.5f) {
        if (rand() % 6 == 0) {
          Vec3 rollOffset = Vec3(((float)rand() / RAND_MAX - 0.5f) * 0.3f, 0,
                                 ((float)rand() / RAND_MAX - 0.5f) * 0.3f);
          Vec3 pVel = ball.vel * -0.4f + Vec3(0, 0.5f, 0);
          particleSys.emit(ball.pos - Vec3(0, ball.radius, 0) + rollOffset,
                           pVel, 0x00D0FF, 0.4f);
        }
      }

      // Detect bounce event
      if (prevVel.y < -1.0f && ball.vel.y > 0) {
        bouncedThisFrame = true;
      }

      particleSys.update((float)targetDt);
      accumulator -= targetDt;
    }

    // Spawn particles on impact/bounce
    if (bouncedThisFrame) {
      float impactForce = std::abs(prevVel.y);
      int pCount = std::min(20, (int)(impactForce * 2));
      for (int i = 0; i < pCount; ++i) {
        float angle = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        float dist = ((float)rand() / RAND_MAX) * 0.8f;
        float speed = 1.0f + ((float)rand() / RAND_MAX) * impactForce * 0.3f;
        Vec3 pPos =
            Vec3(ball.pos.x + cosf(angle) * dist, ball.pos.y - ball.radius,
                 ball.pos.z + sinf(angle) * dist);
        Vec3 pVel(cosf(angle) * speed,
                  0.1f + ((float)rand() / RAND_MAX) * impactForce * 0.4f,
                  sinf(angle) * speed);
        particleSys.emit(pPos, pVel, 0xFF9900,
                         0.5f + ((float)rand() / RAND_MAX) * 0.4f);
      }
    }

    // 3. Clear Buffers
    renderer.clear(0x111118);

    // 4. Calculate Camera eye position from spherical coordinates
    float camX = camera.radius * sinf(camera.phi) * sinf(camera.theta);
    float camY = camera.radius * cosf(camera.phi);
    float camZ = camera.radius * sinf(camera.phi) * cosf(camera.theta);

    // Follow the ball smoothly with camera target
    camera.target = ball.pos * 0.2f + camera.target * 0.8f;
    Vec3 camEye = camera.target + Vec3(camX, camY, camZ);

    // Setup matrices
    Mat4 view = Mat4::lookAt(camEye, camera.target, Vec3(0, 1, 0));
    Mat4 proj = Mat4::perspective(
        45.0f * M_PI / 180.0f, (float)renderWidth / renderHeight, 0.1f, 100.0f);

    // Render Ground Grid (cyan lines with depth fog)
    renderer.renderGrid(20.0f, 1.0f, view, proj, 4.0f, 25.0f, 0x00ECEF);

    // Render shadow directly on the ground plane (y=0.002) below the ball
    Mat4 shadowWorld = Mat4::translation(Vec3(ball.pos.x, 0.002f, ball.pos.z));
    renderer.renderMesh(shadowMesh, shadowGPU, shadowWorld, view, proj, lightDir, camEye,
                        true, ball.pos.y - ball.radius, false);

    // Choose ball mesh based on mode
    Mesh *activeBall = &redBallMesh;
    MeshGPU *activeBallGPU = &redBallGPU;
    bool wireMode = false;
    if (currentMode == SOLID_RED) {
      activeBall = &redBallMesh;
      activeBallGPU = &redBallGPU;
    } else if (currentMode == SOLID_GREEN) {
      activeBall = &greenBallMesh;
      activeBallGPU = &greenBallGPU;
    } else if (currentMode == SOLID_BLUE) {
      activeBall = &blueBallMesh;
      activeBallGPU = &blueBallGPU;
    } else if (currentMode == RAINBOW) {
      activeBall = &rainbowBallMesh;
      activeBallGPU = &rainbowBallGPU;
    } else if (currentMode == WIREFRAME) {
      activeBall = &redBallMesh;
      activeBallGPU = &redBallGPU;
      wireMode = true;
    }

    // Render platforms
    for (const auto &plat : platforms) {
      Mat4 platWorld = Mat4::translation(plat.pos) * Mat4::scale(plat.size);
      renderer.renderMesh(cubeMesh, cubeGPU, platWorld, view, proj, lightDir, camEye,
                          false, 0, wireMode, plat.color);

      // Render a circular shadow directly on the ground plane below the platform
      Mat4 platShadowWorld =
          Mat4::translation(Vec3(plat.pos.x, 0.002f, plat.pos.z)) *
          Mat4::scale(Vec3(plat.size.x, 1.0f, plat.size.z));
      renderer.renderMesh(shadowMesh, shadowGPU, platShadowWorld, view, proj, lightDir,
                          camEye, true, plat.pos.y, false);
    }

    // Render particles
    particleSys.render(renderer, view, proj);

    // Render Ball
    Mat4 ballWorld = Mat4::translation(ball.pos);
    renderer.renderMesh(*activeBall, *activeBallGPU, ballWorld, view, proj, lightDir, camEye,
                        false, 0, wireMode);

    HDC hdc = GetDC(hwnd);

    if (showHUD) {
      // 5. Draw Overlay Text HUD on top using Windows GDI (onto back buffer)
      SetTextColor(hdc, RGB(0, 230, 255));
      SetBkMode(hdc, TRANSPARENT);

      // Fonts
      HFONT hFont =
          CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                     DEFAULT_PITCH | FF_MODERN, L"Consolas");
      HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

      // Status text
      std::wstringstream ws;
      ws << L"3D Engine" << std::endl;
      ws << L"-------------------------------------" << std::endl;
      ws << L"FPS      : " << currentFps << std::endl;
      ws << L"Position : X=" << std::fixed << std::setprecision(2) << ball.pos.x
         << L" Y=" << ball.pos.y << L" Z=" << ball.pos.z << std::endl;
      ws << L"Velocity : X=" << ball.vel.x << L" Y=" << ball.vel.y << L" Z="
         << ball.vel.z << std::endl;

      // Win detection: check if ball is standing on the goal platform of the current level
      const Level &currLevel = allLevels[currentLevelIndex];
      float topY = currLevel.goalPos.y + currLevel.goalSize.y;
      if (!gameWon &&
          std::abs(ball.pos.x - currLevel.goalPos.x) < currLevel.goalSize.x &&
          std::abs(ball.pos.z - currLevel.goalPos.z) < currLevel.goalSize.z &&
          ball.pos.y >= (topY + ball.radius - 0.05f) &&
          ball.pos.y <= (topY + ball.radius + 0.15f)) {
        gameWon = true;
      }

      // Start timer only when leaving the starting platform horizontally
      if (!timerStarted) {
        float startPlatX = currLevel.platforms[0].pos.x;
        float startPlatZ = currLevel.platforms[0].pos.z;
        float startPlatSizeX = currLevel.platforms[0].size.x;
        float startPlatSizeZ = currLevel.platforms[0].size.z;
        if (std::abs(ball.pos.x - startPlatX) > startPlatSizeX ||
            std::abs(ball.pos.z - startPlatZ) > startPlatSizeZ) {
          timerStarted = true;
        }
      }

      // Game timer (elapsed time)
      if (timerStarted && !gameWon) {
        gameTimer += (float)frameTime;
      }

      // Restart game with R key
      if (keys['R']) {
        loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);
        keys['R'] = false; // consume key
      }

      ws << L"Level    : " << currLevel.name << std::endl;
      ws << L"Timer    : " << std::fixed << std::setprecision(2) << gameTimer
         << L"s" << std::endl;

      if (gameWon) {
        if (currentLevelIndex < (int)allLevels.size() - 1) {
          ws << L"GAME STATUS: Level Clear! Press ENTER to go to Level " << (currentLevelIndex + 2) << L"!" << std::endl;
          if (keys[VK_RETURN]) {
            totalPlayTime += gameTimer;
            currentLevelIndex++;
            loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);
            keys[VK_RETURN] = false; // consume key
          }
        } else {
          ws << L"GAME STATUS: Course Clear! Press ENTER for Stats!" << std::endl;
          if (keys[VK_RETURN]) {
            totalPlayTime += gameTimer;
            currentGameState = STATE_VICTORY;
            keys[VK_RETURN] = false; // consume key
          }
        }
      } else {
        ws << L"GAME STATUS: Reach the purple platform!" << std::endl;
      }

      ws << L"Renderer : "
         << (wireMode ? L"Wireframe"
                      : (currentMode == RAINBOW ? L"Solid Rainbow"
                                                 : L"Solid Phong Shaded"))
         << std::endl;
      ws << L"VSync (V): " << (vsyncEnabled ? L"ON" : L"OFF") << std::endl;
      ws << L"Limiter(F): " << (limitFps ? L"ON" : L"OFF") << std::endl;
      ws << L"-------------------------------------" << std::endl;
      ws << L"CONTROLS:" << std::endl;
      ws << L"Roll ball      : W,A,S,D or Arrow keys" << std::endl;
      ws << L"Jump           : SPACEBAR" << std::endl;
      ws << L"Rotate Camera  : Drag LEFT MOUSE BUTTON" << std::endl;
      ws << L"Zoom Camera    : Scroll MOUSE WHEEL" << std::endl;
      ws << L"Change Style   : Press keys 1, 2, 3, 4, 5" << std::endl;
      ws << L"VSync Toggle   : Press V" << std::endl;
      ws << L"Limiter Toggle : Press F" << std::endl;
      ws << L"HUD Toggle     : Press H" << std::endl;
      ws << L"Exit           : Press ESC" << std::endl;
      ws << L"Restart        : Press R" << std::endl;

      std::wstring line;
      int yOffset = 15;
      while (std::getline(ws, line)) {
        TextOut(hdc, 20, yOffset, line.c_str(), (int)line.length());
        yOffset += 18;
      }

      // Clean up GDI font
      SelectObject(hdc, hOldFont);
      DeleteObject(hFont);
    } else {
      // Fallback game state logic when HUD is off
      const Level &currLevel = allLevels[currentLevelIndex];
      float topY = currLevel.goalPos.y + currLevel.goalSize.y;
      if (!gameWon &&
          std::abs(ball.pos.x - currLevel.goalPos.x) < currLevel.goalSize.x &&
          std::abs(ball.pos.z - currLevel.goalPos.z) < currLevel.goalSize.z &&
          ball.pos.y >= (topY + ball.radius - 0.05f) &&
          ball.pos.y <= (topY + ball.radius + 0.15f)) {
        gameWon = true;
      }

      if (!timerStarted) {
        float startPlatX = currLevel.platforms[0].pos.x;
        float startPlatZ = currLevel.platforms[0].pos.z;
        float startPlatSizeX = currLevel.platforms[0].size.x;
        float startPlatSizeZ = currLevel.platforms[0].size.z;
        if (std::abs(ball.pos.x - startPlatX) > startPlatSizeX ||
            std::abs(ball.pos.z - startPlatZ) > startPlatSizeZ) {
          timerStarted = true;
        }
      }

      if (timerStarted && !gameWon) {
        gameTimer += (float)frameTime;
      }

      if (keys['R']) {
        loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);
        keys['R'] = false;
      }

      if (gameWon) {
        if (currentLevelIndex < (int)allLevels.size() - 1) {
          if (keys[VK_RETURN]) {
            totalPlayTime += gameTimer;
            currentLevelIndex++;
            loadLevel(currentLevelIndex, ball, platforms, timerStarted, gameTimer, gameWon);
            keys[VK_RETURN] = false;
          }
        } else {
          if (keys[VK_RETURN]) {
            totalPlayTime += gameTimer;
            currentGameState = STATE_VICTORY;
            keys[VK_RETURN] = false;
          }
        }
      }
    }

    // 6. Present combined render buffers
    renderer.swapBuffers(hdc);
    ReleaseDC(hwnd, hdc);

    // Frame rate limiter
    if (limitFps) {
      auto frameEndTime = std::chrono::high_resolution_clock::now();
      std::chrono::duration<double> frameDuration = frameEndTime - currTime;
      double frameExecutionTime = frameDuration.count();
      double sleepTarget = (1.0 / 60.0) - frameExecutionTime;
      if (sleepTarget > 0.0) {
        Sleep((DWORD)(sleepTarget * 1000.0));
      }
    }
  }

  // Destroy GPU meshes
  renderer.destroyMesh(redBallGPU);
  renderer.destroyMesh(greenBallGPU);
  renderer.destroyMesh(blueBallGPU);
  renderer.destroyMesh(rainbowBallGPU);
  renderer.destroyMesh(cubeGPU);
  renderer.destroyMesh(shadowGPU);

  // Restore scheduler resolution
  timeEndPeriod(1);

  return 0;
}
