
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
#define MAXDEV    64
#define NTABS     3        /* 0 = fare, 1 = klavye, 2 = kumanda */
#define TAB_PAD   2
#define RIM_PAD   RIM_TYPEHID /* kumandalar Dev.type icinde RIM_TYPEHID olarak tutulur */
#define HIST      600      /* 600 x 100 ms = 60 sn */
#define WIN_MS    100.0
#define GRAPH_N   150      /* grafikte son 15 sn */
#define KB_IV     8192     /* saklanan klavye araligi sayisi */
#define KB_SAME_US 75.0    /* bundan kisa aralik = ayni rapordaki veya ayni anda teslim edilen tuslar */
#define KB_MAX_US 12000.0  /* bundan uzun aralik = alakasiz basislar (125 Hz = 8000 us uzeri) */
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

typedef struct { int cnt; float ms; unsigned char bg; } WinRec;
typedef struct { float iv[KB_IV]; } KbBuf;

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
    LONGLONG lastReportQpc;    /* kuyrukta gecikmemis son rapor baslangic zamani */
    int ivHead, ivLen;
    unsigned char down[64];    /* tus basili mi (otomatik tekrar filtresi); kalici kayit tutulmaz */
    /* kumanda (type == RIM_PAD): yalnizca rapor kimligi ve boyutu, icerik okunmaz */
    unsigned char padRid;      /* son raporun ilk bayti (rapor kimligi) */
    USHORT padSize;            /* son raporun bayt boyutu */
    /* USB tanimlayicisindan: host'un bu cihazi sorgulama siniri (0 = bilinmiyor, orn. Bluetooth) */
    int usbMaxHz;
    unsigned char usbSpeed;    /* 0 bilinmiyor, 1 Low, 2 Full, 3 High, 4 SuperSpeed */
    unsigned char primary;     /* cihazin asil islevi: 0 bilinmiyor, DEVFN_KEYBOARD, DEVFN_MOUSE */
    unsigned char padType;     /* PadFamily, bilinmiyorsa PADT_UNKNOWN */
    unsigned char padXInput;   /* XInput HID arayuzu ("IG_" yolu) */
    unsigned char pendingInfo; /* arka plan is parcacigi cihaz bilgisini dolduracak */
    unsigned char isVirtual;   /* yazilimsal cihaz: aygit agacinda USB/Bluetooth yerine ROOT/SWD altinda */
    unsigned short iface;      /* (MI << 8) | Col: ayni fiziksel cihazin arayuzlerini siralamak icin */
    unsigned long group;       /* ayni fiziksel cihazin arayuzlerinin ortak ata dugumu (DEVINST), 0 = bilinmiyor */
} Dev;

/* Giris is parcacigi tanilama ozeti (son ~1 sn, fare / kumanda modu). 'D' ile gosterilir. */
typedef struct {
    int valid;
    long pkts;       /* islenen fare / kumanda paketi (saniyede) */
    long viaBuf;     /* GetRawInputBuffer ile toplu okunan */
    long viaMsg;     /* tekil WM_INPUT iletisiyle okunan */
    long sw;         /* yazilimsal (SendInput, cihazsiz) paket */
    int sinkPct;     /* RIM_INPUTSINK orani: Windows uygulamayi arka planda sayiyor (kisitlama) */
    double avgMove;  /* paket basina ortalama |dx|+|dy| (birlestirilmis paketler buyuk gorunur) */
    long maxBatch;   /* tek okumada gelen en fazla paket (is parcacigi gecikmesi) */
    long idleWakes;  /* veri olmadan uyanma (saniyede) */
    long stray;      /* ham giris kuyrugundan cikan baska ileti (orn. cihaz degisikligi) */
    int cpu;         /* giris is parcaciginin calistigi mantiksal islemci */
    int cpuKind;     /* 0 bilinmiyor / tek tip, 1 E-core, 2 P-core */
} InputDiag;

/* cihazin asil islevi (USB boot protokolu) */
enum { DEVFN_UNKNOWN = 0, DEVFN_KEYBOARD = 1, DEVFN_MOUSE = 2 };

/* kumanda ailesi / controller family (padlist.h ile ayni) */
enum { PADT_UNKNOWN = 0, PADT_XBOX360, PADT_XBOXONE, PADT_PS3, PADT_PS4, PADT_PS5,
       PADT_SWITCH, PADT_STEAM, PADT_OTHER, PADT_COUNT };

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
    double interval; /* tahmini rapor araligi (us): kazanan kumedeki araliklarin medyani */
    int nCluster;    /* kazanan kumedeki aralik sayisi (guvenin dayanagi) */
    int capped;      /* olcum USB sinirini asti, sonuc USB sinirina indirildi */
    double floorUs;  /* Windows'un tus olaylarini iletme tabani (araliklarin %2'lik dilimi, us) */
    int atFloor;     /* sonuc bu tabana dayandi: daha yuksek hizlar ayirt edilemez -> "en az" */
    int mode;     /* tahmini Hz, 0 = yetersiz veri */
    int conf;     /* 0 dusuk, 1 orta, 2 yuksek */
} KbStats;

/* ---------- paylasilan durum / shared state (main.c) ---------- */
extern Dev g_dev[MAXDEV];
extern KbBuf g_kbBuf[MAXDEV];
extern int g_ndev;
extern CRITICAL_SECTION g_cs;
extern volatile LONG g_paused;
extern volatile LONG g_kbActive;   /* klavye sekmesi acik mi */
extern int g_tab;                  /* 0 = fare, 1 = klavye, 2 = kumanda */
extern int g_selT[NTABS], g_lockedT[NTABS];
extern RECT g_rcTab[NTABS];
#define g_sel (g_selT[g_tab])      /* sekme basina secili cihaz */
#define g_locked (g_lockedT[g_tab])
#define WM_APP_TAB (WM_APP + 1)
extern DWORD g_inputTid;
extern HANDLE g_inputThread;
extern HINSTANCE g_inst;
extern HWND g_hwnd;
extern InputDiag g_diag;           /* input.c yazar, ui.c g_cs altinda okur */
extern int g_diagOn;               /* tanilama satiri gosterilsin mi ('D') */
/* Arayuz yeniden cizim sayaci: giris / cihaz is parcaciklari ekranda gorunen veri
 * degistiginde artirir; WM_TIMER yalnizca sayac degistiyse (veya nabizda) cizer. */
extern volatile LONG g_uiGen;
/* Sifirlama sayaci: ResetStats her cagrildiginda artar (arayuz onbellekleri icin). */
extern volatile LONG g_statsEpoch;

/* arayuz durumu / UI state */
extern Dev g_snap[MAXDEV];
extern KbBuf g_snapKb[MAXDEV];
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
int IsPadUsage(USHORT page, USHORT usage);

/* input.c */
void InitDevicesSync(void);
void StartDevInfoWorker(void);
void StopDevInfoWorker(void);
void RequestDeviceRefresh(void);   /* PnP cihaz degisikligi (WM_DEVICECHANGE) */
DWORD WINAPI InputThread(LPVOID param);

/* stats.c */
extern const int kStd[7];
extern const int kPadStd[8];
void Chrono(const Dev *d, WinRec *out, int *n);
void ComputeStats(const Dev *d, Stats *st);
void ComputeStatsPad(const Dev *d, Stats *st);
void ComputeKb(const Dev *d, const float *iv, KbStats *k);

/* ui.c */
void MakeFonts(void);
void Paint(HDC dc, int W, int H);


#endif
