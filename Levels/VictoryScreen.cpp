#pragma once
#include <string>
#include <windows.h>
#include <sstream>
#include <iomanip>

class VictoryScreen {
public:
  void render(HDC hdc, int width, int height, float totalTime) {
    // Deep space dark green/blue background
    HBRUSH hBrush = CreateSolidBrush(RGB(10, 18, 12));
    RECT rect = {0, 0, width, height};
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);

    // Title Font Setup
    HFONT hTitleFont =
        CreateFont(54, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                   DEFAULT_PITCH | FF_MODERN, L"Consolas");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);

    SetTextColor(hdc, RGB(255, 215, 0)); // Golden Yellow
    SetBkMode(hdc, TRANSPARENT);

    // Render Victory Title
    std::wstring title = L"VICTORY!";
    TextOut(hdc, (width / 2) - 110, (height / 2) - 140, title.c_str(),
            (int)title.length());

    // Subtitle Font Setup
    HFONT hSubFont =
        CreateFont(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                   DEFAULT_PITCH | FF_MODERN, L"Consolas");
    SelectObject(hdc, hSubFont);

    SetTextColor(hdc, RGB(255, 255, 255));
    std::wstring subtitle = L"You have conquered the 3D Ball Roller!";
    TextOut(hdc, (width / 2) - 220, (height / 2) - 40, subtitle.c_str(),
            (int)subtitle.length());

    // Stats
    std::wstringstream ws;
    ws << L"Total Time: " << std::fixed << std::setprecision(2) << totalTime << L" seconds";
    std::wstring statsStr = ws.str();
    SetTextColor(hdc, RGB(0, 230, 255)); // Neon Cyan
    TextOut(hdc, (width / 2) - 150, (height / 2) + 20, statsStr.c_str(),
            (int)statsStr.length());

    // Exit prompt
    SetTextColor(hdc, RGB(150, 150, 150));
    std::wstring prompt = L"Press ENTER to Return to Main Menu";
    TextOut(hdc, (width / 2) - 200, (height / 2) + 100, prompt.c_str(),
            (int)prompt.length());

    // Cleanup GDI objects
    SelectObject(hdc, hOldFont);
    DeleteObject(hTitleFont);
    DeleteObject(hSubFont);
  }
};
