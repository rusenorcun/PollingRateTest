/*
 * Polling Rate Test - ayarlarin kaydi / persisted settings
 *
 * %APPDATA%\PollingRateTest\settings.ini: son sekme, pencere konumu / boyutu,
 * tani satiri, grafik gorunumu ve her sekmede kilitli cihazin aygit yolu.
 * Olcum verisi veya tus bilgisi yazilmaz.
 */
#include "app.h"

WCHAR g_pendingLock[NTABS][600];

static int SettingsPath(WCHAR *out, int n) {
    WCHAR dir[MAX_PATH];
    DWORD r = GetEnvironmentVariableW(L"APPDATA", dir, MAX_PATH);
    if (r == 0 || r >= MAX_PATH - 40) return 0;
    if (wcscat_s(dir, MAX_PATH, L"\\PollingRateTest") != 0) return 0;
    CreateDirectoryW(dir, NULL); /* zaten varsa hata yok sayilir */
    return swprintf_s(out, n, L"%s\\settings.ini", dir) > 0;
}

static int ReadInt(const WCHAR *ini, const WCHAR *sec, const WCHAR *key, int def) {
    return (int)GetPrivateProfileIntW(sec, key, def, ini);
}

static void WriteInt(const WCHAR *ini, const WCHAR *sec, const WCHAR *key, int v) {
    WCHAR t[32];
    swprintf_s(t, 32, L"%d", v);
    WritePrivateProfileStringW(sec, key, t, ini);
}

ULONGLONG SettingsGetU64(const WCHAR *sec, const WCHAR *key) {
    WCHAR ini[MAX_PATH], t[32];
    if (!SettingsPath(ini, MAX_PATH)) return 0;
    GetPrivateProfileStringW(sec, key, L"", t, 32, ini);
    return t[0] ? _wcstoui64(t, NULL, 10) : 0;
}

void SettingsSetU64(const WCHAR *sec, const WCHAR *key, ULONGLONG v) {
    WCHAR ini[MAX_PATH], t[32];
    if (!SettingsPath(ini, MAX_PATH)) return;
    swprintf_s(t, 32, L"%llu", v);
    WritePrivateProfileStringW(sec, key, t, ini);
}

void LoadSettings(SavedPlacement *pl) {
    memset(pl, 0, sizeof *pl);
    memset(g_pendingLock, 0, sizeof g_pendingLock);
    WCHAR ini[MAX_PATH];
    if (!SettingsPath(ini, MAX_PATH)) return;
    if (GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) return;

    int tab = ReadInt(ini, L"ui", L"tab", 0);
    if (tab >= 0 && tab < NTABS) g_tab = tab;
    g_diagOn = ReadInt(ini, L"ui", L"diag", 0) ? 1 : 0;
    g_view = ReadInt(ini, L"ui", L"view", 0);
    if (g_view < 0 || g_view > 2) g_view = 0;
    g_kbView = ReadInt(ini, L"ui", L"kbview", 0) ? 1 : 0;
    g_ov.on = ReadInt(ini, L"overlay", L"on", 0) ? 1 : 0;
    g_ov.corner = ReadInt(ini, L"overlay", L"corner", 1) & 3;
    g_ov.mask = ReadInt(ini, L"overlay", L"show", CAP_M | CAP_K | CAP_P) & (CAP_M | CAP_K | CAP_P);
    g_ov.dimBg = ReadInt(ini, L"overlay", L"dim", 0) ? 1 : 0;
    g_ov.size = ReadInt(ini, L"overlay", L"size", 1);
    if (g_ov.size < 0 || g_ov.size > 3) g_ov.size = 1;
    GetPrivateProfileStringW(L"overlay", L"monitor", L"", g_ov.monitor, 32, ini);

    for (int t = 0; t < NTABS; t++) {
        WCHAR key[16];
        swprintf_s(key, 16, L"tab%d", t);
        GetPrivateProfileStringW(L"lock", key, L"", g_pendingLock[t], 600, ini);
    }

    RECT r;
    r.left = ReadInt(ini, L"window", L"left", 0);
    r.top = ReadInt(ini, L"window", L"top", 0);
    r.right = ReadInt(ini, L"window", L"right", 0);
    r.bottom = ReadInt(ini, L"window", L"bottom", 0);
    int dpi = ReadInt(ini, L"window", L"dpi", 0);
    /* Gecersiz, ekran disinda kalan veya baska DPI'da kaydedilmis konum yok sayilir. */
    if (dpi == g_dpi && r.right - r.left >= S(400) && r.bottom - r.top >= S(300) &&
        MonitorFromRect(&r, MONITOR_DEFAULTTONULL) != NULL) {
        pl->valid = 1;
        pl->wp.length = sizeof pl->wp;
        pl->wp.rcNormalPosition = r;
        pl->wp.showCmd = ReadInt(ini, L"window", L"maximized", 0) ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
    }
}

void SaveSettings(HWND h) {
    WCHAR ini[MAX_PATH];
    if (!SettingsPath(ini, MAX_PATH)) return;
    WriteInt(ini, L"ui", L"tab", g_tab);
    WriteInt(ini, L"ui", L"diag", g_diagOn);
    WriteInt(ini, L"ui", L"view", g_view);
    WriteInt(ini, L"ui", L"kbview", g_kbView);
    WriteInt(ini, L"overlay", L"on", g_ov.on);
    WriteInt(ini, L"overlay", L"corner", g_ov.corner);
    WriteInt(ini, L"overlay", L"show", g_ov.mask);
    WriteInt(ini, L"overlay", L"dim", g_ov.dimBg);
    WriteInt(ini, L"overlay", L"size", g_ov.size);
    WritePrivateProfileStringW(L"overlay", L"monitor", g_ov.monitor, ini);

    /* Kilitli cihazlar: aygit yolu (VID/PID ve arayuzu icerir) kaydedilir. Kilit henuz
     * geri yuklenmediyse (cihaz takili degil) bekleyen yol korunur. */
    EnterCriticalSection(&g_cs);
    for (int t = 0; t < NTABS; t++) {
        WCHAR key[16];
        swprintf_s(key, 16, L"tab%d", t);
        const WCHAR *path = g_pendingLock[t];
        if (g_lockedT[t] && g_selT[t] >= 0 && g_selT[t] < g_ndev) path = g_dev[g_selT[t]].path;
        WritePrivateProfileStringW(L"lock", key, path, ini);
    }
    LeaveCriticalSection(&g_cs);

    WINDOWPLACEMENT wp;
    memset(&wp, 0, sizeof wp);
    wp.length = sizeof wp;
    if (h && GetWindowPlacement(h, &wp)) {
        WriteInt(ini, L"window", L"left", wp.rcNormalPosition.left);
        WriteInt(ini, L"window", L"top", wp.rcNormalPosition.top);
        WriteInt(ini, L"window", L"right", wp.rcNormalPosition.right);
        WriteInt(ini, L"window", L"bottom", wp.rcNormalPosition.bottom);
        WriteInt(ini, L"window", L"maximized", wp.showCmd == SW_SHOWMAXIMIZED || IsZoomed(h));
        WriteInt(ini, L"window", L"dpi", g_dpi);
    }
}
