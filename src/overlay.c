/*
 * Polling Rate Test - ekran paneli / on-screen overlay
 *
 * Ekranin secilen kosesinde fare, klavye ve kumandanin anlik hizini gosteren,
 * arka plani seffaf, tiklamalari gecirgen, her zaman ustte kucuk bir pencere.
 * UpdateLayeredWindow ile piksel basina saydamlik: metin kenarlarinda ince koyu
 * bir dis cizgi vardir ki acik renkli oyun sahnelerinde de okunsun.
 *
 * Degerler:
 *  - fare / kumanda: son 300 ms'deki rapor sayisi / sure (Hz)
 *  - klavye: tus olayi / sn (klavye yalnizca tus degistiginde rapor yollar; polling
 *    hizi ancak KLAVYE sekmesindeki avuc testiyle tahmin edilebilir)
 */
#include "app.h"

OverlayCfg g_ov = {0, 1, CAP_M | CAP_K | CAP_P, 0};

static HWND g_ovWnd = NULL;
static HFONT g_ovLabelFont = NULL, g_ovValueFont = NULL;
static WCHAR g_ovLastText[256];
static int g_ovLastCorner = -1, g_ovLastDim = -1;
static ULONGLONG g_ovLastTick = 0, g_ovLastTop = 0, g_ovTopBurstUntil = 0;
static HWINEVENTHOOK g_ovFgHook = NULL;
#define OV_TIMER_ID 1
#define OV_TIMER_MS 100

static void BringToTop(void) {
    if (g_ovWnd)
        SetWindowPos(g_ovWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

/* On plan penceresi degisti (oyun acildi, tam ekrana gecti, alt-tab): paneli hemen ve
 * ardindan ~2 sn boyunca sik araliklarla en uste al. Oyunlar pencerelerini genellikle
 * one geldikten sonra WS_EX_TOPMOST yapar / yeniden boyutlandirir; tek seferlik one alma
 * bunun altinda kalabilir. Bu geri cagri ayni is parcaciginin ileti dongusunde calisir. */
static void CALLBACK OnForegroundChange(HWINEVENTHOOK hk, DWORD ev, HWND hw, LONG obj, LONG child, DWORD tid, DWORD t) {
    (void)hk; (void)ev; (void)hw; (void)obj; (void)child; (void)tid; (void)t;
    if (!g_ov.on || !g_ovWnd) return;
    BringToTop();
    g_ovTopBurstUntil = GetTickCount64() + 2000;
}

static LRESULT CALLBACK OverlayProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_CLOSE) return 0; /* panel yalnizca Ayarlar'dan kapatilir; disaridan gelen kapatma yok sayilir */
    if (m == WM_TIMER && w == OV_TIMER_ID) { OverlayTick(); return 0; }
    if (m == WM_DISPLAYCHANGE || m == WM_SETTINGCHANGE) {
        /* cozunurluk (tam ekran oyunun mod degisimi) veya gorev cubugu degisti: konumu yeniden hesapla */
        g_ovLastCorner = -1;
        if (g_ov.on) PostMessageW(h, WM_TIMER, OV_TIMER_ID, 0);
        g_ovLastTick = 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static int EnsureWindow(void) {
    if (g_ovWnd) return 1;
    static int registered = 0;
    if (!registered) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof wc);
        wc.lpfnWndProc = OverlayProc;
        wc.hInstance = g_inst;
        wc.lpszClassName = L"PRT_Overlay";
        RegisterClassW(&wc);
        registered = 1;
    }
    g_ovWnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                              L"PRT_Overlay", L"Polling Rate Test overlay", WS_POPUP, 0, 0, 1, 1, NULL, NULL, g_inst, NULL);
    if (!g_ovWnd) return 0;
    /* gri tonlamali yumusatma: ClearType'in renkli kenarlari saydam zeminde bozuk gorunur */
    if (!g_ovLabelFont)
        g_ovLabelFont = CreateFontW(-S(12), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (!g_ovValueFont)
        g_ovValueFont = CreateFontW(-S(17), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    return 1;
}

static void SetLive(int on) {
    if (on) {
        SetTimer(g_ovWnd, OV_TIMER_ID, OV_TIMER_MS, NULL);
        if (!g_ovFgHook)
            g_ovFgHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, OnForegroundChange, 0, 0,
                                         WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    } else {
        if (g_ovWnd) KillTimer(g_ovWnd, OV_TIMER_ID);
        if (g_ovFgHook) { UnhookWinEvent(g_ovFgHook); g_ovFgHook = NULL; }
    }
}

void OverlayDestroy(void) {
    SetLive(0);
    if (g_ovWnd) { DestroyWindow(g_ovWnd); g_ovWnd = NULL; }
    if (g_ovLabelFont) { DeleteObject(g_ovLabelFont); g_ovLabelFont = NULL; }
    if (g_ovValueFont) { DeleteObject(g_ovValueFont); g_ovValueFont = NULL; }
}

/* ---------------------------------------------------------------- degerler */
typedef struct { const WCHAR *label; WCHAR value[48]; int live; } OvLine;

/* fare / kumanda: secili (kilitli) cihaz varsa o, yoksa en hizli aktif gercek cihaz */
static double RecentRate(const Dev *d, ULONGLONG now) {
    if (d->len <= 0 || now - d->lastActive > 600) return -1;
    int cnt = 0;
    double ms = 0;
    for (int k = 0; k < 3 && k < d->len; k++) {
        const WinRec *w = &d->hist[(d->head - 1 - k + HIST * 2) % HIST];
        cnt += w->cnt;
        ms += w->ms;
    }
    return ms > 0 ? cnt * 1000.0 / ms : -1;
}

static int Gather(OvLine *ln) {
    int n = 0;
    ULONGLONG now = GetTickCount64();
    double rM = -1, rP = -1;
    float rK = -1;
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_ndev; i++) {
        const Dev *d = &g_dev[i];
        if (d->isVirtual || d->removed || !d->h) continue;
        if (d->type == RIM_TYPEMOUSE) {
            double r = RecentRate(d, now);
            if (r > rM) rM = r;
        } else if (d->type == RIM_PAD) {
            double r = RecentRate(d, now);
            if (r > rP) rP = r;
        } else if (d->type == RIM_TYPEKEYBOARD) {
            if (d->kbRate > rK) rK = d->kbRate;
        }
    }
    LeaveCriticalSection(&g_cs);

    if (g_ov.mask & CAP_M) {
        ln[n].label = Tr(STR_TAB_MOUSE);
        ln[n].live = rM > 0;
        if (rM > 0) swprintf_s(ln[n].value, 48, L"%.0f Hz", rM); else wcscpy_s(ln[n].value, 48, L"—");
        n++;
    }
    if (g_ov.mask & CAP_K) {
        ln[n].label = Tr(STR_TAB_KB);
        ln[n].live = rK >= 0.5f;
        if (rK >= 0.5f) swprintf_s(ln[n].value, 48, Tr(STR_OV_KB_FMT), rK); else wcscpy_s(ln[n].value, 48, L"—");
        n++;
    }
    if (g_ov.mask & CAP_P) {
        ln[n].label = Tr(STR_TAB_PAD);
        ln[n].live = rP > 0;
        if (rP > 0) swprintf_s(ln[n].value, 48, L"%.0f Hz", rP); else wcscpy_s(ln[n].value, 48, L"—");
        n++;
    }
    return n;
}

