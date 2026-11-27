/*
 * Polling Rate Test - Fare ve klavye rapor hizi (Hz) olcer, 8000 Hz destekli.
 * Tek exe olarak derlenen Win32 uygulamasi. Ek DLL / runtime gerektirmez (statik CRT).
 *
 * Olcum: Raw Input (WM_INPUT + GetRawInputBuffer), yuksek oncelikli ayri
 * bir is parcaciginda. Her 100 ms'lik pencerede gelen HID rapor sayisi
 * QueryPerformanceCounter ile olculen sureye bolunur.
 *
 * Cihaz tespiti: HID uretici / urun dizgileri (HidD_Get*String),
 * VID/PID, Windows'un "bus reported" aciklamasi ve VID uretici tablosu.
 *
 * main.c: giris noktasi, pencere ve mesaj dongusu / entry point, window, message loop
 */
#include "app.h"

/* ---------- paylasilan durum / shared state ---------- */
Dev g_dev[MAXDEV];
int g_ndev = 0;
CRITICAL_SECTION g_cs;
volatile LONG g_paused = 0;
volatile LONG g_kbActive = 0;   /* klavye sekmesi acik mi */
int g_tab = 0;                  /* 0 = fare, 1 = klavye */
int g_selT[2] = {-1, -1}, g_lockedT[2] = {0, 0};
RECT g_rcTab[2];
DWORD g_inputTid = 0;
HANDLE g_inputThread = NULL;
HINSTANCE g_inst;
HWND g_hwnd;
Dev g_snap[MAXDEV];
int g_nsnap = 0;
int g_dpi = 96;
RECT g_rcPause, g_rcReset, g_rcAuto;
RECT g_rcRows[MAXDEV];
int g_rowDev[MAXDEV];
int g_nrows = 0;
HFONT fTitle, fName, fSmall, fLabel, fBig, fMid, fTable, fTableB, fVerdict;
static HDC g_memDC = NULL;
static HBITMAP g_memBmp = NULL, g_oldBmp = NULL;
static int g_memW = 0, g_memH = 0;

/* ======================================================================
 *  Pencere
 * ====================================================================== */
static void ResetStats(void) {
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_ndev; i++) {
        g_dev[i].head = g_dev[i].len = 0;
        g_dev[i].total = 0;
        g_dev[i].lastRate = 0;
        g_dev[i].lastActive = 0;
        g_dev[i].kbEvents = g_dev[i].kbSame = 0;
        g_dev[i].ivHead = g_dev[i].ivLen = 0;
        g_dev[i].lastQpc = 0;
    }
    LeaveCriticalSection(&g_cs);
}

static HICON MakeIcon(int size) {
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC sdc = GetDC(NULL);
    HBITMAP color = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HDC dc = CreateCompatibleDC(sdc);
    HGDIOBJ ob = SelectObject(dc, color);
    RECT r = {0, 0, size, size};
    FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
    int pw = size >= 32 ? 2 : 1;
    HPEN pen = CreatePen(PS_SOLID, pw, C_TEXT);
    HGDIOBJ op = SelectObject(dc, pen);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    int mx = size / 2;
    RoundRect(dc, size * 9 / 32, size * 3 / 32, size * 23 / 32, size * 29 / 32, size * 13 / 32, size * 13 / 32);
    MoveToEx(dc, size * 9 / 32, size * 13 / 32, NULL);
    LineTo(dc, size * 23 / 32, size * 13 / 32);
    MoveToEx(dc, mx, size * 3 / 32, NULL);
    LineTo(dc, mx, size * 13 / 32);
    SelectObject(dc, op);
    DeleteObject(pen);
    SelectObject(dc, ob);
    /* alfa kanalini opak yap */
    DWORD *px = (DWORD *)bits;
    for (int i = 0; i < size * size; i++) px[i] |= 0xFF000000;
    HBITMAP mask = CreateBitmap(size, size, 1, 1, NULL);
    HDC mdc = CreateCompatibleDC(sdc);
    HGDIOBJ om = SelectObject(mdc, mask);
    PatBlt(mdc, 0, 0, size, size, BLACKNESS);
    SelectObject(mdc, om);
    DeleteDC(mdc);
    ICONINFO ii;
    memset(&ii, 0, sizeof ii);
    ii.fIcon = TRUE;
    ii.hbmColor = color;
    ii.hbmMask = mask;
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(color);
    DeleteObject(mask);
    DeleteDC(dc);
    ReleaseDC(NULL, sdc);
    return ic;
}

