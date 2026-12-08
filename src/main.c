/*
 * Polling Rate Test - Fare, klavye ve kumanda rapor hizi (Hz) olcer, 8000 Hz destekli.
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
#include <dbt.h>

/* ---------- paylasilan durum / shared state ---------- */
Dev g_dev[MAXDEV];
KbBuf g_kbBuf[MAXDEV];
int g_ndev = 0;
CRITICAL_SECTION g_cs;
volatile LONG g_paused = 0;
volatile LONG g_kbActive = 0;   /* klavye sekmesi acik mi */
int g_tab = 0;                  /* 0 = fare, 1 = klavye, 2 = kumanda */
int g_selT[NTABS] = {-1, -1, -1}, g_lockedT[NTABS] = {0, 0, 0};
RECT g_rcTab[NTABS];
DWORD g_inputTid = 0;
HANDLE g_inputThread = NULL;
HINSTANCE g_inst;
HWND g_hwnd;
Dev g_snap[MAXDEV];
KbBuf g_snapKb[MAXDEV];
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
static HCURSOR g_arrowCursor = NULL;
typedef UINT(WINAPI *PFN_TimePeriod)(UINT);
static PFN_TimePeriod g_pTimeEndPeriod = NULL;
int g_diagOn = 0;
volatile LONG g_uiGen = 0;
volatile LONG g_statsEpoch = 0;
static HDEVNOTIFY g_devNotify[3];
static ULONGLONG g_lastPaintTick = 0;
#define UI_IDLE_REPAINT_MS 250 /* veri degismese de en az bu siklikta ciz ("aktif" sonmesi 400 ms) */

/* Fare, klavye ve HID (kumanda) arayuzlerinin takilip cikarilmasini ana pencereye bildirt.
 * (Raw Input'un RIDEV_DEVNOTIFY'i toplu okumayla uyumsuz oldugu icin kullanilmaz; input.c) */
static void RegisterDeviceNotifications(HWND h) {
    static const GUID kIfaces[3] = {
        {0x378de44c, 0x56ef, 0x11d1, {0xbc, 0x8c, 0x00, 0xa0, 0xc9, 0x14, 0x05, 0xdd}}, /* fare */
        {0x884b96c3, 0x56ef, 0x11d1, {0xbc, 0x8c, 0x00, 0xa0, 0xc9, 0x14, 0x05, 0xdd}}, /* klavye */
        {0x4d1e55b2, 0xf16f, 0x11cf, {0x88, 0xcb, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}}, /* HID */
    };
    for (int i = 0; i < 3; i++) {
        DEV_BROADCAST_DEVICEINTERFACE_W f;
        memset(&f, 0, sizeof f);
        f.dbcc_size = sizeof f;
        f.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
        f.dbcc_classguid = kIfaces[i];
        g_devNotify[i] = RegisterDeviceNotificationW(h, &f, DEVICE_NOTIFY_WINDOW_HANDLE);
    }
}

static void UnregisterDeviceNotifications(void) {
    for (int i = 0; i < 3; i++)
        if (g_devNotify[i]) { UnregisterDeviceNotification(g_devNotify[i]); g_devNotify[i] = NULL; }
}

static void BeginHighResTimer(void) {
    HMODULE m = LoadSystemDll(L"winmm.dll");
    if (!m) return;
    PFN_TimePeriod pBegin = (PFN_TimePeriod)GetProcAddress(m, "timeBeginPeriod");
    g_pTimeEndPeriod = (PFN_TimePeriod)GetProcAddress(m, "timeEndPeriod");
    if (pBegin) pBegin(1);
}

static void EndHighResTimer(void) {
    if (g_pTimeEndPeriod) g_pTimeEndPeriod(1);
}