/* ---------------------------------------------------------------- cizim */
static void Render(const OvLine *ln, int n) {
    const int pad = S(10), lineH = S(24), labelW = S(78), valueW = S(104);
    const int W = pad * 2 + labelW + valueW, H = pad * 2 + lineH * n;

    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H; /* ustten asagi */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HDC sdc = GetDC(NULL);
    HDC mdc = CreateCompatibleDC(sdc);
    HBITMAP dib = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!dib || !bits) {
        if (dib) DeleteObject(dib);
        DeleteDC(mdc);
        ReleaseDC(NULL, sdc);
        return;
    }
    HGDIOBJ oldBmp = SelectObject(mdc, dib);
    memset(bits, 0, (size_t)W * H * 4);

    /* Etiketler kirmizi, degerler yesil kanala cizilir: kanal = o metnin kaplama orani.
     * Boylece iki farkli renk tek gecisle saydamliga cevrilir. */
    SetBkMode(mdc, TRANSPARENT);
    for (int i = 0; i < n; i++) {
        int y = pad + i * lineH;
        RECT rl = {pad, y, pad + labelW, y + lineH};
        RECT rv = {pad + labelW, y, pad + labelW + valueW, y + lineH};
        SelectObject(mdc, g_ovLabelFont);
        SetTextColor(mdc, RGB(255, 0, 0));
        SetTextCharacterExtra(mdc, S(1));
        DrawTextW(mdc, ln[i].label, -1, &rl, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SetTextCharacterExtra(mdc, 0);
        SelectObject(mdc, g_ovValueFont);
        SetTextColor(mdc, ln[i].live ? RGB(0, 255, 0) : RGB(0, 120, 0));
        DrawTextW(mdc, ln[i].value, -1, &rv, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    GdiFlush();

    /* kaplama -> premultiplied BGRA; metin cevresinde 1 px koyu dis cizgi */
    BYTE *px = (BYTE *)bits;
    BYTE *cov = (BYTE *)malloc((size_t)W * H);
    if (cov) {
        for (int i = 0; i < W * H; i++) {
            BYTE r = px[i * 4 + 2], g = px[i * 4 + 1];
            cov[i] = r > g ? r : g;
        }
        const int rad = S(1) < 1 ? 1 : S(1);
        const BYTE bgA = g_ov.dimBg ? 150 : 0;
        const double lc[3] = {GetBValue(C_DIM), GetGValue(C_DIM), GetRValue(C_DIM)};   /* B, G, R */
        const double vc[3] = {GetBValue(C_TEXT), GetGValue(C_TEXT), GetRValue(C_TEXT)};
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                int i = y * W + x;
                double aL = px[i * 4 + 2] / 255.0, aV = px[i * 4 + 1] / 255.0;
                double at = cov[i] / 255.0;
                int o = 0;
                for (int dy = -rad; dy <= rad; dy++)
                    for (int dx = -rad; dx <= rad; dx++) {
                        int xx = x + dx, yy = y + dy;
                        if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
                        if (cov[yy * W + xx] > o) o = cov[yy * W + xx];
                    }
                double ab = o * 0.80 / 255.0;
                if (bgA / 255.0 > ab) ab = bgA / 255.0;
                double a = at + ab * (1.0 - at);
                for (int c = 0; c < 3; c++) {
                    double v = lc[c] * aL + vc[c] * aV; /* premultiplied (siyah zemin 0 katki) */
                    px[i * 4 + c] = (BYTE)(v > 255 ? 255 : v);
                }
                px[i * 4 + 3] = (BYTE)(a * 255.0 + 0.5);
            }
        free(cov);
    }

    /* konum: birincil ekranin calisma alani, secilen kose */
    MONITORINFO mi;
    mi.cbSize = sizeof mi;
    POINT origin = {0, 0};
    GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &mi);
    RECT wa = mi.rcWork;
    int margin = S(16);
    POINT pos;
    pos.x = (g_ov.corner == 1 || g_ov.corner == 3) ? wa.right - W - margin : wa.left + margin;
    pos.y = (g_ov.corner >= 2) ? wa.bottom - H - margin : wa.top + margin;
    SIZE size = {W, H};
    POINT src = {0, 0};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_ovWnd, sdc, &pos, &size, mdc, &src, 0, &bf, ULW_ALPHA);

    SelectObject(mdc, oldBmp);
    DeleteObject(dib);
    DeleteDC(mdc);
    ReleaseDC(NULL, sdc);
}

