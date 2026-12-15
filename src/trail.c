/*
 * Polling Rate Test - iz testi / report trail test
 *
 * Fare sekmesinin grafik alaninda "IZ TESTI" gorunumu (T). Giris is parcacigi her
 * fare raporunun ham hareketini (dx, dy) ve gelis zamanini kilitsiz bir halka
 * tampona yazar (TrailPush). Arayuz bunlari toplar ve her raporu imlecin arkasinda
 * bir nokta olarak 2,5 sn boyunca soner sekilde cizer. Noktalar arasindaki bosluk o
 * raporun hareketidir: duzgun bir sensorde iz esit aralikli bir zincirdir; kayip /
 * birlesmis rapor veya sensor sicramasi zincirde belirgin bir bosluk olarak gorunur
 * ve kirmiziyla isaretlenir.
 *
 * Konum: noktalar ekran koordinatinda SABITTIR; cizilmis iz hicbir zaman kaymaz.
 * Her ~10 ms'lik partideki raporlar gercek imlec hareketine oturtulur: partinin ham
 * hareket toplami ile ayni surede imlecin yer degistirmesi karsilastirilip olcek bulunur
 * (Isaretci hassasiyetini artir / ivme acik olsa da calisir), kalan kucuk fark partinin
 * noktalarina dogrusal dagitilir. Boylece iz imlecin ucunda biter, eski noktalar yerinde
 * kalir. Sicrama tespiti olcekten bagimsizdir: ham sensor hareketi (sayim) kullanilir.
 */
#include "app.h"

volatile LONG g_trailOn = 0;

/* ---- uretici -> tuketici halka tamponu (tek yazar: giris is parcacigi) ---- */
#define RING_N 32768 /* 8000 Hz x 2,5 sn = 20000 rapor + pay; 2'nin kuvveti */
typedef struct { LONG dx, dy; LONGLONG qpc; } RingPt;
static RingPt g_ring[RING_N];
static volatile LONG g_ringHead = 0; /* giris is parcacigi yazar */
static volatile LONG g_ringTail = 0; /* arayuz is parcacigi yazar */

void TrailPush(LONG dx, LONG dy) {
    LONG h = g_ringHead;
    if ((LONG)(h - g_ringTail) >= RING_N) return; /* arayuz yetisemedi: en yeni rapor atilir */
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    RingPt *p = &g_ring[h & (RING_N - 1)];
    p->dx = dx;
    p->dy = dy;
    p->qpc = q.QuadPart;
    MemoryBarrier();
    g_ringHead = h + 1;
}

/* ---- tuketici tarafi: birikmis konumlar ---- */
#define PTS_N RING_N
#define STROKE_GAP_US 20000.0 /* bundan uzun duraklama = yeni hareket (cizgi kopar, iz imlece oturur) */
#define JUMP_RATIO 2.5        /* adim, onceki adimlarin ortalamasinin bu katindan buyukse */
#define JUMP_MIN 4.0          /* ve ortalamadan en az bu kadar sayim fazlaysa: sicrama */
#define JUMP_WARMUP 8         /* hareketin ilk bu kadar raporunda sicrama aranmaz */

typedef struct {
    double x, y;       /* ekran koordinati (piksel) */
    LONGLONG qpc;
    float step;        /* bu raporun ham hareketi (sayim) */
    unsigned char newStroke, jump;
} TrailPt;

static TrailPt g_pts[PTS_N];
static int g_ptHead = 0, g_ptLen = 0;
static double g_cx = 0, g_cy = 0;
static double g_ema = 0;
static int g_strokeN = 0;
static LONGLONG g_lastQpc = 0;
static LARGE_INTEGER g_qpfT;
static double g_scale = 1.0;      /* son bilinen sayim -> piksel olcegi */
static POINT g_prevCur;           /* bir onceki toplamadaki imlec konumu */
static int g_havePrevCur = 0;
static int g_wasPaused = 0;
static LONGLONG g_freezeQpc = 0;
static LONG g_trailEpoch = -1;

static HDC g_tDC = NULL;
static HBITMAP g_tBmp = NULL, g_tOld = NULL;
static DWORD *g_tBits = NULL;
static int g_tW = 0, g_tH = 0;

static void ClearPoints(void) {
    g_ptHead = g_ptLen = 0;
    g_cx = g_cy = 0;
    g_ema = 0;
    g_havePrevCur = 0;
    g_strokeN = 0;
    g_lastQpc = 0;
}

