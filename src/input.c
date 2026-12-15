/*
 * Polling Rate Test - Raw Input olcumu / raw input capture
 */
#include "app.h"

/* ======================================================================
 *  Cihaz esleme ve arka plan cihaz bilgisi is parcacigi
 * ====================================================================== */
typedef struct { HANDLE h; int type; int idx; } HandleMap;
static HandleMap g_hmap[128];
static volatile LONG g_nhmap = 0;
static int g_cache[3] = {-1, -1, -1}; /* 0 = fare, 1 = klavye, 2 = kumanda */

static HANDLE g_devInfoEvt = NULL;
static HANDLE g_devInfoThread = NULL;
static volatile LONG g_devInfoStop = 0;
static volatile LONG g_refreshDevs = 0;

static int CacheSlot(int type) {
    return (type == RIM_TYPEKEYBOARD) ? 1 : (type == RIM_PAD) ? 2 : 0;
}

/* Ham HID cihazinin kumanda (joystick / gamepad / cok eksenli denetleyici) olup olmadigi. */
static int IsPadDevice(HANDLE h) {
    RID_DEVICE_INFO info;
    memset(&info, 0, sizeof info);
    info.cbSize = sizeof info;
    UINT sz = sizeof info;
    if (GetRawInputDeviceInfoW(h, RIDI_DEVICEINFO, &info, &sz) == (UINT)-1) return 0;
    return info.dwType == RIM_TYPEHID && IsPadUsage(info.hid.usUsagePage, info.hid.usUsage);
}

/* Cihaz ustverisini (ad, uretici, VID/PID, USB siniri) canli sayaclara dokunmadan kopyalar. */
static void CopyDevMeta(Dev *dst, const Dev *src) {
    wcsncpy_s(dst->name, 160, src->name, _TRUNCATE);
    wcsncpy_s(dst->mfg, 128, src->mfg, _TRUNCATE);
    wcsncpy_s(dst->path, 600, src->path, _TRUNCATE);
    wcsncpy_s(dst->conn, 32, src->conn, _TRUNCATE);
    dst->vid = src->vid;
    dst->pid = src->pid;
    dst->hasIds = src->hasIds;
    dst->buttons = src->buttons;
    dst->usbMaxHz = src->usbMaxHz;
    dst->usbSpeed = src->usbSpeed;
    dst->primary = src->primary;
    dst->padType = src->padType;
    dst->padXInput = src->padXInput;
    dst->isVirtual = src->isVirtual;
    dst->iface = src->iface;
    dst->group = src->group;
    dst->pendingInfo = 0;
}

/* Senkron cihaz ekleme: yalnizca acilista veya arka plan DevInfoThread icinde cagrilir.
 * Bloklayici USB/HID dizgi sorgulari (QueryDevInfo) g_cs kilidi DISINDA yapilir. */
static int AddOrMergeDevFull(HANDLE h, int type) {
    EnterCriticalSection(&g_cs);
    LONG nhm = g_nhmap;
    if (type == RIM_TYPEKEYBOARD) {
        for (LONG i = 0; i < nhm; i++)
            if (g_hmap[i].h == h && g_hmap[i].type == type) {
                int idx = g_hmap[i].idx;
                if (idx >= 0 && idx < g_ndev) g_dev[idx].removed = 0;
                LeaveCriticalSection(&g_cs);
                return idx;
            }
    }
    for (int i = 0; i < g_ndev; i++)
        if (g_dev[i].h == h && g_dev[i].type == type) {
            g_dev[i].removed = 0;
            LeaveCriticalSection(&g_cs);
            return i;
        }
    LeaveCriticalSection(&g_cs);

    Dev *tmp = (Dev *)calloc(1, sizeof(Dev));
    if (!tmp) return -1;
    tmp->h = h;
    tmp->type = type;
    QueryDevInfo(tmp);

    EnterCriticalSection(&g_cs);
    /* Biz sorgularken giris is parcacigi yer tutucu eklemis olabilir */
    for (int i = 0; i < g_ndev; i++) {
        if (g_dev[i].h == h && g_dev[i].type == type) {
            CopyDevMeta(&g_dev[i], tmp);
            g_dev[i].removed = 0;
            LeaveCriticalSection(&g_cs);
            free(tmp);
            return i;
        }
    }
    /* NKRO klavyeler genellikle 6KRO (MI_00) ve NKRO (MI_01) olmak uzere ayni
     * fiziksel klavye icin iki ayri RIM_TYPEKEYBOARD arayuzu acar. Ayni VID:PID
     * ve baglantiya sahip klavye arayuzlerini tek cihazda birlestir. */
    if (type == RIM_TYPEKEYBOARD && tmp->hasIds && tmp->vid != 0) {
        for (int i = 0; i < g_ndev; i++) {
            if (g_dev[i].type == RIM_TYPEKEYBOARD && g_dev[i].hasIds &&
                g_dev[i].vid == tmp->vid && g_dev[i].pid == tmp->pid &&
                g_dev[i].primary == tmp->primary && wcscmp(g_dev[i].conn, tmp->conn) == 0) {
                if (tmp->usbMaxHz > g_dev[i].usbMaxHz) {
                    g_dev[i].usbMaxHz = tmp->usbMaxHz;
                    g_dev[i].usbSpeed = tmp->usbSpeed;
                }
                g_dev[i].removed = 0;
                if (g_nhmap < 128) {
                    LONG k = g_nhmap;
                    g_hmap[k].h = h;
                    g_hmap[k].type = type;
                    g_hmap[k].idx = i;
                    InterlockedIncrement(&g_nhmap);
                }
                LeaveCriticalSection(&g_cs);
                free(tmp);
                return i;
            }
        }
    }
    if (g_ndev >= MAXDEV) {
        LeaveCriticalSection(&g_cs);
        free(tmp);
        return -1;
    }
    g_dev[g_ndev] = *tmp;
    int idx = g_ndev++;
    if (type == RIM_TYPEKEYBOARD && g_nhmap < 128) {
        LONG k = g_nhmap;
        g_hmap[k].h = h;
        g_hmap[k].type = type;
        g_hmap[k].idx = idx;
        InterlockedIncrement(&g_nhmap);
    }
    LeaveCriticalSection(&g_cs);
    free(tmp);
    return idx;
}

/* Giris is parcaciginda cagrilir: ASLA bloklayici USB/HID I/O yapmaz.
 * Yeni bir cihaz gorulurse hizli yer tutucu acar ve DevInfoThread'i uyandirir. */