/* Windows 10/11 EcoQoS guc kisitlamasini ve zamanlayici cozunurlugu yoksaymasini kapat (Win7 uyumlu). */
static void DisableProcessThrottling(void) {
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    if (!k) return;
    typedef BOOL(WINAPI *PFN_SetProcInfo)(HANDLE, int, LPVOID, DWORD);
    PFN_SetProcInfo pSet = (PFN_SetProcInfo)GetProcAddress(k, "SetProcessInformation");
    if (!pSet) return;
    struct { ULONG Version; ULONG ControlMask; ULONG StateMask; } st;
    st.Version = 1;     /* PROCESS_POWER_THROTTLING_CURRENT_VERSION */
    st.ControlMask = 5; /* EXECUTION_SPEED (0x1) | IGNORE_TIMER_RESOLUTION (0x4) */
    st.StateMask = 0;
    if (!pSet(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &st, sizeof st)) {
        st.ControlMask = 1;
        pSet(GetCurrentProcess(), 4, &st, sizeof st);
    }
}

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
        g_dev[i].lastQpc = g_dev[i].lastReportQpc = 0;
    }
    InterlockedIncrement(&g_statsEpoch);
    LeaveCriticalSection(&g_cs);
}

/* Ikon exe icindeki kaynaktan (src\app.rc, ID 1) DPI'a uygun boyutta yuklenir. */
static HICON LoadAppIcon(int cx, int cy) {
    return (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);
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
        RegisterDeviceNotifications(h);
        return 0;
    }
    case WM_DEVICECHANGE:
        /* DBT_DEVICEARRIVAL / DBT_DEVICEREMOVECOMPLETE / DBT_DEVNODES_CHANGED:
         * cihaz listesini arka plan is parcaciginda yeniden tara */
        if (w == DBT_DEVICEARRIVAL || w == DBT_DEVICEREMOVECOMPLETE || w == DBT_DEVNODES_CHANGED)
            RequestDeviceRefresh();
        break;
    case WM_TIMER: {
        /* Bos durumda 30 FPS cizmek yerine yalnizca veri degistiginde ciz;
         * yine de UI_IDLE_REPAINT_MS'de bir ciz ki zamana bagli durumlar (aktif / odak) guncellensin. */
        static LONG lastGen = -1;
        if (!IsIconic(h) && !g_paused) {
            LONG gen = g_uiGen;
            if (gen != lastGen || GetTickCount64() - g_lastPaintTick >= UI_IDLE_REPAINT_MS) {
                lastGen = gen;
                InvalidateRect(h, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_ACTIVATE:
        InvalidateRect(h, NULL, FALSE);
        break;
    case WM_MOUSEMOVE:
        /* 8000 Hz imlec hareketinde DefWindowProcW zincirine dusmeyi onle */
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT && g_arrowCursor) {
            if (GetCursor() != g_arrowCursor) SetCursor(g_arrowCursor);
            return TRUE;
        }
        break;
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
        g_lastPaintTick = GetTickCount64();
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        int tabHit = -1;
        for (int t = 0; t < NTABS; t++)
            if (PtInRect(&g_rcTab[t], p)) { tabHit = t; break; }
        if (tabHit >= 0) {
            if (tabHit != g_tab) {
                g_tab = tabHit;
                /* yalnizca aktif sekmenin cihaz turu dinlenir */
                PostThreadMessageW(g_inputTid, WM_APP_TAB, g_tab, 0);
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
        else if (w == 'D') g_diagOn = !g_diagOn; /* giris tanilama satiri */
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)l;
        mm->ptMinTrackSize.x = S(1060);
        mm->ptMinTrackSize.y = S(700);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(h, 1);
        UnregisterDeviceNotifications();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)cmd;
    g_inst = hi;
    InitLang(); /* giris is parcacigi cihaz adlarini olusturmadan once */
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

    /* Arayuz is parcacigi ABOVE_NORMAL kalir ki GDI/imlec mesajlari TIME_CRITICAL olan
     * giris is parcacigi ve DWM ile yarismasin. */
    SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    DisableProcessThrottling();
    BeginHighResTimer();
    InitializeCriticalSectionAndSpinCount(&g_cs, 4000);
    InitDevicesSync();
    StartDevInfoWorker();
    g_inputThread = CreateThread(NULL, 0, InputThread, NULL, 0, &g_inputTid);

    HDC sdc = GetDC(NULL);
    g_dpi = GetDeviceCaps(sdc, LOGPIXELSY);
    ReleaseDC(NULL, sdc);

    g_arrowCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = g_arrowCursor;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"PRT_Main";
    wc.hIcon = LoadAppIcon(GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
    wc.hIconSm = LoadAppIcon(GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));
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
        CloseHandle(g_inputThread);
    }
    StopDevInfoWorker();
    EndHighResTimer();
    return 0;
}