static __inline TrailPt *PtAt(int k) { /* k: 0 = en eski */
    return &g_pts[(g_ptHead - g_ptLen + k + PTS_N * 2) % PTS_N];
}

/* Halka tampondaki yeni raporlari noktalara cevirir. keep = 0: atar (donmus iz). */
static void DrainRing(int keep) {
    POINT cur;
    GetCursorPos(&cur); /* once imlec: tampondaki raporlarin hepsi bu konuma zaten yansimistir */
    LONG h = g_ringHead;
    MemoryBarrier();
    LONG t = g_ringTail;
    if (!keep) { g_ringTail = h; g_prevCur = cur; g_havePrevCur = 1; return; }
    int n = (int)(h - t);
    if (n > PTS_N) { t = h - PTS_N; n = PTS_N; }
    if (n <= 0) { g_prevCur = cur; g_havePrevCur = 1; g_ringTail = h; return; }

    /* 1. gecis: ham hareket, hareket baslangici, sicrama */
    int first = g_ptHead, strokeAt = -1;
    double rx = 0, ry = 0; /* partinin ham hareket toplami */
    for (int j = 0; j < n; j++) {
        const RingPt *r = &g_ring[(t + j) & (RING_N - 1)];
        double gapUs = g_lastQpc ? (double)(r->qpc - g_lastQpc) * 1e6 / (double)g_qpfT.QuadPart : 1e9;
        TrailPt *p = &g_pts[(first + j) % PTS_N];
        double step = sqrt((double)r->dx * r->dx + (double)r->dy * r->dy);
        p->newStroke = gapUs > STROKE_GAP_US;
        if (p->newStroke) { g_strokeN = 0; g_ema = step; strokeAt = j; }
        p->jump = 0;
        if (g_strokeN >= JUMP_WARMUP && step > g_ema * JUMP_RATIO && step - g_ema >= JUMP_MIN) p->jump = 1;
        g_ema = g_ema * 0.9 + step * 0.1;
        g_strokeN++;
        p->x = rx += r->dx; /* gecici: partinin basindan birikmis ham hareket */
        p->y = ry += r->dy;
        p->qpc = r->qpc;
        p->step = (float)step;
        g_lastQpc = r->qpc;
    }
    g_ringTail = t + n;
    g_ptHead = (first + n) % PTS_N;
    g_ptLen = g_ptLen + n > PTS_N ? PTS_N : g_ptLen + n;

    /* olcek: imlecin bu partideki yer degistirmesi / ham hareket (en kucuk kareler) */
    double r2 = rx * rx + ry * ry;
    if (g_havePrevCur && r2 >= 9.0) {
        double cdx = cur.x - g_prevCur.x, cdy = cur.y - g_prevCur.y;
        if (cdx != 0 || cdy != 0) { /* imlec ekran kenarinda takiliysa olcek degismez */
            double sc = (cdx * rx + cdy * ry) / r2;
            if (sc > 0.02 && sc < 50.0) g_scale = sc;
        }
    }
    g_prevCur = cur;
    g_havePrevCur = 1;

    /* 2. gecis: ekran konumu */
    if (strokeAt >= 0) {
        /* yeni hareket bu partide basladi: o hareketin son noktasi imlecin ucuna oturur,
         * oncekiler ham hareketle geriye dogru yerlesir. Daha onceki noktalar (onceki
         * hareketin kuyrugu) eski konumdan devam eder. */
        for (int j = 0; j < strokeAt; j++) {
            TrailPt *p = &g_pts[(first + j) % PTS_N];
            double ax = p->x, ay = p->y;
            p->x = g_cx + ax * g_scale;
            p->y = g_cy + ay * g_scale;
        }
        for (int j = strokeAt; j < n; j++) {
            TrailPt *p = &g_pts[(first + j) % PTS_N];
            p->x = cur.x - (rx - p->x) * g_scale;
            p->y = cur.y - (ry - p->y) * g_scale;
        }
    } else {
        /* hareket suruyor: onceki noktadan devam; partinin sonundaki kucuk fark
         * (imlec - hesaplanan uc) noktalara dogrusal dagitilir. */
        double ex = cur.x - (g_cx + rx * g_scale), ey = cur.y - (g_cy + ry * g_scale);
        if (fabs(ex) > 200 || fabs(ey) > 200) ex = ey = 0; /* imlec baska bir nedenle zipladi */
        for (int j = 0; j < n; j++) {
            TrailPt *p = &g_pts[(first + j) % PTS_N];
            double f = (double)(j + 1) / n;
            p->x = g_cx + p->x * g_scale + ex * f;
            p->y = g_cy + p->y * g_scale + ey * f;
        }
    }
    const TrailPt *last = &g_pts[(first + n - 1) % PTS_N];
    g_cx = last->x;
    g_cy = last->y;
}

