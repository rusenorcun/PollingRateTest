/*
 * Polling Rate Test - Raw Input olcumu / raw input capture
 */
#include "app.h"

/* ======================================================================
 *  Giris is parcacigi
 * ====================================================================== */
static int FindOrAddDev(HANDLE h, int type) {
    static int cache = -1;
    if (cache >= 0 && cache < g_ndev && g_dev[cache].h == h && g_dev[cache].type == type) return cache;
    for (int i = 0; i < g_ndev; i++)
        if (g_dev[i].h == h && g_dev[i].type == type) { cache = i; return i; }
    if (g_ndev >= MAXDEV) return -1;
    Dev *tmp = (Dev *)calloc(1, sizeof(Dev));
    if (!tmp) return -1;
    tmp->h = h;
    tmp->type = type;
    QueryDevInfo(tmp);
    EnterCriticalSection(&g_cs);
    g_dev[g_ndev] = *tmp;
    int idx = g_ndev++;
    LeaveCriticalSection(&g_cs);
    free(tmp);
    cache = idx;
    return idx;
}

static void EnumerateDevices(void) {
    UINT n = 0;
    if (GetRawInputDeviceList(NULL, &n, sizeof(RAWINPUTDEVICELIST)) != 0 || n == 0) return;
    RAWINPUTDEVICELIST *list = (RAWINPUTDEVICELIST *)calloc(n, sizeof(RAWINPUTDEVICELIST));
    if (!list) return;
    UINT got = GetRawInputDeviceList(list, &n, sizeof(RAWINPUTDEVICELIST));
    if (got != (UINT)-1)
        for (UINT i = 0; i < got; i++)
            if (list[i].dwType == RIM_TYPEMOUSE || list[i].dwType == RIM_TYPEKEYBOARD)
                FindOrAddDev(list[i].hDevice, (int)list[i].dwType);
    free(list);
}

static LARGE_INTEGER g_qpf, g_winStart;
static HWND g_inputHwnd = NULL;

/* Klavye olayi: yalnizca ZAMANI kullanilir. Hangi tusa basildigi hicbir
 * yerde saklanmaz; tus kodu sadece o anki "basili mi" bitini (otomatik
 * tekrari ayiklamak icin) gunceller. Pencere onde degilse olay yok sayilir. */
static void ProcessKeyboard(const RAWINPUT *ri) {
    if (!g_kbActive || g_paused) return;
    HANDLE h = ri->header.hDevice;
    if (h == NULL) return;                       /* yazilimsal (SendInput) girisler */
    static int lostFocus = 0;
    if (GetForegroundWindow() != g_hwnd) { lostFocus = 1; return; } /* arka planda dinleme yok */
    if (lostFocus) {
        /* odak disindayken kacirilan birakma olaylari yuzunden takili kalan tuslari temizle */
        lostFocus = 0;
        EnterCriticalSection(&g_cs);
        for (int j = 0; j < g_ndev; j++) {
            memset(g_dev[j].down, 0, sizeof g_dev[j].down);
            g_dev[j].lastQpc = 0;
        }
        LeaveCriticalSection(&g_cs);
    }
    const RAWKEYBOARD *k = &ri->data.keyboard;
    if (k->VKey == 0xFF) return;                 /* E1/sahte olaylar */
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    int i = FindOrAddDev(h, RIM_TYPEKEYBOARD);
    if (i < 0) return;
    unsigned key = (k->MakeCode & 0xFF) | ((k->Flags & RI_KEY_E0) ? 0x100 : 0);
    int isBreak = (k->Flags & RI_KEY_BREAK) != 0;
    EnterCriticalSection(&g_cs);
    Dev *d = &g_dev[i];
    unsigned char bit = (unsigned char)(1u << (key & 7));
    int wasDown = (d->down[key >> 3] & bit) != 0;
    if (isBreak) d->down[key >> 3] &= (unsigned char)~bit;
    else d->down[key >> 3] |= bit;
    if (!isBreak && wasDown) { LeaveCriticalSection(&g_cs); return; } /* otomatik tekrar */
    if (d->lastQpc) {
        double us = (double)(now.QuadPart - d->lastQpc) * 1e6 / (double)g_qpf.QuadPart;
        if (us < KB_SAME_US) d->kbSame++;
        else if (us < KB_MAX_US) {
            d->iv[d->ivHead] = (float)us;
            d->ivHead = (d->ivHead + 1) % KB_IV;
            if (d->ivLen < KB_IV) d->ivLen++;
        }
    }
    d->lastQpc = now.QuadPart;
    d->kbEvents++;
    d->lastActive = GetTickCount64();
    LeaveCriticalSection(&g_cs);
}

