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
#include <shellapi.h>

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
JitBuf g_jitBuf[MAXDEV];
JitBuf g_snapJit[MAXDEV];
int g_view = 0;
RECT g_rcCopy, g_rcLog, g_rcExport, g_rcSettings;
RECT g_rcSeg[3], g_rcTrailCanvas, g_rcKtReset, g_rcOvSizeTrack;
static int g_dragOvSize = 0;
int g_kbView = 0;
int g_settingsOpen = 0;
Ctl g_ctl[MAXCTL];
int g_nctl = 0;
volatile LONG g_capExtra = 0;
WCHAR g_toast[512];
ULONGLONG g_toastUntil = 0;
static HDEVNOTIFY g_devNotify[3];
static ULONGLONG g_lastPaintTick = 0;

void ShowToast(const WCHAR *msg) {
    wcsncpy_s(g_toast, 512, msg, _TRUNCATE);
    g_toastUntil = GetTickCount64() + 5000;
    if (g_hwnd) InvalidateRect(g_hwnd, NULL, FALSE);
}

/* Son cizilen kareyi (cift tampon) panoya bit eslem olarak kopyalar. */
static void CopyScreenshot(HWND h) {
    if (!g_memDC || g_memW <= 0 || g_memH <= 0) return;
    int ok = 0;
    HDC sdc = GetDC(h);
    HBITMAP bmp = CreateCompatibleBitmap(sdc, g_memW, g_memH);
    if (bmp) {
        HDC cdc = CreateCompatibleDC(sdc);
        HGDIOBJ old = SelectObject(cdc, bmp);
        BitBlt(cdc, 0, 0, g_memW, g_memH, g_memDC, 0, 0, SRCCOPY);
        SelectObject(cdc, old);
        DeleteDC(cdc);
        if (OpenClipboard(h)) {
            EmptyClipboard();
            if (SetClipboardData(CF_BITMAP, bmp)) { ok = 1; bmp = NULL; } /* sahiplik panoya gecti */
            CloseClipboard();
        }
        if (bmp) DeleteObject(bmp);
    }
    ReleaseDC(h, sdc);
    ShowToast(ok ? Tr(STR_TOAST_COPIED) : Tr(STR_TOAST_COPY_FAIL));
}

/* J: rapor hizi <-> araliklar (iz testinden J ile rapor hizina donulur) */
static void ToggleView(void) {
    g_view = (g_view == 0) ? 1 : 0;
}

/* T: iz testi <-> rapor hizi (yalnizca fare sekmesi) */
static void ToggleTrail(void) {
    g_view = (g_view == 2) ? 0 : 2;
}

/* Iz testi gorunur mu: fare sekmesi, iz gorunumu, ayarlar kapali. */
static int TrailVisible(HWND h) {
    return g_tab == 0 && g_view == 2 && !g_settingsOpen && !IsIconic(h) && IsWindowVisible(h);
}

/* Iz gorunumu acikken giris is parcacigi raporlari iz tamponuna yazar ve ~100 FPS'lik
 * ikinci zamanlayici yalnizca iz tuvalini yeniden cizer (sayfanin geri kalani 30 FPS). */
static void SyncTrail(HWND h) {
    static int timerOn = 0;
    int want = TrailVisible(h);
    if (!want && g_trailOn) TrailSetOn(0); /* ilk cizim TrailRender icinde acar */
    if (want == timerOn) return;
    timerOn = want;
    if (want) SetTimer(h, 2, 16, NULL);
    else KillTimer(h, 2);
}

static void PaintTrailOnly(HWND h) {
    RECT r = g_rcTrailCanvas;
    if (!g_memDC || IsRectEmpty(&r) || r.right > g_memW || r.bottom > g_memH) return;
    TrailRender(g_memDC, r.left, r.top, r.right - r.left, r.bottom - r.top);
    /* cerceve (ui.c ile ayni renk) */
    SetDCBrushColor(g_memDC, C_LINE);
    FrameRect(g_memDC, &r, (HBRUSH)GetStockObject(DC_BRUSH));
    HDC dc = GetDC(h);
    BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, g_memDC, r.left, r.top, SRCCOPY);
    ReleaseDC(h, dc);
}