static int FindOrAddDevFast(HANDLE h, int type) {
    int slot = CacheSlot(type);
    int c = g_cache[slot];
    if (c >= 0 && c < g_ndev && g_dev[c].h == h && g_dev[c].type == type) return c;

    if (type == RIM_TYPEKEYBOARD) {
        LONG nhm = g_nhmap;
        for (LONG i = 0; i < nhm; i++)
            if (g_hmap[i].h == h && g_hmap[i].type == type) {
                g_cache[slot] = g_hmap[i].idx;
                return g_cache[slot];
            }
    }
    for (int i = 0; i < g_ndev; i++)
        if (g_dev[i].h == h && g_dev[i].type == type) {
            g_cache[slot] = i;
            return i;
        }
    if (g_ndev >= MAXDEV) return -1;

    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_ndev; i++)
        if (g_dev[i].h == h && g_dev[i].type == type) {
            g_dev[i].removed = 0;
            LeaveCriticalSection(&g_cs);
            g_cache[slot] = i;
            return i;
        }
    if (g_ndev >= MAXDEV) {
        LeaveCriticalSection(&g_cs);
        return -1;
    }
    int idx = g_ndev;
    Dev *d = &g_dev[idx];
    memset(d, 0, sizeof *d);
    d->h = h;
    d->type = type;
    d->pendingInfo = 1;
    wcscpy_s(d->name, 160, L"...");
    wcscpy_s(d->mfg, 128, Tr(STR_D_UNKNOWN_MFG));
    wcscpy_s(d->conn, 32, L"—");
    g_ndev = idx + 1;
    if (type == RIM_TYPEKEYBOARD && g_nhmap < 128) {
        LONG k = g_nhmap;
        g_hmap[k].h = h;
        g_hmap[k].type = type;
        g_hmap[k].idx = idx;
        InterlockedIncrement(&g_nhmap);
    }
    LeaveCriticalSection(&g_cs);

    if (g_devInfoEvt) SetEvent(g_devInfoEvt);
    g_cache[slot] = idx;
    return idx;
}

static void RefreshDeviceListSync(void) {
    UINT n = 0;
    if (GetRawInputDeviceList(NULL, &n, sizeof(RAWINPUTDEVICELIST)) != 0 || n == 0) return;
    UINT cap = n + 16;
    RAWINPUTDEVICELIST *list = (RAWINPUTDEVICELIST *)calloc(cap, sizeof(RAWINPUTDEVICELIST));
    if (!list) return;
    UINT got = GetRawInputDeviceList(list, &cap, sizeof(RAWINPUTDEVICELIST));
    if (got != (UINT)-1) {
        /* Mevcut cihazlardan listede kalmayanlari cikarildi olarak isaretle */
        EnterCriticalSection(&g_cs);
        for (int i = 0; i < g_ndev; i++) {
            if (!g_dev[i].h) continue;
            int present = 0;
            for (UINT j = 0; j < got; j++) {
                if (list[j].hDevice == g_dev[i].h) { present = 1; break; }
            }
            if (!present && g_dev[i].type == RIM_TYPEKEYBOARD) {
                LONG nhm = g_nhmap;
                for (LONG k = 0; k < nhm && !present; k++) {
                    if (g_hmap[k].idx != i) continue;
                    for (UINT j = 0; j < got; j++)
                        if (list[j].hDevice == g_hmap[k].h) { present = 1; break; }
                }
            }
            /* Cikarilmis gorunen cihaz geri geldiyse bilgisini tazele: ayni tutamak baska
             * bir porta / hiza (Full-Speed <-> High-Speed) takilmis cihaza ait olabilir. */
            if (present && g_dev[i].removed) g_dev[i].pendingInfo = 1;
            g_dev[i].removed = !present;
        }
        LeaveCriticalSection(&g_cs);

        for (UINT i = 0; i < got; i++) {
            if (list[i].dwType == RIM_TYPEMOUSE || list[i].dwType == RIM_TYPEKEYBOARD)
                AddOrMergeDevFull(list[i].hDevice, (int)list[i].dwType);
            else if (list[i].dwType == RIM_TYPEHID && IsPadDevice(list[i].hDevice))
                AddOrMergeDevFull(list[i].hDevice, RIM_PAD);
        }
    }
    free(list);
}

static volatile LONG g_refreshAgain = 0;

static DWORD WINAPI DevInfoThread(LPVOID param) {
    (void)param;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    ULONGLONG againAt = 0; /* PnP bildiriminden sonra ikinci tarama zamani */
    for (;;) {
        DWORD timeout = INFINITE;
        if (againAt) {
            ULONGLONG t = GetTickCount64();
            timeout = againAt > t ? (DWORD)(againAt - t) : 0;
        }
        WaitForSingleObject(g_devInfoEvt, timeout);
        if (InterlockedCompareExchange(&g_devInfoStop, 0, 0)) break;

        /* Windows'un ham giris cihaz listesi PnP bildirimiyle ayni anda guncellenmeyebilir;
         * bildirimden ~1 sn sonra liste bir kez daha taranir. */
        if (againAt && GetTickCount64() >= againAt) {
            againAt = 0;
            InterlockedExchange(&g_refreshDevs, 1);
        }
        if (InterlockedExchange(&g_refreshAgain, 0)) againAt = GetTickCount64() + 1000;

        if (InterlockedExchange(&g_refreshDevs, 0))
            RefreshDeviceListSync();

        for (;;) {
            if (InterlockedCompareExchange(&g_devInfoStop, 0, 0)) break;
            HANDLE h = NULL;
            int type = 0, target = -1;
            EnterCriticalSection(&g_cs);
            for (int i = 0; i < g_ndev; i++) {
                if (g_dev[i].pendingInfo) {
                    target = i;
                    h = g_dev[i].h;
                    type = g_dev[i].type;
                    g_dev[i].pendingInfo = 0;
                    break;
                }
            }
            LeaveCriticalSection(&g_cs);
            if (target < 0) break;

            Dev *tmp = (Dev *)calloc(1, sizeof(Dev));
            if (!tmp) break;
            tmp->h = h;
            tmp->type = type;
            QueryDevInfo(tmp);

            EnterCriticalSection(&g_cs);
            if (target < g_ndev && g_dev[target].h == h)
                CopyDevMeta(&g_dev[target], tmp);
            LeaveCriticalSection(&g_cs);
            free(tmp);
        }
        if (g_hwnd) InvalidateRect(g_hwnd, NULL, FALSE);
    }
    return 0;
}

void InitDevicesSync(void) {
    RefreshDeviceListSync();
}

void StartDevInfoWorker(void) {
    InterlockedExchange(&g_devInfoStop, 0);
    g_devInfoEvt = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (g_devInfoEvt)
        g_devInfoThread = CreateThread(NULL, 0, DevInfoThread, NULL, 0, NULL);
}

/* Ana pencere WM_DEVICECHANGE aldiginda (cihaz takildi / cikarildi) cagrilir.
 * Raw Input'un RIDEV_DEVNOTIFY bildirimi KULLANILMAZ: Microsoft'a gore bu bildirim
 * ham giris kuyrugundan gelir ve toplu okuma duzeni (GetRawInputBuffer + WM_INPUT
 * disindaki iletileri suzen PeekMessage) onu alamaz; is parcacigi bos donmeye baslar. */
