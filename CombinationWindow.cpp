#include "CombinationWindow.h"
#include <windowsx.h>

CCombinationWindow::CCombinationWindow()
{
    m_hwnd = NULL;
    m_hFont = NULL;
}

CCombinationWindow::~CCombinationWindow()
{
    if (m_hFont) DeleteObject(m_hFont);
    if (m_hwnd) DestroyWindow(m_hwnd);
}

BOOL CCombinationWindow::Create(HWND hwndParent)
{
    WNDCLASSEX wcex = { 0 };
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = GetModuleHandle(NULL);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = NULL; //(HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"BiaoYinCombinationWindow";

    RegisterClassEx(&wcex);

    m_hwnd = CreateWindowEx(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        L"BiaoYinCombinationWindow",
        NULL,
        WS_POPUP,
        0, 0, 200, 50,
        hwndParent,
        NULL,
        GetModuleHandle(NULL),
        this
    );

    if (m_hwnd)
    {
        SetLayeredWindowAttributes(m_hwnd, 0, 235, LWA_ALPHA);

        // 加载您的字体
        m_hFont = CreateFont(
            24, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            L"hanyubiaoyinzifu"  // 您的字体名
        );
    }

    return m_hwnd != NULL;
}

void CCombinationWindow::ShowText(const WCHAR* text, POINT pt)
{
    if (!m_hwnd) return;

    m_text = text;

    // 计算窗口大小
    HDC hdc = GetDC(m_hwnd);
    HFONT oldFont = (HFONT)SelectObject(hdc, m_hFont);
    SIZE size;
    GetTextExtentPoint32(hdc, text, (int)wcslen(text), &size);
    SelectObject(hdc, oldFont);
    ReleaseDC(m_hwnd, hdc);

    int width = size.cx + 20;
    int height = size.cy + 10;

    // 防止超出屏幕
    RECT rcWork;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &rcWork, 0);

    int x = pt.x;
    int y = pt.y;  // ← 直接用传入的 y 坐标

    // 边界检查
    if (y < rcWork.top) y = rcWork.top;
    if (y + height > rcWork.bottom) y = rcWork.bottom - height;
    if (x + width > rcWork.right) x = rcWork.right - width;
    if (x < rcWork.left) x = rcWork.left;

    SetWindowPos(m_hwnd, HWND_TOPMOST, x, y, width, height,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);

    InvalidateRect(m_hwnd, NULL, TRUE);
}
void CCombinationWindow::Hide()
{
    if (m_hwnd) ShowWindow(m_hwnd, SW_HIDE);
    m_text.clear();
}

LRESULT CALLBACK CCombinationWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    CCombinationWindow* pThis = NULL;

    if (msg == WM_CREATE)
    {
        CREATESTRUCT* pcs = (CREATESTRUCT*)lp;
        pThis = (CCombinationWindow*)pcs->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
    }
    else
    {
        pThis = (CCombinationWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (pThis)
    {
        switch (msg)
        {
        case WM_PAINT:
            pThis->OnPaint();
            return 0;
        }
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

void CCombinationWindow::OnPaint()
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(m_hwnd, &ps);

    RECT rc;
    GetClientRect(m_hwnd, &rc);

    // 背景
    FillRect(hdc, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));

    // 绘制文本（私有区字符）
    if (!m_text.empty())
    {
        HFONT oldFont = (HFONT)SelectObject(hdc, m_hFont);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));

        DrawText(hdc, m_text.c_str(), -1, &rc,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
    }

    EndPaint(m_hwnd, &ps);
}