/* Kayit ve ekran paneli icin sekmeden bagimsiz dinlenecek turler. */
void UpdateCaptureExtra(void) {
    LONG m = 0;
    if (LogIsOn()) m |= CAP_M | CAP_P;
    if (g_ov.on) m |= g_ov.mask;
    InterlockedExchange(&g_capExtra, m);
    if (g_inputTid) PostThreadMessageW(g_inputTid, WM_APP_CAPTURE, 0, 0);
}

/* ======================================================================
 *  Bildirim alani simgesi: kayit surerken gorunur. Pencere arka plana alininca
 *  bir kez balon bildirimi gosterir (kayit arka planda suruyor).
 * ====================================================================== */
static HICON LoadAppIcon(int cx, int cy);
typedef BOOL(WINAPI *PFN_NotifyIcon)(DWORD, PNOTIFYICONDATAW);
static PFN_NotifyIcon g_pNotify = NULL;
static int g_trayOn = 0, g_trayBalloon = 0, g_trayOvBalloon = 0;
static int g_trayTipMode = -1; /* son ipucu: 0 panel, 1 kayit */
static ULONGLONG g_trayTipTick = 0;
static UINT g_msgTaskbarCreated = 0;
enum { TRAY_SHOW = 1, TRAY_STOP = 2, TRAY_OV_OFF = 3, TRAY_EXIT = 4 };

static void TrayFill(NOTIFYICONDATAW *nd, HWND h) {
    memset(nd, 0, sizeof *nd);
    nd->cbSize = sizeof *nd;
    nd->hWnd = h;
    nd->uID = 1;
}