void RequestDeviceRefresh(void) {
    if (!g_devInfoEvt) return;
    InterlockedExchange(&g_refreshDevs, 1);
    InterlockedExchange(&g_refreshAgain, 1);
    SetEvent(g_devInfoEvt);
}

void StopDevInfoWorker(void) {
    if (!g_devInfoEvt) return;
    InterlockedExchange(&g_devInfoStop, 1);
    SetEvent(g_devInfoEvt);
    if (g_devInfoThread) {
        WaitForSingleObject(g_devInfoThread, 1000);
        CloseHandle(g_devInfoThread);
        g_devInfoThread = NULL;
    }
    CloseHandle(g_devInfoEvt);
    g_devInfoEvt = NULL;
}

/* ======================================================================
 *  Giris is parcacigi
 * ====================================================================== */
static LARGE_INTEGER g_qpf, g_winStart;
static LONGLONG g_lastKbQpc = 0;
static HWND g_inputHwnd = NULL;
static int g_wasIdle = 1;      /* bir onceki 100 ms penceresi tamamen hareketsiz miydi */
static int g_curAny = 0;       /* bu pencerede simdiye kadar en az 1 rapor geldi mi */
static int g_winLostFg = 0;    /* bu pencere sirasinda pencere arka plana dustu mu */

/* ---- tanilama / diagnostics: yalnizca giris is parcacigi yazar, ~1 sn'de bir g_diag'a aktarilir ---- */
InputDiag g_diag;
static struct {
    long pkts, viaBuf, viaMsg, sw, sink, maxBatch, idleWakes, moveN;
    double move, ms;
} g_dacc;
static long g_strayTotal = 0;          /* acilistan beri ham giris kuyrugundan cikan baska ileti */
static unsigned long g_pktSeq = 0;     /* surekli artan paket sayaci (bos uyanma tespiti) */
static int g_dSrcBuf = 0;              /* su an islenen paketler GetRawInputBuffer'dan mi */
static unsigned char g_cpuKind[256];   /* mantiksal islemci -> 0 bilinmiyor, 1 E-core, 2 P-core */

/* Hibrit islemcilerde (P-core / E-core) cekirdek turunu ogren ve giris is parcacigini
 * P-core kumesine yonlendir (Windows 10+, Win7'de atlanir). */
static void InitCpuKinds(void) {
    memset(g_cpuKind, 0, sizeof g_cpuKind);
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    typedef BOOL(WINAPI * PFN)(PSYSTEM_CPU_SET_INFORMATION, ULONG, PULONG, HANDLE, ULONG);
    PFN pGet = k ? (PFN)GetProcAddress(k, "GetSystemCpuSetInformation") : NULL;
    if (!pGet) return;
    ULONG len = 0;
    pGet(NULL, 0, &len, GetCurrentProcess(), 0);
    if (len == 0 || len > 1024 * 1024) return;
    BYTE *buf = (BYTE *)malloc(len);
    if (!buf) return;
    if (pGet((PSYSTEM_CPU_SET_INFORMATION)buf, len, &len, GetCurrentProcess(), 0)) {
        int minEff = 255, maxEff = -1;
        for (ULONG off = 0; off + sizeof(DWORD) * 2 <= len;) {
            PSYSTEM_CPU_SET_INFORMATION s = (PSYSTEM_CPU_SET_INFORMATION)(buf + off);
            if (s->Size == 0) break;
            if (s->Type == CpuSetInformation && s->CpuSet.Group == 0) {
                if (s->CpuSet.EfficiencyClass < minEff) minEff = s->CpuSet.EfficiencyClass;
                if (s->CpuSet.EfficiencyClass > maxEff) maxEff = s->CpuSet.EfficiencyClass;
            }
            off += s->Size;
        }
        if (maxEff > minEff) { /* yalnizca hibrit islemcide anlamli */
            ULONG pIds[256];
            ULONG nP = 0;
            for (ULONG off = 0; off + sizeof(DWORD) * 2 <= len;) {
                PSYSTEM_CPU_SET_INFORMATION s = (PSYSTEM_CPU_SET_INFORMATION)(buf + off);
                if (s->Size == 0) break;
                if (s->Type == CpuSetInformation && s->CpuSet.Group == 0) {
                    int isP = s->CpuSet.EfficiencyClass == maxEff;
                    g_cpuKind[s->CpuSet.LogicalProcessorIndex] = s->CpuSet.EfficiencyClass == minEff ? 1 : 2;
                    if (isP && nP < 256) pIds[nP++] = s->CpuSet.Id;
                }
                off += s->Size;
            }
            if (nP > 0) {
                typedef BOOL(WINAPI * PFN_SetCpu)(HANDLE, const ULONG *, ULONG);
                PFN_SetCpu pSetCpu = (PFN_SetCpu)GetProcAddress(k, "SetThreadSelectedCpuSets");
                if (pSetCpu) pSetCpu(GetCurrentThread(), pIds, nP);
            }
        }
    }
    free(buf);
}

/* MMCSS (Multimedia Class Scheduler Service) ile giris is parcacigini gercek zamanli
 * oncelik bandina (~26) al: yonetici izni gerektirmez, diger normal/AboveNormal
 * sureclerin onunde zamanlanir. Win7+ uyumlu, avrt.dll guvenli yuklenir. */
typedef BOOL(WINAPI * PFN_AvRevert)(HANDLE);
static PFN_AvRevert g_pAvRevert = NULL;

static HANDLE BoostInputThreadMmcss(void) {
    HMODULE m = LoadSystemDll(L"avrt.dll");
    if (!m) return NULL;
    typedef HANDLE(WINAPI * PFN_AvSet)(LPCWSTR, LPDWORD);
    typedef BOOL(WINAPI * PFN_AvPrio)(HANDLE, int);
    PFN_AvSet pSet = (PFN_AvSet)GetProcAddress(m, "AvSetMmThreadCharacteristicsW");
    PFN_AvPrio pPrio = (PFN_AvPrio)GetProcAddress(m, "AvSetMmThreadPriority");
    g_pAvRevert = (PFN_AvRevert)GetProcAddress(m, "AvRevertMmThreadCharacteristics");
    if (!pSet) return NULL;
    DWORD idx = 0;
    HANDLE h = pSet(L"Pro Audio", &idx);
    if (!h) h = pSet(L"Games", &idx);
    if (h && pPrio) pPrio(h, 2 /* AVRT_PRIORITY_CRITICAL */);
    return h;
}

