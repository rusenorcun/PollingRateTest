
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

#define JIT_N     4096     /* saklanan fare / kumanda okuma araligi sayisi (jitter) */
#define JIT_GAP_US 20000.0 /* bundan uzun bosluk = hareketsizlik, aralik sayilmaz */

typedef struct { int cnt; float ms; unsigned char bg; } WinRec;
typedef struct { float iv[KB_IV]; } KbBuf;
typedef struct { float iv[JIT_N]; } JitBuf;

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
    unsigned long histSeq;     /* hist'e eklenen pencere sayisi (sifirlamada da artmaya devam eder; kayit icin) */
    /* jitter: giris is parcacigi yazar (kilitsiz), arayuz g_cs altinda kopyalar */
    int jitHead, jitLen;
    unsigned long jitSeq;      /* eklenen aralik sayisi (onbellek anahtari) */
    LONGLONG jitLastQpc;       /* bu cihazin paket getiren son okumasi */
    int jitPend;               /* bu okumada gelen paket sayisi */
    /* ekran paneli: klavye olay/sn (yalnizca sayi; tus kodu tutulmaz) */
    int kbWin;                 /* bu 100 ms penceresindeki tus olayi */
    float kbRate;              /* olay/sn, ustel ortalama (Rollover) */
} Dev;

/* Fare / kumanda okuma araligi dagilimi (stats.c) */
typedef struct {
    int n;
    double mean, sd, p1, p5, p50, p95, p99, minv, maxv;
} JitStats;

/* 100 ms pencerelerinden eksik rapor tahmini (stats.c) */
typedef struct {
    int valid;
    double expected, counted, missed, pct; /* pct = missed / expected * 100 */
} MissStats;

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
extern volatile LONG g_kbActive;   /* hassas klavye olcumu: klavye sekmesi acik VE pencere onde */
/* Raw Input'a kaydedilen cihaz turleri */
enum { CAP_M = 1, CAP_K = 2, CAP_P = 4 };
extern volatile LONG g_capExtra;   /* ekran paneli / kayit icin sekmeden bagimsiz dinlenen turler */
#define WM_APP_CAPTURE (WM_APP + 2) /* giris is parcacigi: kayit kumesini yeniden hesapla */
#define WM_APP_TRAY    (WM_APP + 3) /* bildirim alani simgesi geri cagrisi */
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
extern JitBuf g_jitBuf[MAXDEV];
extern JitBuf g_snapJit[MAXDEV];
extern int g_view;                 /* fare / kumanda grafigi: 0 = rapor hizi, 1 = aralik dagilimi, 2 = iz testi (yalnizca fare) */
extern RECT g_rcCopy, g_rcLog, g_rcExport, g_rcView, g_rcSettings;
extern int g_settingsOpen;         /* AYARLAR sayfasi acik mi */

/* ayarlar sayfasindaki tiklanabilir denetimler (ui.c doldurur, main.c isler) */
#define OV_MAX_MON 8
enum {
    CTL_NONE = 0, CTL_CLOSE, CTL_LOG_TOGGLE, CTL_OPEN_FOLDER,
    CTL_OV_TOGGLE, CTL_OV_CORNER0, CTL_OV_CORNER1, CTL_OV_CORNER2, CTL_OV_CORNER3,
    CTL_OV_MOUSE, CTL_OV_KB, CTL_OV_PAD, CTL_OV_BG_CLEAR, CTL_OV_BG_DIM,
    CTL_THR_OFF, CTL_THR_ON,
    CTL_OV_MON0 /* .. CTL_OV_MON0 + OV_MAX_MON - 1 */
};
#define MAXCTL 32
typedef struct { RECT rc; int id; } Ctl;
extern Ctl g_ctl[MAXCTL];
extern int g_nctl;

/* ekran paneli ayarlari (overlay.c, settings.ini'de saklanir) */
typedef struct {
    WCHAR dev[32];     /* MONITORINFOEXW.szDevice, orn. \\.\DISPLAY1 */
    RECT  rcMon;       /* tam ekran alani (cozunurluk icin) */
    RECT  rcWork;      /* calisma alani (gorev cubugu haric) */
    int   primary;     /* birincil ekran mi */
} OvMonitor;

typedef struct {
    int on;
    int corner;        /* 0 sol ust, 1 sag ust, 2 sol alt, 3 sag alt */
    int mask;          /* CAP_M | CAP_K | CAP_P: gosterilecek turler */
    int dimBg;         /* 0 tamamen seffaf, 1 yari saydam zemin */
    int size;          /* 0..3: 4 kademe boyut (0 kucuk, 1 normal, 2 buyuk, 3 cok buyuk) */
    WCHAR monitor[32]; /* bos = birincil ekran, aksi halde szDevice (orn. \\.\DISPLAY2) */
} OverlayCfg;
extern OverlayCfg g_ov;
extern RECT g_rcOvSizeTrack; /* ayarlar sayfasindaki boyut kaydiricisi alani */
/* kisa bildirim (alt bilgi satirinda gosterilir) */
extern WCHAR g_toast[512];
extern ULONGLONG g_toastUntil;
void ShowToast(const WCHAR *msg);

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
int  BgMouseThrottled(void);       /* arka planda fare olcumu su an 125 Hz'e kisitli mi */
DWORD WINAPI InputThread(LPVOID param);

