/*
 * Polling Rate Test - uzun sureli kayit ve disa aktarma / long-term logging and export
 *
 * Kayit (L): fare / kumanda sekmesinde her cihazin 100 ms pencereleri CSV'ye yazilir
 * (yalnizca rapor gelen pencereler) ve her dakika icin bir ozet satiri eklenir.
 * Dosya yazimi arayuz is parcaciginda yapilir; giris is parcacigi hic beklemez.
 * Disa aktarma (E): secili cihazin son 60 sn'si, istatistikleri ve aralik dagilimi JSON.
 * Klavyede yalnizca tus olaylari arasi SURELER yazilir; tus kodu hicbir yerde tutulmaz.
 */
#include "app.h"
#include "version.h"

#define SUM_MAX 700 /* dakika basina en fazla pencere (600) + pay */

static struct {
    int on;
    FILE *fw, *fs;
    ULONGLONG startTick, lastFlush, minuteStart;
    int minuteNo;
    unsigned long lastSeq[MAXDEV];
    float sumHz[MAXDEV][SUM_MAX];
    int sumN[MAXDEV], sumBg[MAXDEV];
    WCHAR label[MAXDEV][200]; /* "uretici ad" (CSV icin) */
    WCHAR ids[MAXDEV][16];
    WCHAR conn[MAXDEV][32];
    WCHAR sep[4], dec[4];
    WCHAR dir[MAX_PATH];
} L;

/* ---------------------------------------------------------------- yardimcilar */
static void PutW(FILE *f, const WCHAR *s) {
    char buf[2048];
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, buf, sizeof buf, NULL, NULL);
    if (n > 1) fwrite(buf, 1, (size_t)(n - 1), f);
}

static void PutCsvField(FILE *f, const WCHAR *s) {
    WCHAR t[512];
    int o = 0;
    t[o++] = L'"';
    for (; *s && o < 508; s++) {
        if (*s == L'"') t[o++] = L'"';
        t[o++] = *s;
    }
    t[o++] = L'"';
    t[o] = 0;
    PutW(f, t);
}

static void PutNum(FILE *f, double v, int decimals) {
    WCHAR t[64];
    swprintf_s(t, 64, L"%.*f", decimals, v);
    if (L.dec[0] && L.dec[0] != L'.')
        for (WCHAR *p = t; *p; p++)
            if (*p == L'.') *p = L.dec[0];
    PutW(f, t);
}

static void PutJsonStr(FILE *f, const WCHAR *s) {
    WCHAR t[1024];
    int o = 0;
    t[o++] = L'"';
    for (; *s && o < 1010; s++) {
        if (*s == L'"' || *s == L'\\') { t[o++] = L'\\'; t[o++] = *s; }
        else if (*s < 0x20) o += swprintf_s(t + o, 1024 - o, L"\\u%04x", (unsigned)*s);
        else t[o++] = *s;
    }
    t[o++] = L'"';
    t[o] = 0;
    PutW(f, t);
}

/* Belgeler\PollingRateTest (OneDrive yonlendirmesi dahil), olmazsa %USERPROFILE%\Documents. */
int GetOutputDir(WCHAR *out, int n) {
    WCHAR base[MAX_PATH] = L"";
    HMODULE sh = LoadSystemDll(L"shell32.dll");
    HMODULE ole = LoadSystemDll(L"ole32.dll");
    typedef HRESULT(WINAPI * PFN_KF)(REFGUID, DWORD, HANDLE, PWSTR *);
    typedef void(WINAPI * PFN_FREE)(LPVOID);
    PFN_KF pKf = sh ? (PFN_KF)GetProcAddress(sh, "SHGetKnownFolderPath") : NULL;
    PFN_FREE pFree = ole ? (PFN_FREE)GetProcAddress(ole, "CoTaskMemFree") : NULL;
    if (pKf && pFree) {
        static const GUID kDocs = {0xFDD39AD0, 0x238F, 0x46AF, {0xAD, 0xB4, 0x6C, 0x85, 0x48, 0x03, 0x69, 0xC7}};
        PWSTR p = NULL;
        if (SUCCEEDED(pKf(&kDocs, 0, NULL, &p)) && p) wcsncpy_s(base, MAX_PATH, p, _TRUNCATE);
        if (p) pFree(p);
    }
    if (!base[0]) {
        DWORD r = GetEnvironmentVariableW(L"USERPROFILE", base, MAX_PATH);
        if (r == 0 || r >= MAX_PATH - 20) return 0;
        wcscat_s(base, MAX_PATH, L"\\Documents");
        CreateDirectoryW(base, NULL);
    }
    if (swprintf_s(out, n, L"%s\\PollingRateTest", base) <= 0) return 0;
    CreateDirectoryW(out, NULL);
    return GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES;
}