static inline void DiagPacket(const RAWINPUT *ri, long n) {
    g_pktSeq += (unsigned long)n;
    g_dacc.pkts += n;
    if (g_dSrcBuf) g_dacc.viaBuf += n; else g_dacc.viaMsg += n;
    if (ri->header.wParam == RIM_INPUTSINK) g_dacc.sink += n;
    if (ri->header.hDevice == NULL) g_dacc.sw += n;
    if (ri->header.dwType == RIM_TYPEMOUSE && !(ri->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
        g_dacc.move += labs(ri->data.mouse.lLastX) + labs(ri->data.mouse.lLastY);
        g_dacc.moveN++;
    }
}

/* Rollover icinden, g_cs tutulurken cagrilir. */
static void DiagPublish(double el) {
    g_dacc.ms += el;
    if (g_dacc.ms < 1000.0) return;
    double k = 1000.0 / g_dacc.ms;
    g_diag.valid = 1;
    g_diag.pkts = (long)(g_dacc.pkts * k + 0.5);
    g_diag.viaBuf = (long)(g_dacc.viaBuf * k + 0.5);
    g_diag.viaMsg = (long)(g_dacc.viaMsg * k + 0.5);
    g_diag.sw = (long)(g_dacc.sw * k + 0.5);
    g_diag.sinkPct = g_dacc.pkts ? (int)(100.0 * g_dacc.sink / g_dacc.pkts + 0.5) : 0;
    g_diag.avgMove = g_dacc.moveN ? g_dacc.move / g_dacc.moveN : 0;
    g_diag.maxBatch = g_dacc.maxBatch;
    g_diag.idleWakes = (long)(g_dacc.idleWakes * k + 0.5);
    g_diag.stray = g_strayTotal;
    DWORD cpu = GetCurrentProcessorNumber();
    g_diag.cpu = (int)cpu;
    g_diag.cpuKind = cpu < 256 ? g_cpuKind[cpu] : 0;
    memset(&g_dacc, 0, sizeof g_dacc);
}

/* Windows 10/11'de giris is parcaciginin E-Core / EcoQoS'a dusmesini onle (Win7 uyumlu). */
static void DisableThreadThrottling(void) {
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    if (!k) return;
    typedef BOOL(WINAPI *PFN_SetThrInfo)(HANDLE, int, LPVOID, DWORD);
    PFN_SetThrInfo pSet = (PFN_SetThrInfo)GetProcAddress(k, "SetThreadInformation");
    if (!pSet) return;
    struct { ULONG Version; ULONG ControlMask; ULONG StateMask; } st;
    st.Version = 1;     /* THREAD_POWER_THROTTLING_CURRENT_VERSION */
    st.ControlMask = 1; /* THREAD_POWER_THROTTLING_EXECUTION_SPEED */
    st.StateMask = 0;
    pSet(GetCurrentThread(), 3 /* ThreadPowerThrottling */, &st, sizeof st);
}

/* ---- jitter: okuma basina ortalama rapor araligi ----
 * Windows 8 kHz'de raporlari toplu teslim eder ve RAWINPUT zaman damgasi tasimaz;
 * tek tek raporlarin gelis ani olculemez. Olculebilen: bir cihazdan paket getiren
 * art arda iki okuma arasindaki sure / ikinci okumadaki paket sayisi. Is parcacigi
 * yetisebildiginde (okuma basina 1-2 paket) bu gercek araliga yakindir.
 * Sayima (winCount) dokunulmaz; kilitsiz yazilir, arayuz g_cs altinda kopyalar. */
static int g_jitTouched[MAXDEV];
static int g_nJitTouched = 0;
static LONG g_jitEpoch = 0;

static inline void JitMark(int i, int n) {
    Dev *d = &g_dev[i];
    if (d->jitPend == 0 && g_nJitTouched < MAXDEV) g_jitTouched[g_nJitTouched++] = i;
    d->jitPend += n;
}

static void JitFlush(void) {
    if (g_nJitTouched == 0) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    LONG ep = g_statsEpoch;
    if (ep != g_jitEpoch) { /* Sifirla: arayuz is parcacigi yerine burada temizlenir (yaris yok) */
        g_jitEpoch = ep;
        for (int i = 0; i < g_ndev; i++) {
            g_dev[i].jitHead = g_dev[i].jitLen = 0;
            g_dev[i].jitLastQpc = 0;
        }
    }
    for (int k = 0; k < g_nJitTouched; k++) {
        int i = g_jitTouched[k];
        Dev *d = &g_dev[i];
        int n = d->jitPend;
        d->jitPend = 0;
        if (n <= 0 || g_paused) { d->jitLastQpc = 0; continue; }
        if (d->jitLastQpc) {
            double us = (double)(now.QuadPart - d->jitLastQpc) * 1e6 / (double)g_qpf.QuadPart;
            if (us < JIT_GAP_US) {
                g_jitBuf[i].iv[d->jitHead] = (float)(us / n);
                d->jitHead = (d->jitHead + 1) % JIT_N;
                if (d->jitLen < JIT_N) d->jitLen++;
                d->jitSeq++;
            }
        }
        d->jitLastQpc = now.QuadPart;
    }
    g_nJitTouched = 0;
}

/* Hareketsizlikten sonra gelen ilk fare/kumanda paketinde pencere baslangicini
 * paketin gelis anina hizala ki ilk 100 ms penceresi olu bekleme suresiyle bolunmesin. */
static inline void AlignWindowOnFirstPacket(void) {
    if (!g_curAny) {
        g_curAny = 1;
        if (g_wasIdle) {
            QueryPerformanceCounter(&g_winStart);
            g_winLostFg = (g_hwnd && GetForegroundWindow() != g_hwnd);
        }
    }
}

/* Klavye olayi: yalnizca ZAMANI kullanilir. Hangi tusa basildigi hicbir
 * yerde saklanmaz; tus kodu sadece o anki "basili mi" bitini (otomatik
 * tekrari ayiklamak icin) gunceller. Pencere onde degilse olay yok sayilir. */
static void ProcessKeyboard(const RAWINPUT *ri) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    HANDLE h = ri->header.hDevice;
    if (h == NULL) return;                       /* yazilimsal (SendInput) girisler */
    if (!g_kbActive) {
        /* Ekran paneli: yalnizca olay SAYISI (olay/sn). Aralik olculmez, tus kodu yalnizca
         * otomatik tekrari ayiklamak icin "basili mi" bitine yazilir ve saklanmaz. */
        const RAWKEYBOARD *k = &ri->data.keyboard;
        if (k->VKey == 0xFF) return;
        int i = FindOrAddDevFast(h, RIM_TYPEKEYBOARD);
        if (i < 0) return;
        unsigned key = (k->MakeCode & 0xFF) | ((k->Flags & RI_KEY_E0) ? 0x100 : 0);
        int isBreak = (k->Flags & RI_KEY_BREAK) != 0;
        EnterCriticalSection(&g_cs);
        Dev *d = &g_dev[i];
        unsigned char bit = (unsigned char)(1u << (key & 7));
        int wasDown = (d->down[key >> 3] & bit) != 0;
        if (isBreak) d->down[key >> 3] &= (unsigned char)~bit;
        else d->down[key >> 3] |= bit;
        if (isBreak || !wasDown) { d->kbWin++; d->lastActive = GetTickCount64(); }
        LeaveCriticalSection(&g_cs);
        return;
    }
    if (g_paused) return;
    static int lostFocus = 0;
    if (GetForegroundWindow() != g_hwnd) { lostFocus = 1; return; } /* arka planda dinleme yok */
    if (lostFocus) {
        /* odak disindayken kacirilan birakma olaylari yuzunden takili kalan tuslari temizle */
        lostFocus = 0;
        EnterCriticalSection(&g_cs);
        for (int j = 0; j < g_ndev; j++) {
            memset(g_dev[j].down, 0, sizeof g_dev[j].down);
            g_dev[j].lastQpc = g_dev[j].lastReportQpc = 0;
        }
        KeyTestReleaseAll();
        LeaveCriticalSection(&g_cs);
    }
    const RAWKEYBOARD *k = &ri->data.keyboard;
    if (k->VKey == 0xFF) return;                 /* E1/sahte olaylar */
    g_lastKbQpc = now.QuadPart;
    int i = FindOrAddDevFast(h, RIM_TYPEKEYBOARD);
    if (i < 0) return;
    unsigned key = (k->MakeCode & 0xFF) | ((k->Flags & RI_KEY_E0) ? 0x100 : 0);
    int isBreak = (k->Flags & RI_KEY_BREAK) != 0;
    EnterCriticalSection(&g_cs);
    KeyTestEvent(k, now.QuadPart, g_qpf.QuadPart); /* tus testi (yalnizca bellekte, ekranda) */
    Dev *d = &g_dev[i];
    unsigned char bit = (unsigned char)(1u << (key & 7));
    int wasDown = (d->down[key >> 3] & bit) != 0;
    if (isBreak) d->down[key >> 3] &= (unsigned char)~bit;
    else d->down[key >> 3] |= bit;
    if (!isBreak && wasDown) { LeaveCriticalSection(&g_cs); return; } /* otomatik tekrar */
    d->kbWin++; /* ekran paneli: olay/sn */
    if (d->lastQpc) {
        double dtEvent = (double)(now.QuadPart - d->lastQpc) * 1e6 / (double)g_qpf.QuadPart;
        /* USB donanim sorgulama siniri biliniyorsa (orn. Full-Speed = 1000 Hz -> 1000 us),
         * bu sureden belirgin bicimde kisa (< %72) aralikta yeni bir USB raporu gelemez;
         * gelen olay ayni USB raporundaki diger tustur (Windows kancasi vb. ile gecikmis). */
        double sameUs = KB_SAME_US;
        if (d->usbMaxHz > 0) {
            double usbMin = 0.72e6 / (double)d->usbMaxHz;
            if (usbMin > sameUs) sameUs = usbMin;
        }
        if (dtEvent < sameUs) {
            d->kbSame++;
            d->kbEvents++;
            d->lastQpc = now.QuadPart;
            d->lastActive = GetTickCount64();
            LeaveCriticalSection(&g_cs);
            return;
        }
        /* Eger onceki olaydan >= 600 us sonra geldiyse bu olay Windows teslim
         * kuyrugunda beklememistir; araligi kuyrukta gecikmis ara olaydan degil,
         * onceki kuyruksuz rapor baslangicindan (lastReportQpc) olc ki faz kaymasin. */
        LONGLONG refQpc = (dtEvent >= 600.0 && d->lastReportQpc) ? d->lastReportQpc : d->lastQpc;
        double us = (double)(now.QuadPart - refQpc) * 1e6 / (double)g_qpf.QuadPart;
        if (us < KB_MAX_US) {
            g_kbBuf[i].iv[d->ivHead] = (float)us;
            d->ivHead = (d->ivHead + 1) % KB_IV;
            if (d->ivLen < KB_IV) d->ivLen++;
        }
        if (dtEvent >= 600.0 || !d->lastReportQpc)
            d->lastReportQpc = now.QuadPart;
    } else {
        d->lastReportQpc = now.QuadPart;
    }
    d->lastQpc = now.QuadPart;
    d->kbEvents++;
    d->lastActive = GetTickCount64();
    LeaveCriticalSection(&g_cs);
    InterlockedIncrement(&g_uiGen);
}