void TrailSetOn(int on) {
    if (on && !g_trailOn) {
        if (!g_qpfT.QuadPart) QueryPerformanceFrequency(&g_qpfT);
        g_ringTail = g_ringHead; /* acilmadan onceki kalintilar atilir */
        ClearPoints();
        g_wasPaused = 0;
        g_trailEpoch = g_statsEpoch;
    }
    InterlockedExchange(&g_trailOn, on ? 1 : 0);
    if (!on && g_tDC) {
        SelectObject(g_tDC, g_tOld);
        DeleteObject(g_tBmp);
        DeleteDC(g_tDC);
        g_tDC = NULL;
        g_tBmp = NULL;
        g_tBits = NULL;
        g_tW = g_tH = 0;
    }
}

/* ---- piksel cizimi (32 bpp DIB, 0x00RRGGBB) ---- */
static int g_cr, g_cb; /* kirpma: 0..g_cr, 0..g_cb */

static __inline void Px(int x, int y, DWORD c) {
    if ((unsigned)x >= (unsigned)g_cr || (unsigned)y >= (unsigned)g_cb) return;
    DWORD *d = &g_tBits[y * g_tW + x];
    /* kanal basina en parlak kalir: yeni noktalar eski sonuk izin ustune biner */
    DWORD o = *d;
    DWORD r = ((o >> 16) & 255) > ((c >> 16) & 255) ? (o & 0xFF0000) : (c & 0xFF0000);
    DWORD g = ((o >> 8) & 255) > ((c >> 8) & 255) ? (o & 0xFF00) : (c & 0xFF00);
    DWORD b = (o & 255) > (c & 255) ? (o & 255) : (c & 255);
    *d = r | g | b;
}