static void TrayTip(HWND h) {
    NOTIFYICONDATAW nd;
    TrayFill(&nd, h);
    nd.uFlags = NIF_TIP;
    if (LogIsOn()) {
        ULONGLONG s = LogElapsedMs() / 1000;
        swprintf_s(nd.szTip, 128, Tr(STR_TRAY_TIP_FMT), (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
    } else {
        wcsncpy_s(nd.szTip, 128, Tr(STR_TRAY_TIP_OV), _TRUNCATE);
    }
    g_pNotify(NIM_MODIFY, &nd);
}

static void TrayAdd(HWND h) {
    if (!g_pNotify) {
        HMODULE sh = LoadSystemDll(L"shell32.dll");
        g_pNotify = sh ? (PFN_NotifyIcon)GetProcAddress(sh, "Shell_NotifyIconW") : NULL;
        if (!g_pNotify) return;
    }
    NOTIFYICONDATAW nd;
    TrayFill(&nd, h);
    nd.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nd.uCallbackMessage = WM_APP_TRAY;
    nd.hIcon = LoadAppIcon(GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));
    wcscpy_s(nd.szTip, 128, APP_TITLE);
    g_trayOn = g_pNotify(NIM_ADD, &nd) ? 1 : 0;
    if (nd.hIcon) DestroyIcon(nd.hIcon);
}

static void TrayRemove(HWND h) {
    if (!g_trayOn || !g_pNotify) return;
    NOTIFYICONDATAW nd;
    TrayFill(&nd, h);
    g_pNotify(NIM_DELETE, &nd);
    g_trayOn = 0;
}

static void TrayBalloon(HWND h, StrId title, StrId text) {
    NOTIFYICONDATAW nd;
    TrayFill(&nd, h);
    nd.uFlags = NIF_INFO;
    nd.dwInfoFlags = NIIF_INFO;
    wcsncpy_s(nd.szInfoTitle, 64, Tr(title), _TRUNCATE);
    wcsncpy_s(nd.szInfo, 256, Tr(text), _TRUNCATE);
    g_pNotify(NIM_MODIFY, &nd);
}

static void RestoreMainWindow(HWND h) {
    if (!IsWindowVisible(h)) ShowWindow(h, SW_SHOW);
    if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
    SetForegroundWindow(h);
}

/* Simge: kayit surerken veya ekran paneli acikken gorunur (panel acikken pencere
 * kapatilinca uygulama buraya gizlenir; cikis simgenin menusunden). */
static void TrayUpdate(HWND h) {
    int want = LogIsOn() || g_ov.on;
    if (!want && !IsWindowVisible(h)) RestoreMainWindow(h); /* gizli ve simgesiz kalmasin */
    if (want && !g_trayOn) { TrayAdd(h); g_trayTipTick = 0; g_trayTipMode = -1; }
    if (!want) { TrayRemove(h); g_trayBalloon = 0; return; }
    if (!g_trayOn) return;
    ULONGLONG now = GetTickCount64();
    int mode = LogIsOn() ? 1 : 0;
    if (mode != g_trayTipMode || (mode == 1 && now - g_trayTipTick >= 1000)) {
        g_trayTipTick = now;
        g_trayTipMode = mode;
        TrayTip(h);
    }
    if (!LogIsOn()) g_trayBalloon = 0;
    int bg = IsIconic(h) || GetForegroundWindow() != h;
    if (LogIsOn() && bg && !g_trayBalloon) {
        g_trayBalloon = 1;
        TrayBalloon(h, STR_TRAY_BALLOON_TITLE, STR_TRAY_BALLOON);
    }
}

/* Panel acikken pencere kapatildi: uygulama bildirim alaninda calismaya devam eder. */
static void HideToTray(HWND h) {
    TrayUpdate(h); /* simge yoksa simdi ekle */
    if (!g_trayOn) { DestroyWindow(h); return; } /* simge eklenemedi: gorunmez surec birakma */
    ShowWindow(h, SW_HIDE);
    if (!g_trayOvBalloon) {
        g_trayOvBalloon = 1; /* oturum basina bir kez */
        TrayBalloon(h, STR_TRAY_OV_BALLOON_TITLE, STR_TRAY_OV_BALLOON);
    }
}

static void TrayMenu(HWND h) {
    HMENU m = CreatePopupMenu();
    if (!m) return;
    AppendMenuW(m, MF_STRING, TRAY_SHOW, Tr(STR_TRAY_SHOW));
    if (g_ov.on) AppendMenuW(m, MF_STRING, TRAY_OV_OFF, Tr(STR_TRAY_OV_OFF));
    if (LogIsOn()) AppendMenuW(m, MF_STRING, TRAY_STOP, Tr(STR_TRAY_STOP));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, TRAY_EXIT, Tr(STR_TRAY_EXIT));
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(h); /* menu disari tiklaninca kapansin diye gerekli */
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, 0, h, NULL);
    DestroyMenu(m);
    if (cmd == TRAY_SHOW) RestoreMainWindow(h);
    else if (cmd == TRAY_STOP && LogIsOn()) LogToggle();
    else if (cmd == TRAY_OV_OFF && g_ov.on) {
        g_ov.on = 0;
        OverlayApply();
        TrayUpdate(h); /* pencere gizliyse ve kayit yoksa pencere geri gelir */
    } else if (cmd == TRAY_EXIT) DestroyWindow(h);
}

static void SetOvSizeFromX(HWND h, int x) {
    int padX = S(10);
    int xL = g_rcOvSizeTrack.left + padX, xR = g_rcOvSizeTrack.right - padX;
    if (xR <= xL) return;
    double t = (double)(x - xL) / (double)(xR - xL);
    if (t < 0.0) t = 0.0; else if (t > 1.0) t = 1.0;
    int sz = (int)floor(t * 3.0 + 0.5);
    if (sz < 0) sz = 0; else if (sz > 3) sz = 3;
    if (sz != g_ov.size) {
        g_ov.size = sz;
        OverlayApply();
        InvalidateRect(h, NULL, FALSE);
    }
}