/* RIDEV_DEVNOTIFY bilerek kullanilmaz (bkz. RequestDeviceRefresh): cihaz degisikligi
 * bildirimi ham giris kuyruguna duser, toplu okuma onu alamaz ve kuyrugu tikar. */
static void RegisterSingleUsage(USHORT usage, int on) {
    RAWINPUTDEVICE rid;
    rid.usUsagePage = 0x01;
    rid.usUsage = usage;
    if (on) {
        rid.dwFlags = RIDEV_INPUTSINK;
        rid.hwndTarget = g_inputHwnd;
        RegisterRawInputDevices(&rid, 1, sizeof rid);
    } else {
        rid.dwFlags = RIDEV_REMOVE;
        rid.hwndTarget = NULL;
        RegisterRawInputDevices(&rid, 1, sizeof rid);
    }
}

static void RegisterPadUsages(int on) {
    static const USHORT kPadUsages[3] = {0x04, 0x05, 0x08};
    RAWINPUTDEVICE pads[3];
    for (int i = 0; i < 3; i++) {
        pads[i].usUsagePage = 0x01;
        pads[i].usUsage = kPadUsages[i];
        pads[i].dwFlags = on ? RIDEV_INPUTSINK : RIDEV_REMOVE;
        pads[i].hwndTarget = on ? g_inputHwnd : NULL;
    }
    RegisterRawInputDevices(pads, 3, sizeof pads[0]);
}

/* Hangi cihaz turlerinin Raw Input'a kayitli oldugu.
 *  - Varsayilan: yalnizca aktif sekmenin turu. Boylece 8000 Hz fare testi sirasinda kumanda
 *    jiroskop raporlari kuyrugu kirletmez, klavye testi sirasinda da fare hareketleri
 *    mikrosaniye olcumunu bozmaz.
 *  - Ekran paneli / uzun sureli kayit acikken (g_capExtra) ek turler de dinlenir.
 *  - Hassas klavye olcumu (tekil ileti yolu, g_kbActive) yalnizca KLAVYE sekmesi acik ve
 *    pencere ondeyken calisir; o sirada fare ve kumanda dinlenmez (8 kHz fare paketleri
 *    tekil ileti yolunu bogar). */
static int g_capTab = -1;      /* son WM_APP_TAB */
static int g_capMask = 0;      /* su an kayitli turler (CAP_*) */
static int g_capPrecise = 0;   /* su an hassas klavye modunda mi */