static void SetKeyboardCapture(int on) {
    RAWINPUTDEVICE rid;
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x06;
    if (on) {
        /* INPUTSINK yalnizca olaylarin bu is parcacigina ulasmasi icin;
         * ProcessKeyboard pencere onde degilse her olayi atar. */
        rid.dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
        rid.hwndTarget = g_inputHwnd;
        if (!RegisterRawInputDevices(&rid, 1, sizeof rid)) {
            rid.dwFlags = RIDEV_INPUTSINK;
            RegisterRawInputDevices(&rid, 1, sizeof rid);
        }
        InterlockedExchange(&g_kbActive, 1);
    } else {
        InterlockedExchange(&g_kbActive, 0);
        rid.dwFlags = RIDEV_REMOVE;
        rid.hwndTarget = NULL;
        RegisterRawInputDevices(&rid, 1, sizeof rid);
        /* basili tus durumunu unut */
        EnterCriticalSection(&g_cs);
        for (int i = 0; i < g_ndev; i++) {
            memset(g_dev[i].down, 0, sizeof g_dev[i].down);
            g_dev[i].lastQpc = 0;
        }
        LeaveCriticalSection(&g_cs);
    }
}

static inline void ProcessRaw(const RAWINPUT *ri) {
    if (ri->header.dwType == RIM_TYPEKEYBOARD) { ProcessKeyboard(ri); return; }
    if (ri->header.dwType != RIM_TYPEMOUSE) return;
    int i = FindOrAddDev(ri->header.hDevice, RIM_TYPEMOUSE);
    if (i >= 0) g_dev[i].winCount++;
}

static void Rollover(int force) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double el = (double)(now.QuadPart - g_winStart.QuadPart) * 1000.0 / (double)g_qpf.QuadPart;
    if (el < WIN_MS && !force) return;
    ULONGLONG tick = GetTickCount64();
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_ndev; i++) {
        Dev *d = &g_dev[i];
        if (d->type != RIM_TYPEMOUSE) continue;
        int c = d->winCount;
        d->winCount = 0;
        if (g_paused) continue;
        d->hist[d->head].cnt = c;
        d->hist[d->head].ms = (float)el;
        d->head = (d->head + 1) % HIST;
        if (d->len < HIST) d->len++;
        d->total += c;
        d->lastRate = c * 1000.0 / el;
        if (c > 0) d->lastActive = tick;
    }
    LeaveCriticalSection(&g_cs);
    g_winStart = now;
}

static LRESULT CALLBACK InputWndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) {
        __declspec(align(8)) BYTE buf[256];
        UINT sz = sizeof(buf);
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, buf, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1)
            ProcessRaw((RAWINPUT *)buf);
        return DefWindowProcW(h, m, w, l);
    }
    if (m == WM_INPUT_DEVICE_CHANGE) {
        HANDLE dev = (HANDLE)l;
        if (w == GIDC_ARRIVAL) {
            RID_DEVICE_INFO info;
            memset(&info, 0, sizeof info);
            info.cbSize = sizeof info;
            UINT sz = sizeof info;
            if (GetRawInputDeviceInfoW(dev, RIDI_DEVICEINFO, &info, &sz) != (UINT)-1 &&
                (info.dwType == RIM_TYPEMOUSE || info.dwType == RIM_TYPEKEYBOARD)) {
                int i = FindOrAddDev(dev, (int)info.dwType);
                if (i >= 0) { EnterCriticalSection(&g_cs); g_dev[i].removed = 0; LeaveCriticalSection(&g_cs); }
            }
        } else if (w == GIDC_REMOVAL) {
            EnterCriticalSection(&g_cs);
            for (int i = 0; i < g_ndev; i++)
                if (g_dev[i].h == dev) g_dev[i].removed = 1;
            LeaveCriticalSection(&g_cs);
        }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

DWORD WINAPI InputThread(LPVOID param) {
    (void)param;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    WNDCLASSW wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = InputWndProc;
    wc.hInstance = g_inst;
    wc.lpszClassName = L"PRT_InputSink";
    RegisterClassW(&wc);
    HWND hw = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, g_inst, NULL);
    g_inputHwnd = hw;
    QueryPerformanceFrequency(&g_qpf);
    RAWINPUTDEVICE rid;
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;
    rid.dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
    rid.hwndTarget = hw;
    if (!RegisterRawInputDevices(&rid, 1, sizeof rid)) {
        rid.dwFlags = RIDEV_INPUTSINK;
        RegisterRawInputDevices(&rid, 1, sizeof rid);
    }
    EnumerateDevices();

    const UINT BUFSZ = 512 * 1024;
    BYTE *buf = (BYTE *)VirtualAlloc(NULL, BUFSZ, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    QueryPerformanceCounter(&g_winStart);

    for (;;) {
        MsgWaitForMultipleObjectsEx(0, NULL, 5, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (buf) {
            for (;;) {
                UINT sz = BUFSZ;
                UINT n = GetRawInputBuffer((PRAWINPUT)buf, &sz, sizeof(RAWINPUTHEADER));
                if (n == 0 || n == (UINT)-1) break;
                PRAWINPUT ri = (PRAWINPUT)buf;
                for (UINT i = 0; i < n; i++) {
                    ProcessRaw(ri);
                    ri = NEXTRAWINPUTBLOCK(ri);
                }
            }
        }
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto done;
            if (msg.hwnd == NULL && msg.message == WM_APP_KB) { SetKeyboardCapture((int)msg.wParam); continue; }
            DispatchMessageW(&msg);
        }
        Rollover(0);
    }
done:
    SetKeyboardCapture(0);
    rid.dwFlags = RIDEV_REMOVE;
    rid.hwndTarget = NULL;
    RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (buf) VirtualFree(buf, 0, MEM_RELEASE);
    DestroyWindow(hw);
    return 0;
}
