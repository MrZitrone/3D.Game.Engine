#pragma once
#include <string>
#include <windows.h>

// Global tracking for where the player is in the application
enum GameState { STATE_MAIN_MENU, STATE_PLAYING, STATE_VICTORY };

class MainMenu {
public:
  // Draws a beautiful retro-themed menu screen using GDI text
  void render(HDC hdc, int width, int height) {
    // Deep space dark blue background
    HBRUSH hBrush = CreateSolidBrush(RGB(10, 10, 18));
    RECT rect = {0, 0, width, height};
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);

    // Title Font Setup
    HFONT hTitleFont =
        CreateFont(54, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                   DEFAULT_PITCH | FF_MODERN, L"Consolas");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);

    SetTextColor(hdc, RGB(0, 230, 255)); // Neon Cyan
    SetBkMode(hdc, TRANSPARENT);

    // Render Title Center-ish
    std::wstring title = L"3D BALL ROLLER";
    TextOut(hdc, (width / 2) - 180, (height / 2) - 120, title.c_str(),
            (int)title.length());

    // Instructions Font Setup
    HFONT hSubFont =
        CreateFont(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                   DEFAULT_PITCH | FF_MODERN, L"Consolas");
    SelectObject(hdc, hSubFont);

    SetTextColor(hdc, RGB(255, 255, 255));
    std::wstring prompt = L"Press ENTER to Start Journey";
    TextOut(hdc, (width / 2) - 160, (height / 2) + 20, prompt.c_str(),
            (int)prompt.length());

    SetTextColor(hdc, RGB(150, 150, 150));
    std::wstring exitPrompt = L"Press ESC to Close Application";
    TextOut(hdc, (width / 2) - 165, (height / 2) + 60, exitPrompt.c_str(),
            (int)exitPrompt.length());

    SetTextColor(hdc, RGB(255, 0, 0));
    std::wstring crashPrompt = L"Open Black Hole simulation... (B)";
    TextOut(hdc, (width / 2) - 165, (height / 2) + 100, crashPrompt.c_str(),
            (int)crashPrompt.length());

    // Cleanup GDI objects
    SelectObject(hdc, hOldFont);
    DeleteObject(hTitleFont);
    DeleteObject(hSubFont);
  }
};