/* ---- Windows 11 arka plan 125 Hz fare kisitlamasi icin WH_MOUSE_LL yedek yolu ----
 * Windows 11, pencere arka plandayken RIDEV_INPUTSINK fare raporlarini ~125 Hz'e (8 ms)
 * birlestirir (RawMouseThrottleEnabled=0 oturum yeniden acilana kadar etkinlesmez).
 * Yalnizca arka plandayken, fare dinleniyorken ve Windows kisitlamasi aktifken hafif bir
 * WH_MOUSE_LL kancasi kurulur; on plana gecilince hemen kaldirilir. Kanca icinde kilit
 * veya bloklayici cagri yoktur; cihaz kimligi (hDevice) arka plandaki RIM_INPUTSINK
 * paketlerinden takip edilir. */
#ifndef LLMHF_LOWER_IL_INJECTED
#define LLMHF_LOWER_IL_INJECTED 0x00000002
#endif
static HHOOK g_bgHook = NULL;
static int g_bgMouseDev = -1;
static volatile LONG g_bgHookFailed = 0;
static volatile LONG g_isFg = 1;

int BgMouseThrottled(void) {
    if (!ThrottleLimitsCached()) return 0;
    return InterlockedCompareExchange(&g_bgHookFailed, 0, 0) ? 1 : 0;
}

static int SelectBgMouseDev(void) {
    if (g_bgMouseDev >= 0 && g_bgMouseDev < g_ndev) {
        const Dev *d = &g_dev[g_bgMouseDev];
        if (d->type == RIM_TYPEMOUSE && !d->removed && !d->isVirtual) return g_bgMouseDev;
    }
    int sel = g_selT[0];
    if (sel >= 0 && sel < g_ndev) {
        const Dev *d = &g_dev[sel];
        if (d->type == RIM_TYPEMOUSE && !d->removed && !d->isVirtual) return sel;
    }
    for (int i = 0; i < g_ndev; i++) {
        const Dev *d = &g_dev[i];
        if (d->type == RIM_TYPEMOUSE && !d->removed && !d->isVirtual) return i;
    }
    for (int i = 0; i < g_ndev; i++) {
        if (g_dev[i].type == RIM_TYPEMOUSE && !g_dev[i].removed) return i;
    }
    return -1;
}

static LRESULT CALLBACK BgMouseHookProc(int code, WPARAM w, LPARAM l) {
    (void)w;
    if (code == HC_ACTION && !g_paused && !g_isFg) {
        const MSLLHOOKSTRUCT *ms = (const MSLLHOOKSTRUCT *)l;
        if (ms && !(ms->flags & (LLMHF_INJECTED | LLMHF_LOWER_IL_INJECTED))) {
            int i = SelectBgMouseDev();
            if (i >= 0) {
                AlignWindowOnFirstPacket();
                g_dev[i].winCount++;
                JitMark(i, 1);
                g_pktSeq++;
                g_dacc.pkts++;
                g_dacc.viaMsg++;
            }
        }
    }
    return CallNextHookEx(NULL, code, w, l);
}

static void SyncBgMouseHook(int want) {
    if (want && !g_bgHook) {
        g_bgHook = SetWindowsHookExW(WH_MOUSE_LL, BgMouseHookProc, g_inst, 0);
        InterlockedExchange(&g_bgHookFailed, g_bgHook ? 0 : 1);
    } else if (!want && g_bgHook) {
        UnhookWindowsHookEx(g_bgHook);
        g_bgHook = NULL;
    }
}

static void ApplyCapture(int mask, int precise) {
    if (mask == g_capMask && precise == g_capPrecise) return;
    int removed = g_capMask & ~mask, added = mask & ~g_capMask;
    int modeChanged = precise != g_capPrecise;

    if (g_capPrecise && !precise) InterlockedExchange(&g_kbActive, 0);
    if (removed & CAP_M) RegisterSingleUsage(0x02, 0);
    if (removed & CAP_K) RegisterSingleUsage(0x06, 0);
    if (removed & CAP_P) RegisterPadUsages(0);
    if (modeChanged || (removed & CAP_K)) {
        /* tus basili bitleri ve aralik referanslari bir moddan digerine tasinmaz */
        EnterCriticalSection(&g_cs);
        for (int i = 0; i < g_ndev; i++) {
            memset(g_dev[i].down, 0, sizeof g_dev[i].down);
            g_dev[i].lastQpc = g_dev[i].lastReportQpc = 0;
        }
        KeyTestReleaseAll();
        LeaveCriticalSection(&g_cs);
    }

    /* Kaldirilan turden kuyrukta kalmis WM_INPUT mesajlarini temizle */
    if (g_inputHwnd && (removed || modeChanged)) {
        MSG drain;
        while (PeekMessageW(&drain, g_inputHwnd, WM_INPUT, WM_INPUT, PM_REMOVE)) {
            if (GET_RAWINPUT_CODE_WPARAM(drain.wParam) == RIM_INPUT)
                DefWindowProcW(drain.hwnd, drain.message, drain.wParam, drain.lParam);
        }
    }

    /* fare / kumanda sayimi degistiyse 100 ms penceresini temiz baslat */
    if (modeChanged || ((removed | added) & (CAP_M | CAP_P))) {
        for (int i = 0; i < g_ndev; i++) g_dev[i].winCount = 0;
        g_wasIdle = 1;
        g_curAny = 0;
        g_lastKbQpc = 0;
        QueryPerformanceCounter(&g_winStart);
        g_winLostFg = (g_hwnd && GetForegroundWindow() != g_hwnd);
    }

    if (added & CAP_M) RegisterSingleUsage(0x02, 1);
    if (added & CAP_K) RegisterSingleUsage(0x06, 1);
    if (added & CAP_P) RegisterPadUsages(1);
    if (precise && !g_capPrecise) InterlockedExchange(&g_kbActive, 1);
    g_capMask = mask;
    g_capPrecise = precise;

    if (added && g_devInfoEvt) {
        InterlockedExchange(&g_refreshDevs, 1);
        SetEvent(g_devInfoEvt);
    }
}

static void UpdateCapture(void) {
    if (g_capTab < 0) {
        SyncBgMouseHook(0);
        ApplyCapture(0, 0);
        return;
    }
    int fg = g_hwnd && GetForegroundWindow() == g_hwnd;
    InterlockedExchange(&g_isFg, fg ? 1 : 0);
    if (g_capTab == 1 && fg) {
        SyncBgMouseHook(0);
        ApplyCapture(CAP_K, 1);
        return;
    }
    int m = (g_capTab == 0) ? CAP_M : (g_capTab == TAB_PAD) ? CAP_P : 0;
    int mask = m | (int)g_capExtra;
    ApplyCapture(mask, 0);
    SyncBgMouseHook(!fg && (mask & CAP_M) && !g_paused && ThrottleLimitsCached());
}