static void DarkTitleBar(HWND h) {
    HMODULE m = LoadSystemDll(L"dwmapi.dll");
    if (!m) return;
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    PFN f = (PFN)GetProcAddress(m, "DwmSetWindowAttribute");
    if (f) {
        BOOL on = TRUE;
        if (FAILED(f(h, 20, &on, sizeof on))) f(h, 19, &on, sizeof on);
        COLORREF cap = RGB(0, 0, 0);
        f(h, 35, &cap, sizeof cap); /* Win11: baslik rengi */
    }
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: {
        HDC dc = GetDC(h);
        g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(h, dc);
        MakeFonts();
        SetTimer(h, 1, 33, NULL);
        return 0;
    }
    case WM_TIMER:
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        int W = rc.right, H = rc.bottom;
        if (W > 0 && H > 0) {
            if (!g_memDC || W != g_memW || H != g_memH) {
                if (g_memDC) {
                    SelectObject(g_memDC, g_oldBmp);
                    DeleteObject(g_memBmp);
                    DeleteDC(g_memDC);
                }
                g_memDC = CreateCompatibleDC(dc);
                g_memBmp = CreateCompatibleBitmap(dc, W, H);
                g_oldBmp = (HBITMAP)SelectObject(g_memDC, g_memBmp);
                g_memW = W;
                g_memH = H;
            }
            Paint(g_memDC, W, H);
            BitBlt(dc, 0, 0, W, H, g_memDC, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        int tabHit = PtInRect(&g_rcTab[0], p) ? 0 : PtInRect(&g_rcTab[1], p) ? 1 : -1;
        if (tabHit >= 0) {
            if (tabHit != g_tab) {
                g_tab = tabHit;
                /* klavye yalnizca klavye sekmesi aciksa dinlenir */
                PostThreadMessageW(g_inputTid, WM_APP_KB, g_tab == 1, 0);
            }
        } else if (PtInRect(&g_rcPause, p)) InterlockedExchange(&g_paused, !g_paused);
        else if (PtInRect(&g_rcReset, p)) ResetStats();
        else if (PtInRect(&g_rcAuto, p)) g_locked = 0;
        else
            for (int i = 0; i < g_nrows; i++)
                if (PtInRect(&g_rcRows[i], p)) {
                    if (g_locked && g_sel == g_rowDev[i]) g_locked = 0;
                    else { g_sel = g_rowDev[i]; g_locked = 1; }
                    break;
                }
        InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        /* klavye testinde Alt/F10 menuyu acmasin; Alt+F4 calismaya devam eder */
        if (g_tab == 1 && !(m == WM_SYSKEYDOWN && w == VK_F4)) return 0;
        break;
    case WM_KEYDOWN:
        if (g_tab == 1) return 0; /* klavye sekmesinde kisayollar kapali */
        if (w == VK_SPACE) InterlockedExchange(&g_paused, !g_paused);
        else if (w == 'R') ResetStats();
        else if (w == VK_ESCAPE) g_locked = 0;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)l;
        mm->ptMinTrackSize.x = S(980);
        mm->ptMinTrackSize.y = S(700);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(h, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)cmd;
    g_inst = hi;
    SecureDllSearch();
    HeapSetInformation(NULL, HeapEnableTerminationOnCorruption, NULL, 0);

    /* tek ornek */
    HANDLE mtx = CreateMutexW(NULL, TRUE, L"Local\\PollingRateTest_8K_Mutex");
    if (mtx && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND ex = FindWindowW(L"PRT_Main", NULL);
        if (ex) { ShowWindow(ex, SW_RESTORE); SetForegroundWindow(ex); }
        return 0;
    }

    HMODULE u = GetModuleHandleW(L"user32.dll");
    typedef BOOL(WINAPI * PFNDPI)(void);
    PFNDPI pDpi = u ? (PFNDPI)GetProcAddress(u, "SetProcessDPIAware") : NULL;
    if (pDpi) pDpi();

    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
    InitializeCriticalSection(&g_cs);
    g_inputThread = CreateThread(NULL, 0, InputThread, NULL, 0, &g_inputTid);

    HDC sdc = GetDC(NULL);
    g_dpi = GetDeviceCaps(sdc, LOGPIXELSY);
    ReleaseDC(NULL, sdc);

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"PRT_Main";
    wc.hIcon = MakeIcon(32);
    wc.hIconSm = MakeIcon(16);
    RegisterClassExW(&wc);

    int ww = S(1160), wh = S(820);
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    if (ww > wa.right - wa.left) ww = wa.right - wa.left;
    if (wh > wa.bottom - wa.top) wh = wa.bottom - wa.top;
    int wx = wa.left + ((wa.right - wa.left) - ww) / 2, wy = wa.top + ((wa.bottom - wa.top) - wh) / 2;

    g_hwnd = CreateWindowExW(0, wc.lpszClassName, APP_TITLE, WS_OVERLAPPEDWINDOW, wx, wy, ww, wh, NULL, NULL, hi, NULL);
    DarkTitleBar(g_hwnd);
    ShowWindow(g_hwnd, show);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_inputTid) {
        PostThreadMessageW(g_inputTid, WM_QUIT, 0, 0);
        WaitForSingleObject(g_inputThread, 1000);
    }
    return 0;
}