static void Stamp(WCHAR *out, int n, const WCHAR *fmt) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    swprintf_s(out, n, fmt, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

static void DevLabel(const Dev *d, WCHAR *out, int n) {
    if (d->mfg[0] && !ContainsI(d->name, d->mfg) && !ContainsI(d->mfg, Tr(STR_D_UNKNOWN_MFG)))
        swprintf_s(out, n, L"%s %s", d->mfg, d->name);
    else
        wcsncpy_s(out, n, d->name, _TRUNCATE);
}

/* ---------------------------------------------------------------- kayit */
int LogIsOn(void) { return L.on; }

ULONGLONG LogElapsedMs(void) { return L.on ? GetTickCount64() - L.startTick : 0; }

static void WriteMinuteSummary(ULONGLONG nowTick) {
    if (!L.fs) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    WCHAR ts[32];
    swprintf_s(ts, 32, L"%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    for (int i = 0; i < MAXDEV; i++) {
        int n = L.sumN[i];
        if (n <= 0) continue;
        static float s[SUM_MAX];
        double sum = 0;
        for (int k = 0; k < n; k++) { s[k] = L.sumHz[i][k]; sum += s[k]; }
        /* kucuk n icin basit ekleme siralamasi */
        for (int a = 1; a < n; a++) {
            float v = s[a];
            int b = a - 1;
            while (b >= 0 && s[b] > v) { s[b + 1] = s[b]; b--; }
            s[b + 1] = v;
        }
        PutW(L.fs, ts); PutW(L.fs, L.sep);
        PutNum(L.fs, (nowTick - L.startTick) / 60000.0, 2); PutW(L.fs, L.sep);
        PutCsvField(L.fs, L.label[i]); PutW(L.fs, L.sep);
        PutW(L.fs, L.ids[i]); PutW(L.fs, L.sep);
        WCHAR t2[32];
        swprintf_s(t2, 32, L"%d", n); PutW(L.fs, t2); PutW(L.fs, L.sep);
        PutNum(L.fs, sum / n, 0); PutW(L.fs, L.sep);
        PutNum(L.fs, s[(int)floor(0.10 * (n - 1))], 0); PutW(L.fs, L.sep);
        PutNum(L.fs, s[(n - 1) / 2], 0); PutW(L.fs, L.sep);
        PutNum(L.fs, s[(int)floor(0.90 * (n - 1))], 0); PutW(L.fs, L.sep);
        PutNum(L.fs, s[0], 0); PutW(L.fs, L.sep);
        PutNum(L.fs, s[n - 1], 0); PutW(L.fs, L.sep);
        swprintf_s(t2, 32, L"%d\r\n", L.sumBg[i]); PutW(L.fs, t2);
        L.sumN[i] = 0;
        L.sumBg[i] = 0;
    }
    fflush(L.fs);
}

static void LogStart(void) {
    WCHAR fw[MAX_PATH], fs[MAX_PATH], st[64];
    if (!GetOutputDir(L.dir, MAX_PATH)) { ShowToast(Tr(STR_TOAST_DIR_FAIL)); return; }
    Stamp(st, 64, L"%04d%02d%02d_%02d%02d%02d");
    swprintf_s(fw, MAX_PATH, L"%s\\PRT_log_%s_windows.csv", L.dir, st);
    swprintf_s(fs, MAX_PATH, L"%s\\PRT_log_%s_summary.csv", L.dir, st);
    if (_wfopen_s(&L.fw, fw, L"wb") != 0 || !L.fw) { L.fw = NULL; ShowToast(Tr(STR_TOAST_DIR_FAIL)); return; }
    if (_wfopen_s(&L.fs, fs, L"wb") != 0) L.fs = NULL;

    /* Excel'in bolgesel ayarina uyan ayirici: Turkce Windows'ta ';' ve ondalik ','. */
    if (!GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SLIST, L.sep, 4) || !L.sep[0]) wcscpy_s(L.sep, 4, L",");
    if (!GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, L.dec, 4) || !L.dec[0]) wcscpy_s(L.dec, 4, L".");
    if (L.sep[0] == L.dec[0]) { wcscpy_s(L.sep, 4, L";"); }

    static const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    fwrite(bom, 1, 3, L.fw);
    WCHAR h[512];
    swprintf_s(h, 512, L"time%selapsed_s%sdevice%svid_pid%sconnection%sreports%swindow_ms%shz%sbackground\r\n",
               L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep);
    PutW(L.fw, h);
    if (L.fs) {
        fwrite(bom, 1, 3, L.fs);
        swprintf_s(h, 512, L"time%selapsed_min%sdevice%svid_pid%sactive_windows%smean_hz%sp10_hz%sp50_hz%sp90_hz%smin_hz%smax_hz%sbackground_windows\r\n",
                   L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep, L.sep);
        PutW(L.fs, h);
    }

    EnterCriticalSection(&g_cs);
    for (int i = 0; i < MAXDEV; i++) L.lastSeq[i] = i < g_ndev ? g_dev[i].histSeq : 0; /* sonradan gelen cihaz 0'dan */
    LeaveCriticalSection(&g_cs);
    memset(L.sumN, 0, sizeof L.sumN);
    memset(L.sumBg, 0, sizeof L.sumBg);
    L.startTick = L.lastFlush = L.minuteStart = GetTickCount64();
    L.minuteNo = 0;
    L.on = 1;
    UpdateCaptureExtra(); /* kayit suresince fare ve kumanda sekmeden bagimsiz dinlenir */

    WCHAR msg[512];
    swprintf_s(msg, 512, Tr(STR_TOAST_LOG_ON_FMT), L.dir);
    ShowToast(msg);
}