/* Giris is parcacigina yollanan denetim iletileri (pencereye degil, is parcacigina). */
static int HandleThreadMsg(const MSG *msg) {
    if (msg->hwnd != NULL) return 0;
    if (msg->message == WM_APP_TAB) { g_capTab = (int)msg->wParam; UpdateCapture(); return 1; }
    if (msg->message == WM_APP_CAPTURE) { UpdateCapture(); return 1; }
    return 0;
}

/* Kumanda: fare gibi yalnizca rapor SAYISI kullanilir. Raporun icerigi
 * (tus / eksen durumu) okunmaz; sadece ilk bayt (rapor kimligi) ve boyut
 * tutulur. Bunlar ornegin DualSense'in Bluetooth'ta temel modda (0x01) mi
 * tam modda (0x31) mi oldugunu gostermek icin kullanilir. */
static void ProcessPad(const RAWINPUT *ri) {
    const RAWHID *hid = &ri->data.hid;
    if (hid->dwCount == 0) return;
    DiagPacket(ri, (long)hid->dwCount);
    if (ri->header.hDevice == NULL) return;
    int i = FindOrAddDevFast(ri->header.hDevice, RIM_PAD);
    if (i < 0) return;
    AlignWindowOnFirstPacket();
    Dev *d = &g_dev[i];
    d->winCount += (int)hid->dwCount;
    JitMark(i, (int)hid->dwCount);
    if (hid->dwSizeHid > 0) {
        d->padRid = hid->bRawData[0];
        d->padSize = (USHORT)(hid->dwSizeHid > 0xFFFF ? 0xFFFF : hid->dwSizeHid);
    }
}

static inline void ProcessRaw(const RAWINPUT *ri) {
    if (ri->header.dwType == RIM_TYPEKEYBOARD) { ProcessKeyboard(ri); return; }
    if (ri->header.dwType == RIM_TYPEHID) { ProcessPad(ri); return; }
    if (ri->header.dwType != RIM_TYPEMOUSE) return;
    if (g_bgHook && ri->header.wParam == RIM_INPUTSINK) {
        /* Arka plan WH_MOUSE_LL kancasi sayimi ve jitter'i ustlendi; kisitlanmis
         * RIM_INPUTSINK paketi yalnizca aktif fare cihazini belirlemek icin kullanilir. */
        if (ri->header.hDevice != NULL) {
            int i = FindOrAddDevFast(ri->header.hDevice, RIM_TYPEMOUSE);
            if (i >= 0) {
                g_bgMouseDev = i;
                if (g_trailOn && !(ri->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) &&
                    (ri->data.mouse.lLastX | ri->data.mouse.lLastY))
                    TrailPush(ri->data.mouse.lLastX, ri->data.mouse.lLastY);
            }
        }
        return;
    }
    DiagPacket(ri, 1);
    if (ri->header.hDevice == NULL) return; /* yazilimsal (SendInput) fare girislerini yok say */
    int i = FindOrAddDevFast(ri->header.hDevice, RIM_TYPEMOUSE);
    if (i >= 0) {
        g_bgMouseDev = i;
        AlignWindowOnFirstPacket();
        g_dev[i].winCount++;
        JitMark(i, 1);
        /* iz testi: hareket iceren her goreli rapor (tus / tekerlek raporlari haric) */
        if (g_trailOn && !(ri->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) &&
            (ri->data.mouse.lLastX | ri->data.mouse.lLastY))
            TrailPush(ri->data.mouse.lLastX, ri->data.mouse.lLastY);
    }
}

static void Rollover(int force) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double el = (double)(now.QuadPart - g_winStart.QuadPart) * 1000.0 / (double)g_qpf.QuadPart;
    if (el < WIN_MS && !force) return;
    ULONGLONG tick = GetTickCount64();
    int nowBg = (g_hwnd && GetForegroundWindow() != g_hwnd);
    unsigned char winBg = (unsigned char)((g_winLostFg || nowBg) ? 1 : 0);
    int anyMoved = 0;

    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_ndev; i++) {
        Dev *d = &g_dev[i];
        if (d->type == RIM_TYPEKEYBOARD) {
            /* ekran paneli icin olay/sn (~0,5 sn ustel ortalama) */
            float r = (float)(d->kbWin * 1000.0 / el);
            d->kbRate = d->kbRate * 0.6f + r * 0.4f;
            if (d->kbRate < 0.05f) d->kbRate = 0;
            d->kbWin = 0;
            continue;
        }
        if (d->type != RIM_TYPEMOUSE && d->type != RIM_PAD) continue;
        int c = d->winCount;
        d->winCount = 0;
        if (c > 0) anyMoved = 1;
        if (g_paused) continue;
        d->hist[d->head].cnt = c;
        d->hist[d->head].ms = (float)el;
        d->hist[d->head].bg = winBg;
        d->head = (d->head + 1) % HIST;
        if (d->len < HIST) d->len++;
        d->histSeq++;
        d->total += c;
        d->lastRate = c * 1000.0 / el;
        if (c > 0) d->lastActive = tick;
    }
    DiagPublish(el);
    LeaveCriticalSection(&g_cs);

    /* Grafik son 15 sn'yi kaydirarak gosterir: son veriden sonra da grafik bosalana
     * kadar her pencerede yeniden cizim iste; tamamen bostayken arayuz nabizla cizer. */
    static ULONGLONG lastMoveTick = 0;
    if (anyMoved) lastMoveTick = tick;
    if (lastMoveTick && tick - lastMoveTick < (ULONGLONG)(GRAPH_N * WIN_MS) + 1000)
        InterlockedIncrement(&g_uiGen);

    g_wasIdle = !anyMoved;
    g_curAny = 0;
    g_winLostFg = nowBg;
    g_winStart = now;
}

