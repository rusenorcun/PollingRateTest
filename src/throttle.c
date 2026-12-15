/*
 * Polling Rate Test - Windows 11 arka plan fare kisitlamasi / background raw mouse throttle
 *
 * Windows 11 (2023 guncellemesinden beri), on planda baska bir uygulama varken arka
 * plandaki ham giris (Raw Input, RIDEV_INPUTSINK) dinleyicilerine gelen fare raporlarini
 * birlestirip ~125 Hz'e (8 ms) indirir. Ekran paneli tam da bu durumda calistigi icin
 * odak baska bir penceredeyken 8000 Hz fare ~125 Hz gorunur.
 *
 * Kisitlama kullanici ayaridir: HKCU\Control Panel\Mouse\RawMouseThrottleEnabled
 * (DWORD, deger yoksa = acik). Ad win32kbase.sys icinde dogrulandi. Windows bu degeri
 * oturum acilisinda okur; bu yuzden degisiklik oturum yeniden acilinca etkinlesir.
 * Degistirme yalnizca kullanicinin onayiyla yapilir (ThrottleConfirm / Ayarlar), geri
 * almak degeri siler (Windows varsayilani). Yonetici izni gerekmez.
 *
 * "Beklemede" tespiti: degisikligin zamani settings.ini'ye yazilir ve oturumun acilis
 * zamaniyla karsilastirilir.
 */
#include "app.h"
#include <wtsapi32.h>
#pragma comment(lib, "advapi32.lib")

static const WCHAR kKey[] = L"Control Panel\\Mouse";
static const WCHAR kVal[] = L"RawMouseThrottleEnabled";

/* Windows 11 (derleme >= 22000) mi: kisitlama yalnizca orada var. */
static int IsWin11(void) {
    static int cached = -1;
    if (cached >= 0) return cached;
    cached = 0;
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    typedef LONG(WINAPI * PFN)(PRTL_OSVERSIONINFOW);
    PFN pGet = nt ? (PFN)GetProcAddress(nt, "RtlGetVersion") : NULL;
    if (pGet) {
        RTL_OSVERSIONINFOW v;
        memset(&v, 0, sizeof v);
        v.dwOSVersionInfoSize = sizeof v;
        if (pGet(&v) == 0 && v.dwMajorVersion >= 10 && v.dwBuildNumber >= 22000) cached = 1;
    }
    return cached;
}

static ULONGLONG NowFileTime(void) {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
}

/* Bu oturumun acilis zamani (FILETIME). Alinamazsa sistemin acilis zamani. */
static ULONGLONG LogonFileTime(void) {
    static ULONGLONG cached = 0;
    if (cached) return cached;
    HMODULE w = LoadSystemDll(L"wtsapi32.dll");
    typedef BOOL(WINAPI * PFN_Query)(HANDLE, DWORD, WTS_INFO_CLASS, LPWSTR *, DWORD *);
    typedef void(WINAPI * PFN_Free)(PVOID);
    PFN_Query pQuery = w ? (PFN_Query)GetProcAddress(w, "WTSQuerySessionInformationW") : NULL;
    PFN_Free pFree = w ? (PFN_Free)GetProcAddress(w, "WTSFreeMemory") : NULL;
    if (pQuery && pFree) {
        LPWSTR buf = NULL;
        DWORD n = 0;
        if (pQuery(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfo, &buf, &n) && buf) {
            if (n >= sizeof(WTSINFOW)) cached = (ULONGLONG)((WTSINFOW *)buf)->LogonTime.QuadPart;
            pFree(buf);
        }
    }
    if (!cached) cached = NowFileTime() - GetTickCount64() * 10000ULL;
    return cached;
}

/* Kayit defterinde kisitlama kapali mi (deger var ve 0). */
static int RegSaysOff(void) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kKey, 0, KEY_QUERY_VALUE, &k) != ERROR_SUCCESS) return 0;
    DWORD type = 0, v = 1, sz = sizeof v;
    LONG r = RegQueryValueExW(k, kVal, NULL, &type, (BYTE *)&v, &sz);
    RegCloseKey(k);
    return r == ERROR_SUCCESS && type == REG_DWORD && sz == sizeof v && v == 0;
}