void LogPump(void) {
    if (!L.on) return;
    static WinRec rec[MAXDEV][HIST];
    static int nrec[MAXDEV];
    ULONGLONG nowTick = GetTickCount64();
    int any = 0;

    EnterCriticalSection(&g_cs);
    int nd = g_ndev;
    for (int i = 0; i < nd; i++) {
        const Dev *d = &g_dev[i];
        nrec[i] = 0;
        if (d->type != RIM_TYPEMOUSE && d->type != RIM_PAD) continue;
        unsigned long k = d->histSeq - L.lastSeq[i];
        L.lastSeq[i] = d->histSeq;
        if (k == 0) continue;
        if (k > (unsigned long)d->len) k = (unsigned long)d->len; /* Sifirla veya 60 sn'den uzun bekleme */
        for (unsigned long j = 0; j < k; j++)
            rec[i][j] = d->hist[(d->head - (int)k + (int)j + HIST * 2) % HIST];
        nrec[i] = (int)k;
        DevLabel(d, L.label[i], 200);
        if (d->hasIds) swprintf_s(L.ids[i], 16, L"%04X:%04X", d->vid, d->pid); else wcscpy_s(L.ids[i], 16, L"-");
        wcsncpy_s(L.conn[i], 32, d->conn, _TRUNCATE);
        any = 1;
    }
    LeaveCriticalSection(&g_cs);

    if (any) {
        /* pencere bitis zamanlari: simdiden geriye dogru pencere sureleri toplanarak */
        FILETIME ftNow;
        GetSystemTimeAsFileTime(&ftNow);
        ULARGE_INTEGER uNow;
        uNow.LowPart = ftNow.dwLowDateTime;
        uNow.HighPart = ftNow.dwHighDateTime;
        double elNow = (nowTick - L.startTick) / 1000.0;
        for (int i = 0; i < nd; i++) {
            double back = 0;
            for (int j = nrec[i] - 1; j >= 0; j--) back += rec[i][j].ms; /* ilk pencerenin sonuna kadar */
            for (int j = 0; j < nrec[i]; j++) {
                const WinRec *r = &rec[i][j];
                back -= r->ms;
                if (r->cnt <= 0 || r->ms <= 0) continue;
                double hz = r->cnt * 1000.0 / r->ms;
                ULARGE_INTEGER u = uNow;
                u.QuadPart -= (ULONGLONG)(back * 10000.0);
                FILETIME ft, lft;
                ft.dwLowDateTime = u.LowPart;
                ft.dwHighDateTime = u.HighPart;
                SYSTEMTIME st;
                FileTimeToLocalFileTime(&ft, &lft);
                FileTimeToSystemTime(&lft, &st);
                WCHAR ts[40];
                swprintf_s(ts, 40, L"%04d-%02d-%02d %02d:%02d:%02d.%03d", st.wYear, st.wMonth, st.wDay, st.wHour,
                           st.wMinute, st.wSecond, st.wMilliseconds);
                PutW(L.fw, ts); PutW(L.fw, L.sep);
                PutNum(L.fw, elNow - back / 1000.0, 3); PutW(L.fw, L.sep);
                PutCsvField(L.fw, L.label[i]); PutW(L.fw, L.sep);
                PutW(L.fw, L.ids[i]); PutW(L.fw, L.sep);
                PutCsvField(L.fw, L.conn[i]); PutW(L.fw, L.sep);
                WCHAR t2[48];
                swprintf_s(t2, 48, L"%d", r->cnt); PutW(L.fw, t2); PutW(L.fw, L.sep);
                PutNum(L.fw, r->ms, 2); PutW(L.fw, L.sep);
                PutNum(L.fw, hz, 0); PutW(L.fw, L.sep);
                swprintf_s(t2, 48, L"%d\r\n", r->bg ? 1 : 0); PutW(L.fw, t2);
                /* dakika ozeti: surekli hareket pencereleri (en az 4 rapor, >= 50 ms) */
                if (r->cnt >= 4 && r->ms >= 50.0f && L.sumN[i] < SUM_MAX) {
                    L.sumHz[i][L.sumN[i]++] = (float)hz;
                    if (r->bg) L.sumBg[i]++;
                }
            }
        }
    }
    if (nowTick - L.lastFlush >= 1000) { fflush(L.fw); L.lastFlush = nowTick; }
    if (nowTick - L.minuteStart >= 60000) {
        WriteMinuteSummary(nowTick);
        L.minuteStart += 60000;
        if (nowTick - L.minuteStart >= 60000) L.minuteStart = nowTick; /* uzun askida kalma */
    }
}