static void Line(int x0, int y0, int x1, int y1, DWORD c) {
    /* tamamen tuval disindaki cizgileri atla */
    if ((x0 < 0 && x1 < 0) || (y0 < 0 && y1 < 0) || (x0 >= g_cr && x1 >= g_cr) || (y0 >= g_cb && y1 >= g_cb)) return;
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (int guard = 0; guard < 20000; guard++) {
        Px(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void Ring(int cx, int cy, int r, DWORD c) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        Px(cx + x, cy + y, c); Px(cx + y, cy + x, c); Px(cx - y, cy + x, c); Px(cx - x, cy + y, c);
        Px(cx - x, cy - y, c); Px(cx - y, cy - x, c); Px(cx + y, cy - x, c); Px(cx + x, cy - y, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

static __inline DWORD Scale(COLORREF c, double f) {
    int r = (int)(GetRValue(c) * f), g = (int)(GetGValue(c) * f), b = (int)(GetBValue(c) * f);
    return ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
}

static int EnsureDib(HDC ref, int w, int h) {
    if (g_tDC && w == g_tW && h == g_tH) return 1;
    if (g_tDC) {
        SelectObject(g_tDC, g_tOld);
        DeleteObject(g_tBmp);
        DeleteDC(g_tDC);
        g_tDC = NULL;
    }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    g_tBmp = CreateDIBSection(ref, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!g_tBmp || !bits) { if (g_tBmp) DeleteObject(g_tBmp); g_tBmp = NULL; return 0; }
    g_tDC = CreateCompatibleDC(ref);
    g_tOld = (HBITMAP)SelectObject(g_tDC, g_tBmp);
    g_tBits = (DWORD *)bits;
    g_tW = w;
    g_tH = h;
    return 1;
}

static void HudText(int x, int y, int w, int h, HFONT f, COLORREF c, const WCHAR *s, UINT fmt) {
    RECT r = {x, y, x + w, y + h};
    SelectObject(g_tDC, f);
    SetTextColor(g_tDC, c);
    DrawTextW(g_tDC, s, -1, &r, fmt | DT_NOPREFIX | DT_SINGLELINE | DT_END_ELLIPSIS);
}

/* Tuval (x, y, w, h) icine izi ve ozet satirlarini cizer. Arayuz is parcacigi. */
void TrailRender(HDC dc, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (!g_trailOn) TrailSetOn(1);

    if (g_statsEpoch != g_trailEpoch) { /* SIFIRLA (R) izi de temizler */
        g_trailEpoch = g_statsEpoch;
        ClearPoints();
    }
    int paused = g_paused != 0;
    LARGE_INTEGER nowQ;
    QueryPerformanceCounter(&nowQ);
    if (paused) {
        if (!g_wasPaused) { DrainRing(1); g_freezeQpc = nowQ.QuadPart; }
        DrainRing(0); /* donmus iz: yeni raporlar atilir */
        nowQ.QuadPart = g_freezeQpc;
    } else {
        if (g_wasPaused) ClearPoints(); /* duraklama sirasindaki hareket izlenmedi: temiz basla */
        DrainRing(1);
    }
    g_wasPaused = paused;

    if (!EnsureDib(dc, w, h)) return;
    memset(g_tBits, 0, (size_t)w * h * 4);
    g_cr = w;
    g_cb = h;

    /* ekran -> tuval koordinati */
    POINT org = {0, 0};
    ClientToScreen(g_hwnd, &org);
    const double ox = -org.x - x, oy = -org.y - y;
    const LONGLONG life = g_qpfT.QuadPart * (LONGLONG)TRAIL_MS / 1000;
    const int dot = S(1.5) < 1 ? 1 : S(1.5);
    const int ringR = S(7);
    const COLORREF cDot = C_TEXT, cLine = RGB(90, 88, 82), cJump = RGB(255, 70, 60);

    /* en eski canli noktayi bul */
    int start = g_ptLen;
    for (int k = 0; k < g_ptLen; k++)
        if (nowQ.QuadPart - PtAt(k)->qpc < life) { start = k; break; }

    int reports = 0, jumps = 0;
    double maxStep = 0;
    int prevX = 0, prevY = 0, havePrev = 0;
    LONGLONG firstQ = 0, lastQ = 0;
    for (int k = start; k < g_ptLen; k++) {
        const TrailPt *p = PtAt(k);
        double age = (double)(nowQ.QuadPart - p->qpc) / (double)life;
        if (age < 0) age = 0;
        double f = 0.18 + 0.82 * (1.0 - age); /* en eski noktalar da secilebilir kalsin */
        int px = (int)floor(p->x + ox + 0.5), py = (int)floor(p->y + oy + 0.5);
        int samePx = havePrev && !p->newStroke && !p->jump && px == prevX && py == prevY;
        if (!samePx) {
            if (havePrev && !p->newStroke) Line(prevX, prevY, px, py, p->jump ? Scale(cJump, f) : Scale(cLine, f));
            for (int dy = 0; dy < dot; dy++)
                for (int dx = 0; dx < dot; dx++) Px(px + dx, py + dy, p->jump ? Scale(cJump, f) : Scale(cDot, f));
            if (p->jump) Ring(px, py, ringR, Scale(cJump, f));
        }
        if (p->jump) jumps++;
        if (p->step > maxStep) maxStep = p->step;
        if (!firstQ) firstQ = p->qpc;
        lastQ = p->qpc;
        reports++;
        prevX = px;
        prevY = py;
        havePrev = 1;
    }

    /* ---- ozet satirlari (tuvalin ustunde) ---- */
    SetBkMode(g_tDC, TRANSPARENT);
    WCHAR b[512], hz[32], step[32], nRep[32];
    const int pad = S(12), lh = S(20);
    if (reports == 0) {
        HudText(0, 0, w, h, fMid, C_FAINT, paused ? Tr(STR_TRAIL_FROZEN) : Tr(STR_TRAIL_HINT), DT_CENTER | DT_VCENTER);
    } else {
        swprintf_s(nRep, 32, L"%d", reports);
        if (reports > 1 && lastQ > firstQ)
            swprintf_s(hz, 32, L"%.0f", (reports - 1) * (double)g_qpfT.QuadPart / (double)(lastQ - firstQ));
        else wcscpy_s(hz, 32, L"—");
        swprintf_s(step, 32, L"%.0f", maxStep);
        swprintf_s(b, 512, Tr(STR_TRAIL_STATS_FMT), nRep, hz, step, jumps);
        HudText(pad, pad, w - pad * 2, lh, fTableB, jumps ? RGB(255, 110, 100) : C_TEXT, b, DT_LEFT);
        if (paused) HudText(pad, pad, w - pad * 2, lh, fTableB, C_TEXT, Tr(STR_TRAIL_FROZEN), DT_RIGHT);
    }
    wcscpy_s(b, 512, Tr(STR_TRAIL_KEYS));
    HudText(pad, h - pad - lh, w - pad * 2, lh, fSmall, C_FAINT, b, DT_LEFT | DT_VCENTER);

    BitBlt(dc, x, y, w, h, g_tDC, 0, 0, SRCCOPY);
}
