
/*
 * Polling Rate Test - ortak tanimlar / shared definitions
 * Tum moduller bu baslik dosyasini kullanir.
 */
#ifndef POLLRATE_APP_H
#define POLLRATE_APP_H

#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <hidsdi.h>
#include <cfgmgr32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>

#include "lang.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "hid.lib")
#pragma comment(lib, "cfgmgr32.lib")

typedef unsigned __int64 QWORD; /* NEXTRAWINPUTBLOCK icin */

#ifndef WM_INPUT_DEVICE_CHANGE
#define WM_INPUT_DEVICE_CHANGE 0x00FE
#endif
#ifndef RIDEV_DEVNOTIFY
#define RIDEV_DEVNOTIFY 0x00002000
#endif
#ifndef GIDC_ARRIVAL
#define GIDC_ARRIVAL 1
#define GIDC_REMOVAL 2
#endif

#define APP_TITLE L"Polling Rate Test"
#define MAXDEV    32
#define HIST      600      /* 600 x 100 ms = 60 sn */
#define WIN_MS    100.0
#define GRAPH_N   150      /* grafikte son 15 sn */
#define KB_IV     2048     /* saklanan klavye araligi sayisi */
#define KB_SAME_US 40.0    /* bundan kisa aralik = ayni rapordaki tuslar */
#define KB_MAX_US 50000.0  /* bundan uzun aralik = alakasiz basislar */
#define KB_HIST_US 2000.0  /* histogram araligi: 0-2 ms */

/* ---------- renkler (siyah zemin, kirli beyaz) ---------- */
#define C_BG     RGB(0, 0, 0)
#define C_PANEL  RGB(10, 10, 10)
#define C_LINE   RGB(40, 40, 38)
#define C_GRID   RGB(26, 26, 25)
#define C_FILL   RGB(24, 24, 22)
#define C_TEXT   RGB(232, 228, 216)
#define C_DIM    RGB(138, 135, 126)
#define C_FAINT  RGB(78, 76, 71)

typedef struct { int cnt; float ms; } WinRec;

typedef struct {
    HANDLE h;
    WCHAR name[160];
    WCHAR mfg[128];
    WCHAR path[600];
    WCHAR conn[32];
    USHORT vid, pid;
    int hasIds;
    int buttons;
    int removed;
    int winCount;              /* sadece giris is parcacigi */
    long long total;
    WinRec hist[HIST];
    int head, len;
    double lastRate;
    ULONGLONG lastActive;
    /* klavye (type == RIM_TYPEKEYBOARD) */
    int type;
    long long kbEvents;        /* basma + birakma olaylari */
    long long kbSame;          /* ayni HID raporunda gelen (aralik < KB_SAME_US) */
    LONGLONG lastQpc;
    float iv[KB_IV];           /* olaylar arasi aralik, mikrosaniye */
    int ivHead, ivLen;
    unsigned char down[64];    /* tus basili mi (otomatik tekrar filtresi); kalici kayit tutulmaz */
} Dev;

/* ---------- istatistik tipleri / statistics types ---------- */
typedef struct {
    int nSus;          /* surekli hareket pencereleri */
    double peak;
    double avg;        /* hareket halinde ortalama */
    double nominalRaw; /* p90 */
    int nominal;       /* standart mod, 0 = yok */
    int stability;     /* % */
    int nonStandard;
} Stats;

typedef struct {
    long long events, same;
    int n, nShort;
    double tmin;  /* 3. en kisa aralik (us), tek tuk zamanlama sapmalarina dayanikli */
    int mode;     /* tahmini Hz, 0 = yetersiz veri */
    int conf;     /* 0 dusuk, 1 orta, 2 yuksek */
} KbStats;

/* ---------- paylasilan durum / shared state (main.c) ---------- */
extern Dev g_dev[MAXDEV];
extern int g_ndev;
extern CRITICAL_SECTION g_cs;
extern volatile LONG g_paused;
extern volatile LONG g_kbActive;   /* klavye sekmesi acik mi */
extern int g_tab;                  /* 0 = fare, 1 = klavye */
extern int g_selT[2], g_lockedT[2];
extern RECT g_rcTab[2];
#define g_sel (g_selT[g_tab])      /* sekme basina secili cihaz */
#define g_locked (g_lockedT[g_tab])
#define WM_APP_KB (WM_APP + 1)
extern DWORD g_inputTid;
extern HANDLE g_inputThread;
extern HINSTANCE g_inst;
extern HWND g_hwnd;

/* arayuz durumu / UI state */
extern Dev g_snap[MAXDEV];
extern int g_nsnap;
extern int g_dpi;
extern RECT g_rcPause, g_rcReset, g_rcAuto;
extern RECT g_rcRows[MAXDEV];
extern int g_rowDev[MAXDEV];
extern int g_nrows;
extern HFONT fTitle, fName, fSmall, fLabel, fBig, fMid, fTable, fTableB, fVerdict;

/* DPI olcekleme / DPI scaling */
static __inline int S(double v) { return (int)floor(v * g_dpi / 96.0 + 0.5); }

/* security.c */
HMODULE LoadSystemDll(const WCHAR *name);
void SecureDllSearch(void);

/* devinfo.c */
int ContainsI(const WCHAR *hay, const WCHAR *needle);
void QueryDevInfo(Dev *d);

/* input.c */
DWORD WINAPI InputThread(LPVOID param);

/* stats.c */
extern const int kStd[7];
void Chrono(const Dev *d, WinRec *out, int *n);
void ComputeStats(const Dev *d, Stats *st);
void ComputeKb(const Dev *d, KbStats *k);

/* ui.c */
void MakeFonts(void);
void Paint(HDC dc, int W, int H);

#endif
