// main.cpp - 窗口创建与消息循环
#include "app.h"
#include "resource.h"
#include <commctrl.h>

static App* g_app = NULL;
static HBRUSH g_editBrush = NULL;

static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    App* a = g_app;
    switch (msg) {
        case WM_SIZE:
            if (a) a->OnSize(LOWORD(lp), HIWORD(lp));
            return 0;
        case WM_PAINT:
            if (a) a->OnPaint();
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEMOVE:
            if (a) a->OnMouseMove((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));
            return 0;
        case WM_LBUTTONDOWN:
            if (a) a->OnLButtonDown((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));
            return 0;
        case WM_LBUTTONUP:
            if (a) a->OnLButtonUp((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));
            return 0;
        case WM_MOUSELEAVE:
            if (a) a->OnMouseLeave();
            return 0;
        case WM_MOUSEWHEEL:
            if (a) {
                POINT p;
                p.x = (int)(short)LOWORD(lp);
                p.y = (int)(short)HIWORD(lp);
                ScreenToClient(h, &p);
                a->OnMouseWheel((int)(short)HIWORD(wp), p.x, p.y);
            }
            return 0;
        case WM_KEYDOWN:
            if (a) a->OnKey((int)wp);
            return 0;
        case WM_COMMAND: {
            if (a) {
                HWND ctl = (HWND)lp;
                int code = HIWORD(wp);
                for (int k = 1; k < EK_COUNT; ++k) {
                    if (ctl != NULL && ctl == a->hEdit[k]) {
                        if (code == EN_CHANGE) a->OnEditChange((EditKind)k);
                        else if (code == EN_KILLFOCUS) {
                            if (a->activeEdit == (EditKind)k) {
                                a->CommitEdit();
                                ShowWindow(a->hEdit[k], SW_HIDE);
                                a->activeEdit = EK_NONE;
                                InvalidateRect(h, NULL, FALSE);
                            }
                        }
                        break;
                    }
                }
            }
            return 0;
        }
        case WM_CTLCOLOREDIT: {
            HDC dc = (HDC)wp;
            SetTextColor(dc, RGB(18, 18, 18));
            SetBkColor(dc, RGB(255, 255, 255));
            if (!g_editBrush) g_editBrush = CreateSolidBrush(RGB(255, 255, 255));
            return (LRESULT)g_editBrush;
        }
        case WM_SETFOCUS:
            if (a) InvalidateRect(h, NULL, FALSE);
            return 0;
        case WM_ACTIVATE:
            if (a) a->OnAppActivate(LOWORD(wp) != WA_INACTIVE);
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = (MINMAXINFO*)lp;
            // 最小尺寸按系统 DPI 缩放（逻辑 1180x740）
            HDC sdc = GetDC(NULL);
            int dpiX = GetDeviceCaps(sdc, LOGPIXELSX);
            ReleaseDC(NULL, sdc);
            float ds = dpiX > 0 ? (float)dpiX / 96.0f : 1.0f;
            if (ds < 1.0f) ds = 1.0f;
            mmi->ptMinTrackSize.x = (LONG)(1180.0f * ds);
            mmi->ptMinTrackSize.y = (LONG)(740.0f * ds);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    {
        typedef BOOL (WINAPI *PFN_DPI)(void);
        PFN_DPI fn = (PFN_DPI)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDPIAware");
        if (fn) fn();
    }

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &gsi, NULL) != Gdiplus::Ok) return 1;

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    // 程序图标（app.ico 内嵌资源，尺寸按系统 DPI 选取）
    int cxBig = GetSystemMetrics(SM_CXICON), cyBig = GetSystemMetrics(SM_CYICON);
    int cxSmall = GetSystemMetrics(SM_CXSMICON), cySmall = GetSystemMetrics(SM_CYSMICON);
    HICON hIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, cxBig > 0 ? cxBig : 32, cyBig > 0 ? cyBig : 32, LR_DEFAULTCOLOR);
    HICON hIconSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, cxSmall > 0 ? cxSmall : 16, cySmall > 0 ? cySmall : 16, LR_DEFAULTCOLOR);
    wc.hIcon = hIconBig ? hIconBig : LoadIconW(NULL, IDI_APPLICATION);
    wc.hIconSm = hIconSmall ? hIconSmall : NULL;
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"KaoyanDeskMainWnd";
    RegisterClassExW(&wc);

    // 按系统 DPI 缩放初始窗口：逻辑 1180x740（与界面缩放基准一致），且不超过桌面工作区
    HDC sdc = GetDC(NULL);
    int dpiX = GetDeviceCaps(sdc, LOGPIXELSX);
    ReleaseDC(NULL, sdc);
    float ds = dpiX > 0 ? (float)dpiX / 96.0f : 1.0f;
    if (ds < 1.0f) ds = 1.0f;

    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int waW = wa.right - wa.left, waH = wa.bottom - wa.top;
    if (waW < 200) { waW = GetSystemMetrics(SM_CXSCREEN); wa.left = 0; }
    if (waH < 200) { waH = GetSystemMetrics(SM_CYSCREEN); wa.top = 0; }

    RECT rc;
    rc.left = 0; rc.top = 0;
    rc.right = (LONG)(1180.0f * ds + 0.5f);
    rc.bottom = (LONG)(740.0f * ds + 0.5f);
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
    int maxW = waW - 24, maxH = waH - 24;
    if (ww > maxW) ww = maxW;
    if (wh > maxH) wh = maxH;
    if (ww < 320) ww = 320;
    if (wh < 240) wh = 240;
    int px = wa.left + (waW - ww) / 2;
    int py = wa.top + (waH - wh) / 2;

    HWND h = CreateWindowExW(0, wc.lpszClassName, L"侨の小窝 · 考研学习助手",
        WS_OVERLAPPEDWINDOW, px, py, ww, wh, NULL, NULL, hInst, NULL);
    if (!h) {
        Gdiplus::GdiplusShutdown(token);
        return 1;
    }

    // 任务栏按钮与窗口标题栏分别使用大图标 / 小图标
    if (hIconBig) SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);
    if (hIconSmall) SendMessageW(h, WM_SETICON, ICON_SMALL, (LPARAM)hIconSmall);

    App app;
    g_app = &app;
    app.hInst = hInst;
    app.Init(h);
    ShowWindow(h, nCmdShow ? nCmdShow : SW_SHOW);
    UpdateWindow(h);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_app = NULL;
    app.Shutdown();
    if (g_editBrush) { DeleteObject(g_editBrush); g_editBrush = NULL; }
    if (hIconBig) DestroyIcon(hIconBig);
    if (hIconSmall) DestroyIcon(hIconSmall);
    Gdiplus::GdiplusShutdown(token);
    return 0;
}