static int g_thrCache = -1;
static ULONGLONG g_thrCacheTick = 0;
static volatile LONG g_thrLimits = 0;

int ThrottleState(void) {
    if (!IsWin11()) { InterlockedExchange(&g_thrLimits, 0); return THR_NA; }
    ULONGLONG t = GetTickCount64();
    if (g_thrCache >= 0 && t - g_thrCacheTick < 1000) return g_thrCache;
    int off = RegSaysOff();
    /* Bu uygulama degeri bu oturum acildiktan sonra degistirdiyse ve deger hala oyleyse,
     * Windows henuz eski degeri kullaniyordur. */
    ULONGLONG changed = SettingsGetU64(L"throttle", L"changed");
    int to = (int)SettingsGetU64(L"throttle", L"to"); /* 1 = kapattik, 2 = geri aldik */
    int pending = changed && changed > LogonFileTime() && ((to == 1) == off);
    g_thrCache = pending ? (off ? THR_PENDING_OFF : THR_PENDING_ON) : (off ? THR_OFF : THR_ON);
    g_thrCacheTick = t;
    InterlockedExchange(&g_thrLimits, (g_thrCache == THR_ON || g_thrCache == THR_PENDING_OFF) ? 1 : 0);
    return g_thrCache;
}

int ThrottleLimitsNow(void) {
    int s = ThrottleState();
    return s == THR_ON || s == THR_PENDING_OFF;
}

int ThrottleLimitsCached(void) {
    return InterlockedCompareExchange(&g_thrLimits, 0, 0) != 0;
}

int ThrottleSetDisabled(int off) {
    g_thrCache = -1;
    int prev = ThrottleState(); /* degisiklikten onceki durum */
    HKEY k;
    LONG r;
    if (off) {
        r = RegCreateKeyExW(HKEY_CURRENT_USER, kKey, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL);
        if (r != ERROR_SUCCESS) return 0;
        DWORD v = 0;
        r = RegSetValueExW(k, kVal, 0, REG_DWORD, (const BYTE *)&v, sizeof v);
    } else {
        r = RegOpenKeyExW(HKEY_CURRENT_USER, kKey, 0, KEY_SET_VALUE, &k);
        if (r != ERROR_SUCCESS) return r == ERROR_FILE_NOT_FOUND;
        r = RegDeleteValueW(k, kVal); /* deger yok = Windows varsayilani (acik) */
        if (r == ERROR_FILE_NOT_FOUND) r = ERROR_SUCCESS;
    }
    RegCloseKey(k);
    if (r != ERROR_SUCCESS) return 0;
    /* Henuz etkinlesmemis bir degisikligi geri aliyorsak oturumdaki deger zaten istenen:
     * beklemede bir sey kalmaz. Aksi halde degisiklik oturum yeniden acilinca etkinlesir. */
    int undoPending = (off && prev == THR_PENDING_ON) || (!off && prev == THR_PENDING_OFF);
    SettingsSetU64(L"throttle", L"changed", undoPending ? 0 : NowFileTime());
    SettingsSetU64(L"throttle", L"to", off ? 1 : 2);
    g_thrCache = -1;
    (void)ThrottleState();
    return 1;
}

int ThrottleConfirm(HWND owner) {
    int s = ThrottleState();
    if (s != THR_ON && s != THR_PENDING_ON) {
        if (s == THR_PENDING_OFF) ShowToast(Tr(STR_TOAST_THR_PENDING));
        return 1;
    }
    int r = MessageBoxW(owner, Tr(STR_THR_DLG), Tr(STR_THR_DLG_TITLE), MB_YESNOCANCEL | MB_ICONINFORMATION | MB_DEFBUTTON1);
    if (r == IDCANCEL) return 0;
    if (r == IDYES) {
        if (ThrottleSetDisabled(1))
            ShowToast(ThrottleState() == THR_OFF ? Tr(STR_TOAST_OV_ON) : Tr(STR_TOAST_THR_PENDING));
        else
            ShowToast(Tr(STR_THR_WRITE_FAIL));
    }
    return 1;
}