void LogStop(void) {
    if (!L.on) return;
    LogPump();
    WriteMinuteSummary(GetTickCount64()); /* yarim dakika */
    if (L.fw) fclose(L.fw);
    if (L.fs) fclose(L.fs);
    L.fw = L.fs = NULL;
    L.on = 0;
    UpdateCaptureExtra();
}

/* Cikti klasorunu Dosya Gezgini'nde ac. */
void OpenOutputDir(void) {
    WCHAR dir[MAX_PATH];
    if (!GetOutputDir(dir, MAX_PATH)) { ShowToast(Tr(STR_TOAST_DIR_FAIL)); return; }
    HMODULE sh = LoadSystemDll(L"shell32.dll");
    typedef HINSTANCE(WINAPI * PFN_SE)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
    PFN_SE pExec = sh ? (PFN_SE)GetProcAddress(sh, "ShellExecuteW") : NULL;
    if (pExec) pExec(g_hwnd, L"open", dir, NULL, NULL, SW_SHOWNORMAL);
}

const WCHAR *LogDir(void) { return L.dir; }

void LogToggle(void) {
    if (L.on) {
        LogStop();
        WCHAR msg[512];
        swprintf_s(msg, 512, Tr(STR_TOAST_LOG_OFF_FMT), L.dir);
        ShowToast(msg);
    } else {
        LogStart();
    }
}