/* stats.c */
extern const int kStd[7];
extern const int kPadStd[8];
void Chrono(const Dev *d, WinRec *out, int *n);
void ComputeStats(const Dev *d, Stats *st);
void ComputeStatsPad(const Dev *d, Stats *st);
void ComputeKb(const Dev *d, const float *iv, KbStats *k);
void ComputeJitter(const float *iv, int n, JitStats *j);
void ComputeMissed(const Dev *d, const Stats *st, int pad, MissStats *m);

/* settings.c */
typedef struct {
    int valid;
    WINDOWPLACEMENT wp;
} SavedPlacement;
extern WCHAR g_pendingLock[NTABS][600]; /* acilista kilitlenecek cihaz yolu (cihaz gorunene kadar bekler) */
void LoadSettings(SavedPlacement *pl);
void SaveSettings(HWND h);
ULONGLONG SettingsGetU64(const WCHAR *sec, const WCHAR *key);           /* yoksa 0 */
void SettingsSetU64(const WCHAR *sec, const WCHAR *key, ULONGLONG v);  /* hemen yazar */

/* logger.c: uzun sureli kayit ve disa aktarma */
int  LogIsOn(void);
ULONGLONG LogElapsedMs(void);
void LogToggle(void);
void LogPump(void);                /* arayuz zamanlayicisindan cagrilir */
void LogStop(void);
void ExportNow(void);
int  GetOutputDir(WCHAR *out, int n);
void OpenOutputDir(void);
const WCHAR *LogDir(void);         /* son kayit klasoru (bos olabilir) */

/* overlay.c: ekran kosesindeki seffaf anlik hiz paneli */
void OverlayApply(void);           /* g_ov degisti: pencereyi ac / kapat / tasi */
void OverlayTick(void);            /* arayuz zamanlayicisindan: degerleri yenile */
void OverlayDestroy(void);
int  OverlayListMonitors(OvMonitor *out, int maxOut);
int  OverlaySelectedMonitor(const OvMonitor *mons, int n);

/* throttle.c: Windows 11 arka plan fare kisitlamasi (arka plandaki ham giris dinleyicileri ~125 Hz).
 * HKCU\Control Panel\Mouse\RawMouseThrottleEnabled; Windows oturum acilisinda okur. */
enum { THR_NA = 0, THR_OFF, THR_ON, THR_PENDING_OFF, THR_PENDING_ON };
int  ThrottleState(void);          /* THR_*; ~1 sn onbellekli. THR_NA: Windows 10 ve oncesi */
int  ThrottleLimitsNow(void);      /* su an arka planda fare kisitli mi (THR_ON / THR_PENDING_OFF) */
int  ThrottleLimitsCached(void);   /* kilitsiz / I/O'suz son deger (giris is parcacigi icin) */
int  ThrottleSetDisabled(int off); /* 1 = kisitlamayi kapat, 0 = Windows varsayilanina don; basari */
int  ThrottleConfirm(HWND owner);  /* paneli acarken: bilgilendir + onay. 0 = kullanici vazgecti */

/* trail.c: iz testi (fare sekmesi, gorunum 2 / 'T'): her rapor imlecin arkasinda bir nokta */
#define TRAIL_MS 2500
extern volatile LONG g_trailOn;
extern RECT g_rcTrailCanvas;       /* iz tuvali (ui.c doldurur; bos = iz gorunumu kapali) */
void TrailPush(LONG dx, LONG dy);  /* giris is parcacigi */
void TrailSetOn(int on);           /* arayuz is parcacigi */
void TrailRender(HDC dc, int x, int y, int w, int h);

/* keytest.c: klavye tus testi (klavye sekmesi, gorunum 1). Tus kodlari yalnizca bellekte
 * tutulur ve ekranda gosterilir; hicbir dosyaya yazilmaz. g_cs altinda okunur / yazilir. */
#define KT_KEYS 512                /* tarama kodu | (E0 ? 0x100 : 0) */
#define KT_EV 48                   /* ust seritte gosterilen son basislar */
#define KT_DBL_MS 80.0             /* ayni tusa bundan kisa surede ikinci basis = cift basma */
typedef struct {
    unsigned short key;
    unsigned char dbl;
    float gapMs;                   /* ayni tusun onceki basisindan bu yana (ms), < 0 = ilk basis */
} KtEvent;
typedef struct {
    unsigned char down[KT_KEYS];   /* su an basili */
    unsigned char used[KT_KEYS];   /* en az bir kez basildi */
    unsigned short presses[KT_KEYS];
    unsigned short dbl[KT_KEYS];   /* cift basma sayisi */
    LONGLONG lastDown[KT_KEYS];
    KtEvent ev[KT_EV];
    int evHead, evLen;
    long total, totalDbl;
} KeyTest;
extern KeyTest g_kt;
extern int g_kbView;               /* klavye grafigi: 0 = histogram, 1 = tus testi */
extern RECT g_rcKtReset;
void KeyTestEvent(const RAWKEYBOARD *k, LONGLONG qpc, LONGLONG qpf); /* giris is parcacigi, g_cs altinda */
void KeyTestReleaseAll(void);      /* g_cs altinda: odak kaybinda basili tuslari birak */
void KeyTestReset(void);           /* g_cs altinda */
void KeyTestDraw(HDC dc, const KeyTest *kt, int x, int y, int w, int h, RECT *rcReset);

/* grafik basligindaki gorunum secici dugmeleri (sekmeye gore 2 veya 3 adet) */
extern RECT g_rcSeg[3];

/* main.c: kayit ve panel degisince giris is parcacigina bildir */
void UpdateCaptureExtra(void);

/* ui.c */
void MakeFonts(void);
void Paint(HDC dc, int W, int H);


#endif