static void Refresh(int force) {
    OvLine ln[3];
    int n = Gather(ln);
    if (n == 0) { ShowWindow(g_ovWnd, SW_HIDE); g_ovLastText[0] = 0; return; }
    WCHAR key[256];
    key[0] = 0;
    for (int i = 0; i < n; i++) {
        wcscat_s(key, 256, ln[i].value);
        wcscat_s(key, 256, ln[i].live ? L"|1|" : L"|0|");
    }
    if (force || wcscmp(key, g_ovLastText) != 0 || g_ov.corner != g_ovLastCorner || g_ov.dimBg != g_ovLastDim) {
        Render(ln, n);
        wcscpy_s(g_ovLastText, 256, key);
        g_ovLastCorner = g_ov.corner;
        g_ovLastDim = g_ov.dimBg;
    }
    if (!IsWindowVisible(g_ovWnd)) ShowWindow(g_ovWnd, SW_SHOWNOACTIVATE);
}

void OverlayApply(void) {
    UpdateCaptureExtra();
    if (!g_ov.on) {
        SetLive(0);
        if (g_ovWnd) ShowWindow(g_ovWnd, SW_HIDE);
        return;
    }
    if (!EnsureWindow()) return;
    SetLive(1);
    Refresh(1);
    BringToTop();
}

void OverlayTick(void) {
    if (!g_ov.on || !g_ovWnd) return;
    ULONGLONG now = GetTickCount64();
    if (now - g_ovLastTick < 200) return; /* 5 kez/sn yeterli; gozle okunabilir kalir */
    g_ovLastTick = now;
    Refresh(0);
    /* tam ekran / kenarliksiz oyunlar ve baska "her zaman ustte" pencereler one gectiginde
     * ustte kalmak icin yeniden one al: on plan degisiminden sonra 2 sn sik, sonra 1 sn'de bir */
    if (now < g_ovTopBurstUntil || now - g_ovLastTop >= 1000) {
        g_ovLastTop = now;
        BringToTop();
    }
}
