#pragma once
#pragma once
#include <Windows.h>
#include <string>

class CCombinationWindow
{
public:
    CCombinationWindow();
    ~CCombinationWindow();

    BOOL Create(HWND hwndParent);
    void ShowText(const WCHAR* text, POINT pt);
    void Hide();

private:
    HWND m_hwnd;
    HFONT m_hFont;
    std::wstring m_text;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    void OnPaint();
};