/* Ayarlar sayfasindaki denetimler */
static void HandleCtl(int id) {
    switch (id) {
    case CTL_CLOSE: g_settingsOpen = 0; break;
    case CTL_LOG_TOGGLE: LogToggle(); break;
    case CTL_OPEN_FOLDER: OpenOutputDir(); break;
    case CTL_OV_TOGGLE:
        if (!g_ov.on) {
            /* fare gosterilecekse Windows 11 arka plan kisitlamasini anlat, onay al */
            if ((g_ov.mask & CAP_M) && !ThrottleConfirm(g_hwnd)) break;
            g_ov.on = 1;
            if (!(GetTickCount64() < g_toastUntil)) ShowToast(Tr(STR_TOAST_OV_ON));
        } else {
            g_ov.on = 0;
        }
        OverlayApply();
        break;
    case CTL_THR_OFF:
        if (ThrottleSetDisabled(1))
            ShowToast(ThrottleState() == THR_OFF ? Tr(STR_SET_THR_ST_OFF) : Tr(STR_TOAST_THR_PENDING));
        else
            ShowToast(Tr(STR_THR_WRITE_FAIL));
        break;
    case CTL_THR_ON:
        if (ThrottleSetDisabled(0))
            ShowToast(ThrottleState() == THR_ON ? Tr(STR_SET_THR_ST_ON) : Tr(STR_TOAST_THR_RESTORED));
        else
            ShowToast(Tr(STR_THR_WRITE_FAIL));
        break;
    case CTL_OV_CORNER0: case CTL_OV_CORNER1: case CTL_OV_CORNER2: case CTL_OV_CORNER3:
        g_ov.corner = id - CTL_OV_CORNER0;
        OverlayApply();
        break;
    case CTL_OV_MOUSE:
        if (!(g_ov.mask & CAP_M) && g_ov.on && !ThrottleConfirm(g_hwnd)) break;
        g_ov.mask ^= CAP_M;
        OverlayApply();
        break;
    case CTL_OV_KB: g_ov.mask ^= CAP_K; OverlayApply(); break;
    case CTL_OV_PAD: g_ov.mask ^= CAP_P; OverlayApply(); break;
    case CTL_OV_BG_CLEAR: g_ov.dimBg = 0; OverlayApply(); break;
    case CTL_OV_BG_DIM: g_ov.dimBg = 1; OverlayApply(); break;
    default:
        if (id >= CTL_OV_MON0 && id < CTL_OV_MON0 + OV_MAX_MON) {
            OvMonitor mons[OV_MAX_MON];
            int nMon = OverlayListMonitors(mons, OV_MAX_MON);
            int idx = id - CTL_OV_MON0;
            if (idx >= 0 && idx < nMon) {
                wcsncpy_s(g_ov.monitor, 32, mons[idx].dev, _TRUNCATE);
                OverlayApply();
            }
        }
        break;
    }
}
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
        g_dev[i].jitHead = g_dev[i].jitLen = 0; /* giris is parcacigi da epoch ile temizler */
    }
    KeyTestReset();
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
    if (g_msgTaskbarCreated && m == g_msgTaskbarCreated) {
        /* Explorer yeniden basladi: simgeyi yeniden ekle */
        if (g_trayOn) { g_trayOn = 0; TrayAdd(h); }
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        HDC dc = GetDC(h);
        g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(h, dc);
        MakeFonts();
        SetTimer(h, 1, 33, NULL);
        RegisterDeviceNotifications(h);
        g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        return 0;
    }
    case WM_DEVICECHANGE:
        /* DBT_DEVICEARRIVAL / DBT_DEVICEREMOVECOMPLETE / DBT_DEVNODES_CHANGED:
         * cihaz listesini arka plan is parcaciginda yeniden tara */
        if (w == DBT_DEVICEARRIVAL || w == DBT_DEVICEREMOVECOMPLETE || w == DBT_DEVNODES_CHANGED)
            RequestDeviceRefresh();
        break;
    case WM_DISPLAYCHANGE:
        if (g_settingsOpen) InvalidateRect(h, NULL, FALSE);
        break;
    case WM_TIMER: {
        if (w == 2) {
            if (g_trailOn && TrailVisible(h) && !g_paused) PaintTrailOnly(h);
            return 0;
        }
        SyncTrail(h);
        /* Bos durumda 30 FPS cizmek yerine yalnizca veri degistiginde ciz;
         * yine de UI_IDLE_REPAINT_MS'de bir ciz ki zamana bagli durumlar (aktif / odak) guncellensin. */
        static LONG lastGen = -1;
        LogPump(); /* simge durumunda veya duraklatilmisken de kayit surer */
        TrayUpdate(h);
        /* ekran paneli kendi zamanlayicisiyla yenilenir (overlay.c): ana pencere gizliyken /
         * simge durumundayken Windows'un bu pencerenin zamanlayicisini seyreltmesinden etkilenmez */
        if (!IsIconic(h) && IsWindowVisible(h) && !g_paused) {
            LONG gen = g_uiGen;
            if (gen != lastGen || GetTickCount64() - g_lastPaintTick >= UI_IDLE_REPAINT_MS) {
                lastGen = gen;
                InvalidateRect(h, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_ACTIVATE:
        /* hassas klavye olcumu yalnizca pencere ondeyken: giris is parcacigi hemen guncellesin */
        if (g_inputTid) PostThreadMessageW(g_inputTid, WM_APP_CAPTURE, 0, 0);
        InvalidateRect(h, NULL, FALSE);
        break;
    case WM_APP_TRAY:
        if (l == WM_LBUTTONUP || l == WM_LBUTTONDBLCLK) RestoreMainWindow(h);
        else if (l == WM_RBUTTONUP || l == WM_CONTEXTMENU) TrayMenu(h);
        return 0;
    case WM_MOUSEMOVE:
        if (g_dragOvSize) SetOvSizeFromX(h, (short)LOWORD(l));
        /* 8000 Hz imlec hareketinde DefWindowProcW zincirine dusmeyi onle */
        return 0;
    case WM_LBUTTONUP:
        if (g_dragOvSize) {
            g_dragOvSize = 0;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        g_dragOvSize = 0;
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
        if (PtInRect(&g_rcSettings, p)) {
            g_settingsOpen = !g_settingsOpen;
        } else if (tabHit >= 0) {
            g_settingsOpen = 0;
            if (tabHit != g_tab) {
                g_tab = tabHit;
                /* yalnizca aktif sekmenin cihaz turu dinlenir */
                PostThreadMessageW(g_inputTid, WM_APP_TAB, g_tab, 0);
            }
        } else if (g_settingsOpen) {
            if (PtInRect(&g_rcOvSizeTrack, p)) {
                g_dragOvSize = 1;
                SetCapture(h);
                SetOvSizeFromX(h, p.x);
            } else {
                for (int i = 0; i < g_nctl; i++)
                    if (PtInRect(&g_ctl[i].rc, p)) { HandleCtl(g_ctl[i].id); break; }
            }
            if (PtInRect(&g_rcPause, p)) InterlockedExchange(&g_paused, !g_paused);
            else if (PtInRect(&g_rcReset, p)) ResetStats();
        } else if (PtInRect(&g_rcPause, p)) InterlockedExchange(&g_paused, !g_paused);
        else if (PtInRect(&g_rcReset, p)) ResetStats();
        else if (PtInRect(&g_rcAuto, p)) { g_locked = 0; g_pendingLock[g_tab][0] = 0; }
        else if (PtInRect(&g_rcCopy, p)) CopyScreenshot(h);
        else if (PtInRect(&g_rcLog, p)) g_settingsOpen = 1; /* kayit gostergesi: ayarlari ac */
        else if (PtInRect(&g_rcExport, p)) ExportNow();
        else if (PtInRect(&g_rcKtReset, p)) {
            EnterCriticalSection(&g_cs);
            KeyTestReset();
            LeaveCriticalSection(&g_cs);
        } else if (PtInRect(&g_rcTrailCanvas, p)) { /* iz tuvali: tiklama baska bir sey yapmaz */ }
        else if (PtInRect(&g_rcSeg[0], p) || PtInRect(&g_rcSeg[1], p) || PtInRect(&g_rcSeg[2], p)) {
            int k = PtInRect(&g_rcSeg[0], p) ? 0 : PtInRect(&g_rcSeg[1], p) ? 1 : 2;
            if (g_tab == 1) g_kbView = k;
            else g_view = k;
        }
        else
            for (int i = 0; i < g_nrows; i++)
                if (PtInRect(&g_rcRows[i], p)) {
                    g_pendingLock[g_tab][0] = 0; /* kullanici secti: kayitli kilit beklemesi biter */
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
        if (g_settingsOpen && w == VK_ESCAPE) { g_settingsOpen = 0; InvalidateRect(h, NULL, FALSE); return 0; }
        if (g_tab == 1) return 0; /* klavye sekmesinde kisayollar kapali */
        if (w == VK_SPACE) InterlockedExchange(&g_paused, !g_paused);
        else if (w == 'R') ResetStats();
        else if (w == VK_ESCAPE) { g_locked = 0; g_pendingLock[g_tab][0] = 0; }
        else if (w == 'D') g_diagOn = !g_diagOn; /* giris tanilama satiri */
        else if (w == 'C') CopyScreenshot(h);
        else if (w == 'L') LogToggle();
        else if (w == 'E') ExportNow();
        else if (w == 'J') ToggleView();
        else if (w == 'T' && g_tab == 0) ToggleTrail();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_CLOSE:
        /* panel acikken kapatma dugmesi / Alt+F4: bildirim alanina gizle, olcum surer */
        if (g_ov.on) { HideToTray(h); return 0; }
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)l;
        mm->ptMinTrackSize.x = S(1100);
        mm->ptMinTrackSize.y = S(700);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(h, 1);
        KillTimer(h, 2);
        TrailSetOn(0);
        SaveSettings(h);
        LogStop();
        TrayRemove(h);
        OverlayDestroy();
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

    HDC sdc = GetDC(NULL);
    g_dpi = GetDeviceCaps(sdc, LOGPIXELSY);
    ReleaseDC(NULL, sdc);
    /* son sekme giris is parcacigi baslamadan once secilmeli (yalnizca o tur dinlenir) */
    SavedPlacement placement;
    LoadSettings(&placement);
    UpdateCaptureExtra(); /* panel aciksa ek turler ilk kayitta dinlensin (is parcacigi henuz yok) */

    InitDevicesSync();
    (void)ThrottleState(); /* giris is parcacigi baslamadan once arka plan kisitlama durumunu onbellekle */
    StartDevInfoWorker();
    g_inputThread = CreateThread(NULL, 0, InputThread, NULL, 0, &g_inputTid);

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
    if (placement.valid) {
        /* kisayol "simge durumunda baslat" istediyse ona uy, yoksa kayitli durumu kullan */
        if (show == SW_SHOWMINIMIZED || show == SW_MINIMIZE || show == SW_SHOWMINNOACTIVE)
            placement.wp.showCmd = (UINT)show;
        SetWindowPlacement(g_hwnd, &placement.wp);
    } else {
        ShowWindow(g_hwnd, show);
    }
    if (g_ov.on) {
        OverlayApply();
        /* panel kayitli acik geldi: kisitlama hala aciksa hatirlat (onay Ayarlar'dan) */
        if ((g_ov.mask & CAP_M) && ThrottleLimitsNow())
            ShowToast(ThrottleState() == THR_PENDING_OFF ? Tr(STR_TOAST_THR_PENDING) : Tr(STR_SET_THR_ST_ON));
    }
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