static LRESULT CALLBACK InputWndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) {
        /* kumanda raporlari (DualSense BT: 78 bayt, birden cok rapor bir arada) icin genis tampon */
        static __declspec(align(8)) BYTE buf[4096];
        UINT sz = sizeof(buf);
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, buf, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1) {
            ProcessRaw((RAWINPUT *)buf);
            JitFlush(); /* tekil ileti = tek okuma */
        }
        if (GET_RAWINPUT_CODE_WPARAM(w) == RIM_INPUT)
            return DefWindowProcW(h, m, w, l);
        return 0;
    }
    if (m == WM_INPUT_DEVICE_CHANGE) {
        HANDLE dev = (HANDLE)l;
        if (w == GIDC_ARRIVAL) {
            /* Bloklayici USB/HID sorgusunu InputThread yerine DevInfoThread uzerinde yap */
            if (g_devInfoEvt) {
                InterlockedExchange(&g_refreshDevs, 1);
                SetEvent(g_devInfoEvt);
            }
        } else if (w == GIDC_REMOVAL) {
            EnterCriticalSection(&g_cs);
            for (int i = 0; i < g_ndev; i++)
                if (g_dev[i].h == dev) g_dev[i].removed = 1;
            LONG nhm = g_nhmap;
            for (LONG k = 0; k < nhm; k++)
                if (g_hmap[k].h == dev) {
                    int idx = g_hmap[k].idx;
                    if (idx >= 0 && idx < g_ndev) g_dev[idx].removed = 1;
                }
            LeaveCriticalSection(&g_cs);
        }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

DWORD WINAPI InputThread(LPVOID param) {
    (void)param;
    DisableThreadThrottling();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE hAvrt = BoostInputThreadMmcss();

    WNDCLASSW wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = InputWndProc;
    wc.hInstance = g_inst;
    wc.lpszClassName = L"PRT_InputSink";
    RegisterClassW(&wc);
    HWND hw = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, g_inst, NULL);
    g_inputHwnd = hw;
    QueryPerformanceFrequency(&g_qpf);
    InitCpuKinds();

    /* 64 KB hizali ve onceden sayfalanmis tampon: L2 onbellekte kalir, tek cagrida ~1365 fare paketi alir */
    const UINT BUFSZ = 64 * 1024;
    BYTE *buf = (BYTE *)VirtualAlloc(NULL, BUFSZ, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (buf) memset(buf, 0, BUFSZ);

    QueryPerformanceCounter(&g_winStart);
    g_capTab = g_tab;
    UpdateCapture();
    ULONGLONG lastCapCheck = GetTickCount64();

    for (;;) {
        int spinKb = 0;
        {
            /* pencere one / arkaya gecti mi (hassas klavye modu) */
            ULONGLONG t = GetTickCount64();
            if (t - lastCapCheck >= 100) { lastCapCheck = t; UpdateCapture(); }
        }
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if (g_kbActive && g_lastKbQpc) {
            /* Son klavye olayindan sonraki 45 ms boyunca (avucla basma devam ederken)
             * uykuya yatmadan kuyrugu yokla: uykudan uyanma (150-350 us) gecikmesini
             * sifirlar ve 8000 Hz (125 us) / 4000 Hz (250 us) araliklarini yakalar. */
            if ((now.QuadPart - g_lastKbQpc) * 1000 / g_qpf.QuadPart < 45)
                spinKb = 1;
        }
        int inputWake = 0;
        if (!spinKb) {
            double elMs = (double)(now.QuadPart - g_winStart.QuadPart) * 1000.0 / (double)g_qpf.QuadPart;
            if (elMs >= WIN_MS) {
                Rollover(0);
            } else {
                DWORD waitMs = (DWORD)(WIN_MS - elMs + 0.99);
                if (waitMs < 1) waitMs = 1;
                /* Veri akarken pencere sonu 5 ms hassasiyetle yakalanir. Onceki ve bu pencerede
                 * hic paket yoksa pencere sonuna kadar uyunur (bosta ~200 yerine ~10 uyanma/sn);
                 * yeni giris MWMO_INPUTAVAILABLE ile is parcacigini hemen uyandirir. */
                if (waitMs > 5 && !(g_wasIdle && !g_curAny)) waitMs = 5;
                inputWake = MsgWaitForMultipleObjectsEx(0, NULL, waitMs, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0;
            }
        } else {
            YieldProcessor();
        }

        if (!g_kbActive) {
            /* Fare / Kumanda modu: tum paketleri GetRawInputBuffer ile topluca cek.
             * PeekMessageW icinde WM_INPUT (0x00FF) filtrelenir ki is parcacigi asla
             * yavas tekil GetRawInputData dongusunde hapis kalmasin. Kuyruk basinda
             * GetRawInputBuffer'in alamadigi bir ileti varsa (PeekMessage'in somutlastirdigi
             * tekil WM_INPUT ya da baska bir ham giris iletisi) yalnizca o tek ileti FILTRESIZ
             * alinir ve hemen tekrar toplu okumaya donulur; boylece kuyruk hicbir iletide
             * takilip kalmaz. */
            unsigned long before = g_pktSeq;
            for (;;) {
                if (buf && !g_kbActive) {
                    g_dSrcBuf = 1;
                    for (;;) {
                        UINT sz = BUFSZ;
                        UINT n = GetRawInputBuffer((PRAWINPUT)buf, &sz, sizeof(RAWINPUTHEADER));
                        if (n == 0 || n == (UINT)-1) break;
                        if ((long)n > g_dacc.maxBatch) g_dacc.maxBatch = (long)n;
                        PRAWINPUT ri = (PRAWINPUT)buf;
                        for (UINT i = 0; i < n; i++) {
                            ProcessRaw(ri);
                            ri = NEXTRAWINPUTBLOCK(ri);
                        }
                        JitFlush();
                        Rollover(0);
                    }
                    g_dSrcBuf = 0;
                }
                MSG msg;
                while (PeekMessageW(&msg, NULL, 0, WM_INPUT - 1, PM_REMOVE)) {
                    if (msg.message == WM_QUIT) goto done;
                    DispatchMessageW(&msg);
                }
                while (PeekMessageW(&msg, NULL, WM_INPUT + 1, 0xFFFF, PM_REMOVE)) {
                    if (msg.message == WM_QUIT) goto done;
                    if (HandleThreadMsg(&msg)) continue;
                    DispatchMessageW(&msg);
                }
                if (g_nJitTouched > 0) JitFlush();
                if (g_kbActive) break;
                if ((HIWORD(GetQueueStatus(QS_RAWINPUT)) & QS_RAWINPUT) && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
                    if (msg.message == WM_QUIT) goto done;
                    if (HandleThreadMsg(&msg)) continue;
                    if (msg.message != WM_INPUT) g_strayTotal++;
                    DispatchMessageW(&msg);
                    Rollover(0);
                    continue;
                }
                break;
            }
            if (inputWake && g_pktSeq == before) g_dacc.idleWakes++;
            Rollover(0);
        } else {
            /* Klavye sekmesi acikken GetRawInputBuffer kullanilmaz: GetRawInputBuffer
             * kuyruktaki 2. paketi PeekMessage'daki 1. paketten once cekip ikisini ayni
             * mikrosaniyede birlestirdigi icin 8000 Hz / 4000 Hz araliklarini yutar. */
            MSG msg;
            while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) goto done;
                if (HandleThreadMsg(&msg)) break;
                DispatchMessageW(&msg);
            }
            if (!spinKb) Rollover(0);
        }
    }
done:
    g_capTab = -1;
    UpdateCapture();
    if (hAvrt && g_pAvRevert) g_pAvRevert(hAvrt);
    if (buf) VirtualFree(buf, 0, MEM_RELEASE);
    DestroyWindow(hw);
    return 0;
}