/* ---------------------------------------------------------------- disa aktarma */
void ExportNow(void) {
    static Dev d;
    static float iv[KB_IV];
    int sel = g_sel, n = 0;
    EnterCriticalSection(&g_cs);
    if (sel >= 0 && sel < g_ndev) {
        d = g_dev[sel];
        if (d.type == RIM_TYPEKEYBOARD) {
            n = d.ivLen < KB_IV ? d.ivLen : KB_IV;
            memcpy(iv, g_kbBuf[sel].iv, sizeof(float) * n);
        } else {
            n = d.jitLen < JIT_N ? d.jitLen : JIT_N;
            memcpy(iv, g_jitBuf[sel].iv, sizeof(float) * n);
        }
    }
    LeaveCriticalSection(&g_cs);
    if (sel < 0) { ShowToast(Tr(STR_TOAST_NO_DEVICE)); return; }

    WCHAR dir[MAX_PATH], path[MAX_PATH], st[64];
    if (!GetOutputDir(dir, MAX_PATH)) { ShowToast(Tr(STR_TOAST_DIR_FAIL)); return; }
    Stamp(st, 64, L"%04d%02d%02d_%02d%02d%02d");
    swprintf_s(path, MAX_PATH, L"%s\\PRT_export_%s.json", dir, st);
    FILE *f = NULL;
    if (_wfopen_s(&f, path, L"wb") != 0 || !f) { ShowToast(Tr(STR_TOAST_DIR_FAIL)); return; }

    WCHAR t[512], lbl[200];
    const int isKb = d.type == RIM_TYPEKEYBOARD, isPad = d.type == RIM_PAD;
    Stamp(st, 64, L"%04d-%02d-%02dT%02d:%02d:%02d");
    swprintf_s(t, 512, L"{\r\n  \"app\": \"Polling Rate Test\",\r\n  \"version\": \"%hs\",\r\n  \"exported\": \"%s\",\r\n  \"tab\": \"%s\",\r\n",
               VER_STRING, st, isKb ? L"keyboard" : isPad ? L"gamepad" : L"mouse");
    PutW(f, t);
    DevLabel(&d, lbl, 200);
    PutW(f, L"  \"device\": {\r\n    \"name\": "); PutJsonStr(f, lbl);
    PutW(f, L",\r\n    \"manufacturer\": "); PutJsonStr(f, d.mfg);
    if (d.hasIds) swprintf_s(t, 512, L",\r\n    \"vid\": \"%04X\",\r\n    \"pid\": \"%04X\"", d.vid, d.pid);
    else wcscpy_s(t, 512, L",\r\n    \"vid\": null,\r\n    \"pid\": null");
    PutW(f, t);
    PutW(f, L",\r\n    \"connection\": "); PutJsonStr(f, d.conn);
    swprintf_s(t, 512, L",\r\n    \"usb_max_hz\": %d,\r\n    \"virtual\": %s\r\n  },\r\n", d.usbMaxHz, d.isVirtual ? L"true" : L"false");
    PutW(f, t);

    if (isKb) {
        KbStats ks;
        ComputeKb(&d, iv, &ks);
        swprintf_s(t, 512,
                   L"  \"stats\": {\r\n    \"key_events\": %lld,\r\n    \"same_report\": %lld,\r\n    \"intervals\": %d,\r\n"
                   L"    \"estimated_hz\": %d,\r\n    \"report_interval_us\": %.1f,\r\n    \"confidence\": %d,\r\n"
                   L"    \"at_least\": %s,\r\n    \"usb_capped\": %s,\r\n    \"windows_floor_us\": %.1f\r\n  },\r\n",
                   ks.events, ks.same, ks.n, ks.mode, ks.interval, ks.conf,
                   (ks.conf < 2 || ks.atFloor) ? L"true" : L"false", ks.capped ? L"true" : L"false", ks.floorUs);
        PutW(f, t);
        PutW(f, L"  \"key_intervals_us\": [");
        for (int i = 0; i < n; i++) {
            swprintf_s(t, 64, L"%s%.1f", i ? L"," : L"", iv[i]);
            PutW(f, t);
        }
        PutW(f, L"]\r\n}\r\n");
    } else {
        Stats s;
        if (isPad) ComputeStatsPad(&d, &s); else ComputeStats(&d, &s);
        MissStats ms;
        ComputeMissed(&d, &s, isPad, &ms);
        JitStats js;
        ComputeJitter(iv, n, &js);
        swprintf_s(t, 512,
                   L"  \"stats\": {\r\n    \"detected_hz\": %d,\r\n    \"average_hz\": %.1f,\r\n    \"peak_hz\": %.1f,\r\n"
                   L"    \"stability_pct\": %d,\r\n    \"sustained_windows\": %d,\r\n    \"total_reports\": %lld\r\n  },\r\n",
                   s.nominal, s.avg, s.peak, s.stability, s.nSus, d.total);
        PutW(f, t);
        swprintf_s(t, 512,
                   L"  \"missed_reports_estimate\": {\r\n    \"valid\": %s,\r\n    \"expected\": %.0f,\r\n    \"counted\": %.0f,\r\n"
                   L"    \"missed_upper_bound\": %.0f,\r\n    \"missed_pct\": %.2f\r\n  },\r\n",
                   ms.valid ? L"true" : L"false", ms.expected, ms.counted, ms.missed, ms.pct);
        PutW(f, t);
        swprintf_s(t, 512,
                   L"  \"read_interval_us\": {\r\n    \"note\": \"mean report interval per read; Windows delivers 8 kHz input in batches\",\r\n"
                   L"    \"samples\": %d,\r\n    \"mean\": %.2f,\r\n    \"sd\": %.2f,\r\n    \"p1\": %.2f,\r\n    \"p5\": %.2f,\r\n"
                   L"    \"p50\": %.2f,\r\n    \"p95\": %.2f,\r\n    \"p99\": %.2f,\r\n    \"min\": %.2f,\r\n    \"max\": %.2f\r\n  },\r\n",
                   js.n, js.mean, js.sd, js.p1, js.p5, js.p50, js.p95, js.p99, js.minv, js.maxv);
        PutW(f, t);
        static WinRec w[HIST];
        int nw;
        Chrono(&d, w, &nw);
        PutW(f, L"  \"windows_100ms\": [\r\n");
        for (int i = 0; i < nw; i++) {
            swprintf_s(t, 512, L"    {\"reports\": %d, \"ms\": %.2f, \"hz\": %.0f, \"background\": %d}%s\r\n", w[i].cnt, w[i].ms,
                       w[i].ms > 0 ? w[i].cnt * 1000.0 / w[i].ms : 0.0, w[i].bg ? 1 : 0, i + 1 < nw ? L"," : L"");
            PutW(f, t);
        }
        PutW(f, L"  ]\r\n}\r\n");
    }
    fclose(f);
    WCHAR msg[512];
    swprintf_s(msg, 512, Tr(STR_TOAST_EXPORTED_FMT), path);
    ShowToast(msg);
}
