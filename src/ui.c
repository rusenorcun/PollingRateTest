/*
 * Polling Rate Test - cizim / rendering
 */
#include "app.h"

/* ======================================================================
 *  Cizim yardimcilari
 * ====================================================================== */
static HFONT MkFont(int px, int weight, const WCHAR *face) {
    return CreateFontW(-S(px), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void MakeFonts(void) {
    HFONT *all[] = {&fTitle, &fName, &fSmall, &fLabel, &fBig, &fMid, &fTable, &fTableB, &fVerdict};
    for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); i++)
        if (*all[i]) { DeleteObject(*all[i]); *all[i] = NULL; }
    fTitle = MkFont(12, FW_SEMIBOLD, L"Segoe UI");
    fName = MkFont(26, FW_SEMIBOLD, L"Segoe UI");
    fSmall = MkFont(13, FW_NORMAL, L"Segoe UI");
    fLabel = MkFont(11, FW_SEMIBOLD, L"Segoe UI");
    fBig = MkFont(38, FW_LIGHT, L"Segoe UI Light");
    fMid = MkFont(15, FW_NORMAL, L"Segoe UI");
    fTable = MkFont(13, FW_NORMAL, L"Segoe UI");
    fTableB = MkFont(13, FW_SEMIBOLD, L"Segoe UI");
    fVerdict = MkFont(15, FW_SEMIBOLD, L"Segoe UI");
}

static void Fill(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = {x, y, x + w, y + h};
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}

static void Frame(HDC dc, int x, int y, int w, int h, COLORREF c) {
    Fill(dc, x, y, w, 1, c);
    Fill(dc, x, y + h - 1, w, 1, c);
    Fill(dc, x, y, 1, h, c);
    Fill(dc, x + w - 1, y, 1, h, c);
}

static void Txt(HDC dc, HFONT f, COLORREF c, int x, int y, int w, int h, const WCHAR *s, UINT fmt, int extra) {
    SelectObject(dc, f);
    SetTextColor(dc, c);
    SetTextCharacterExtra(dc, extra);
    RECT r = {x, y, x + w, y + h};
    DrawTextW(dc, s, -1, &r, fmt | DT_NOPREFIX);
    SetTextCharacterExtra(dc, 0);
}

static void FmtInt(WCHAR *out, int n, long long v) {
    /* 12345678 -> 12.345.678 */
    WCHAR tmp[32];
    swprintf_s(tmp, 32, L"%lld", v < 0 ? -v : v);
    int len = (int)wcslen(tmp), o = 0;
    if (v < 0 && o < n - 1) out[o++] = L'-';
    for (int i = 0; i < len && o < n - 1; i++) {
        out[o++] = tmp[i];
        int rem = len - i - 1;
        if (rem > 0 && rem % 3 == 0 && o < n - 1) out[o++] = Tr(STR_THOUSANDS_SEP)[0];
    }
    out[o] = 0;
}

static const WCHAR *UsbSpeedName(int s) {
    static const WCHAR *n[] = {L"USB", L"Low-Speed", L"Full-Speed", L"High-Speed", L"SuperSpeed"};
    return (s >= 0 && s <= 4) ? n[s] : n[0];
}

/* Ondalik ayiriciyi arayuz diline cevirir: Turkce "0,25", Ingilizce "0.25". */
static void DecSep(WCHAR *s) {
    WCHAR c = Tr(STR_DECIMAL_SEP)[0];
    if (c == L'.') return;
    for (; *s; s++)
        if (*s == L'.') *s = c;
}

static void Button(HDC dc, RECT *rc, int x, int y, const WCHAR *label, int active) {
    SelectObject(dc, fLabel);
    SetTextCharacterExtra(dc, S(1));
    SIZE sz;
    GetTextExtentPoint32W(dc, label, (int)wcslen(label), &sz);
    SetTextCharacterExtra(dc, 0);
    int w = sz.cx + S(28), h = S(30);
    x -= w;
    rc->left = x; rc->top = y; rc->right = x + w; rc->bottom = y + h;
    if (active) {
        Fill(dc, x, y, w, h, C_TEXT);
        Txt(dc, fLabel, C_BG, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    } else {
        Frame(dc, x, y, w, h, C_LINE);
        Txt(dc, fLabel, C_TEXT, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    }
}

static void DisplayName(const Dev *d, WCHAR *out, int n) {
    if (ContainsI(d->name, d->mfg) || ContainsI(d->mfg, Tr(STR_D_UNKNOWN_MFG)) || ContainsI(d->mfg, L"(OEM)") || d->h == NULL ||
        (d->type == RIM_PAD && ContainsI(d->name, Tr(STR_D_UNKNOWN_PAD))))
        wcsncpy_s(out, n, d->name, _TRUNCATE);
    else {
        /* "Razer Inc." icin ilk kelime yeterli olabilir; tumunu kullan */
        swprintf_s(out, n, L"%s %s", d->mfg, d->name);
    }
}



static void DrawKbHistogram(HDC dc, const Dev *d, const float *iv, const KbStats *ks, int x0, int axisW, int px, int gy, int pw, int ph) {
    enum { NB = 80 };
    const double binUs = KB_HIST_US / NB;
    int bins[NB];
    memset(bins, 0, sizeof bins);
    int maxc = 0;
    if (d && iv)
        for (int i = 0; i < d->ivLen && i < KB_IV; i++) {
            double v = iv[i];
            if (v < 0 || v >= KB_HIST_US) continue;
            int b = (int)(v / binUs);
            if (b >= 0 && b < NB && ++bins[b] > maxc) maxc = bins[b];
        }
    WCHAR t[64];
    /* x ekseni: her 0,25 ms */
    for (int q = 0; q <= 8; q++) {
        int xx = px + (int)((double)q / 8 * (pw - 1));
        Fill(dc, xx, gy, 1, ph, C_GRID);
        swprintf_s(t, 64, q == 0 ? L"0" : L"%.2f ms", q * 0.25);
        DecSep(t);
        /* son etiket grafigin sag kenarina hizalanir, cerceveden tasmaz */
        if (q == 8) Txt(dc, fSmall, C_FAINT, xx - S(80), gy + ph + S(4), S(80), S(18), t, DT_RIGHT | DT_SINGLELINE, 0);
        else Txt(dc, fSmall, C_FAINT, xx - S(40), gy + ph + S(4), S(80), S(18), t, DT_CENTER | DT_SINGLELINE, 0);
    }
    /* y ekseni */
    int ymax = maxc < 4 ? 4 : maxc + maxc / 8 + 1;
    for (int q = 1; q <= 2; q++) {
        int v = ymax * q / 2;
        int yy = gy + ph - (int)((double)v / ymax * ph);
        Fill(dc, px, yy, pw, 1, C_GRID);
        swprintf_s(t, 64, L"%d", v);
        Txt(dc, fSmall, C_FAINT, x0, yy - S(9), axisW - S(8), S(18), t, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    }
    Txt(dc, fSmall, C_FAINT, x0, gy + ph - S(9), axisW - S(8), S(18), L"0", DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    /* polling araligi kilavuzlari */
    static const struct { double us; const WCHAR *lbl; } g[] = {
        {125, L"8000 Hz"}, {250, L"4000 Hz"}, {500, L"2000 Hz"}, {1000, L"1000 Hz"}};
    /* Etiketler dar pencerede ust uste binmesin: bir oncekinin bittigi yere
     * yetismeyen etiket ikinci satira iner. */
    int lastEnd[2] = {-1000000, -1000000};
    SelectObject(dc, fSmall);
    for (int i = 0; i < 4; i++) {
        int xx = px + (int)(g[i].us / KB_HIST_US * (pw - 1));
        if (xx >= px + pw) xx = px + pw - 1;
        for (int yy = gy; yy < gy + ph; yy += S(8)) Fill(dc, xx, yy, 1, S(4), C_FAINT);
        SIZE sz;
        GetTextExtentPoint32W(dc, g[i].lbl, (int)wcslen(g[i].lbl), &sz);
        int lx = xx + S(4);
        int row = (lx < lastEnd[0] + S(6)) ? 1 : 0;
        lastEnd[row] = lx + sz.cx;
        Txt(dc, fSmall, C_DIM, lx, gy + S(4) + row * S(18), S(80), S(18), g[i].lbl, DT_LEFT | DT_SINGLELINE | DT_NOCLIP, 0);
    }
    if (maxc == 0) {
        Txt(dc, fMid, C_FAINT, px, gy, pw, ph, Tr(STR_G_WAIT_KB),
            DT_CENTER | DT_VCENTER | DT_SINGLELINE, 0);
        return;
    }
    double bw = (double)(pw - 1) / NB;
    for (int b = 0; b < NB; b++) {
        if (!bins[b]) continue;
        int bh = (int)((double)bins[b] / ymax * (ph - 2));
        if (bh < 1) bh = 1;
        int bx = px + (int)(b * bw) + 1;
        int bwi = (int)bw - 1;
        if (bwi < 1) bwi = 1;
        Fill(dc, bx, gy + ph - 1 - bh, bwi, bh, C_TEXT);
    }
    if (ks->mode) {
        int xx = px + (int)(ks->interval / KB_HIST_US * (pw - 1));
        if (xx < px + pw) {
            Fill(dc, xx, gy, S(2), ph, C_DIM);
            swprintf_s(t, 64, Tr(STR_G_SHORTEST_FMT), ks->interval);
            /* kilavuz etiketlerinin iki satirinin altinda; sag kenara yakinsa cizginin soluna */
            if (xx + S(146) > px + pw)
                Txt(dc, fSmall, C_TEXT, xx - S(146), gy + S(44), S(140), S(18), t, DT_RIGHT | DT_SINGLELINE | DT_NOCLIP, 0);
            else
                Txt(dc, fSmall, C_TEXT, xx + S(6), gy + S(44), S(140), S(18), t, DT_LEFT | DT_SINGLELINE | DT_NOCLIP, 0);
        }
    }
}

static int TabButton(HDC dc, RECT *rc, int x, int y, const WCHAR *label, int active) {
    SelectObject(dc, fLabel);
    SetTextCharacterExtra(dc, S(1));
    SIZE sz;
    GetTextExtentPoint32W(dc, label, (int)wcslen(label), &sz);
    SetTextCharacterExtra(dc, 0);
    int w = sz.cx + S(32), h = S(30);
    SetRect(rc, x, y, x + w, y + h);
    if (active) {
        Fill(dc, x, y, w, h, C_TEXT);
        Txt(dc, fLabel, C_BG, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    } else {
        Frame(dc, x, y, w, h, C_LINE);
        Txt(dc, fLabel, C_DIM, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    }
    return x + w;
}

/* Cihaz bu sekmede listelenir mi? Her sekmede yalnizca o turdeki gercek cihazlar:
 *  - Fareler makro icin klavye, klavyeler de fare arayuzu acar: asil islevi (USB boot
 *    arayuzu, devinfo.c) BASKA olan cihazin ikincil arayuzu gizlenir.
 *  - Yazilimsal (sanal) cihazlar gizlenir: Logitech G HUB sanal klavyesi, ekran
 *    paylasim / uzak masaustu suruculerinin fare-klavyeleri.
 *  - Ayni fiziksel cihazin ayni turdeki ikinci arayuzu (orn. farenin MI_01&Col02
 *    fare koleksiyonu) gizlenir; liste her fare icin bir satir gosterir.
 *  - Cikarilmis ve hic veri gondermemis cihazlar gizlenir.
 * Gizlenen bir arayuz bu sekmede gercekten veri gonderirse yine gorunur, boylece
 * olculen hicbir giris saklanmaz. Asil islevi bilinmeyen gercek cihazlar gorunur. */
static int ShowOnTab(int i, int wantType) {
    const Dev *d = &g_snap[i];
    if (d->type != wantType) return 0;
    if ((wantType == RIM_TYPEKEYBOARD ? d->kbEvents : d->total) > 0) return 1;
    if (d->removed || d->isVirtual || !d->h) return 0;
    if (wantType == RIM_TYPEKEYBOARD && d->primary == DEVFN_MOUSE) return 0;
    if (wantType == RIM_TYPEMOUSE && d->primary == DEVFN_KEYBOARD) return 0;
    if (d->group)
        for (int j = 0; j < g_nsnap; j++) {
            const Dev *e = &g_snap[j];
            if (j != i && e->type == d->type && e->group == d->group && !e->removed && e->iface < d->iface)
                return 0;
        }
    return 1;
}

/* ======================================================================
 *  Klavye anlik goruntu / istatistik onbellegi
 *  Klavye araliklari yalnizca tus olaylarinda degisir; her karede 32 KB kopya ve
 *  8192 elemanli siralama yerine veri degismediyse onceki sonuc kullanilir.
 * ====================================================================== */
typedef struct { int valid, ivHead, ivLen; long long events; LONG epoch; } KbKey;
static KbKey g_snapKbKey[MAXDEV];               /* g_snapKb[i] hangi veriden kopyalandi */
static struct { KbKey key; int usbMaxHz; KbStats ks; } g_kbStatCache[MAXDEV];

static KbKey MakeKbKey(const Dev *d, LONG epoch) {
    KbKey k;
    k.valid = 1;
    k.ivHead = d->ivHead;
    k.ivLen = d->ivLen;
    k.events = d->kbEvents;
    k.epoch = epoch;
    return k;
}

static int SameKbKey(const KbKey *a, const KbKey *b) {
    return a->valid && b->valid && a->ivHead == b->ivHead && a->ivLen == b->ivLen && a->events == b->events &&
           a->epoch == b->epoch;
}

/* g_cs altinda cagrilir: klavye araliklarini yalnizca degistiyse anlik goruntuye kopyalar. */
static void SnapshotKb(int i, LONG epoch) {
    KbKey k = MakeKbKey(&g_dev[i], epoch);
    if (SameKbKey(&k, &g_snapKbKey[i])) return;
    int nIv = g_dev[i].ivLen < KB_IV ? g_dev[i].ivLen : KB_IV;
    if (nIv > 0) memcpy(g_snapKb[i].iv, g_kbBuf[i].iv, sizeof(float) * nIv);
    g_snapKbKey[i] = k;
}

/* ---- fare / kumanda okuma araligi (jitter) anlik goruntusu ve onbellegi ---- */
typedef struct { int valid; unsigned long seq; int len; LONG epoch; } JitKey;
static JitKey g_snapJitKey[MAXDEV];
static struct { JitKey key; JitStats js; } g_jitStatCache[MAXDEV];

static int SameJitKey(const JitKey *a, const JitKey *b) {
    return a->valid && b->valid && a->seq == b->seq && a->len == b->len && a->epoch == b->epoch;
}

/* g_cs altinda cagrilir */
static void SnapshotJit(int i, LONG epoch) {
    JitKey k;
    k.valid = 1;
    k.seq = g_dev[i].jitSeq;
    k.len = g_dev[i].jitLen;
    k.epoch = epoch;
    if (SameJitKey(&k, &g_snapJitKey[i])) return;
    int n = k.len < JIT_N ? k.len : JIT_N;
    if (n > 0) memcpy(g_snapJit[i].iv, g_jitBuf[i].iv, sizeof(float) * n);
    g_snapJitKey[i] = k;
}

static void GetJitStats(int i, JitStats *out) {
    if (SameJitKey(&g_jitStatCache[i].key, &g_snapJitKey[i])) { *out = g_jitStatCache[i].js; return; }
    int n = g_snapJitKey[i].valid ? g_snapJitKey[i].len : 0;
    ComputeJitter(g_snapJit[i].iv, n, out);
    g_jitStatCache[i].key = g_snapJitKey[i];
    g_jitStatCache[i].js = *out;
}

static void FmtUs(WCHAR *out, int n, double us) {
    if (us >= 1000.0) swprintf_s(out, n, L"%.2f ms", us / 1000.0);
    else swprintf_s(out, n, L"%.0f µs", us);
    DecSep(out);
}

/* Okuma araligi histogrami: x = us, kilavuz = tespit edilen modun rapor araligi. */
static void DrawJitHistogram(HDC dc, int sel, const Stats *st, const MissStats *ms, int x0, int axisW, int px, int gy,
                             int pw, int ph) {
    JitStats js;
    memset(&js, 0, sizeof js);
    if (sel >= 0) GetJitStats(sel, &js);
    double P = st->nominal ? 1e6 / st->nominal : (js.p50 > 0 ? js.p50 : 1000.0);
    double range = 4.0 * P;
    if (range > JIT_GAP_US) range = JIT_GAP_US;
    if (range < 200.0) range = 200.0;

    enum { NB = 80 };
    int bins[NB];
    memset(bins, 0, sizeof bins);
    int maxc = 0, over = 0;
    const float *iv = sel >= 0 ? g_snapJit[sel].iv : NULL;
    int n = js.n;
    for (int i = 0; iv && i < n; i++) {
        double v = iv[i];
        if (v < 0) continue;
        if (v >= range) { over++; continue; }
        int b = (int)(v / range * NB);
        if (b >= 0 && b < NB && ++bins[b] > maxc) maxc = bins[b];
    }
    WCHAR t[160], a[32], c[32], d2[32], e[32];
    for (int q = 0; q <= 4; q++) {
        int xx = px + (int)((double)q / 4 * (pw - 1));
        Fill(dc, xx, gy, 1, ph, C_GRID);
        if (q == 0) wcscpy_s(t, 160, L"0"); else FmtUs(t, 160, range * q / 4);
        if (q == 4) Txt(dc, fSmall, C_FAINT, xx - S(80), gy + ph + S(4), S(80), S(18), t, DT_RIGHT | DT_SINGLELINE, 0);
        else Txt(dc, fSmall, C_FAINT, xx - S(40), gy + ph + S(4), S(80), S(18), t, DT_CENTER | DT_SINGLELINE, 0);
    }
    int ymax = maxc < 4 ? 4 : maxc + maxc / 8 + 1;
    for (int q = 1; q <= 2; q++) {
        int v = ymax * q / 2;
        int yy = gy + ph - (int)((double)v / ymax * ph);
        Fill(dc, px, yy, pw, 1, C_GRID);
        swprintf_s(t, 160, L"%d", v);
        Txt(dc, fSmall, C_FAINT, x0, yy - S(9), axisW - S(8), S(18), t, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    }
    Txt(dc, fSmall, C_FAINT, x0, gy + ph - S(9), axisW - S(8), S(18), L"0", DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    if (maxc == 0) {
        Txt(dc, fMid, C_FAINT, px, gy, pw, ph, Tr(STR_G_WAIT_JIT), DT_CENTER | DT_VCENTER | DT_SINGLELINE, 0);
        return;
    }
    double bw = (double)(pw - 1) / NB;
    for (int b = 0; b < NB; b++) {
        if (!bins[b]) continue;
        int bh = (int)((double)bins[b] / ymax * (ph - 2));
        if (bh < 1) bh = 1;
        int bx = px + (int)(b * bw) + 1;
        int bwi = (int)bw - 1;
        if (bwi < 1) bwi = 1;
        Fill(dc, bx, gy + ph - 1 - bh, bwi, bh, C_TEXT);
    }
    /* beklenen rapor araligi kilavuzu */
    if (st->nominal) {
        int xx = px + (int)(P / range * (pw - 1));
        for (int yy = gy; yy < gy + ph; yy += S(8)) Fill(dc, xx, yy, 1, S(4), C_DIM);
        FmtUs(a, 32, P);
        swprintf_s(t, 160, L"%d Hz = %s", st->nominal, a);
        Txt(dc, fSmall, C_DIM, xx + S(6), gy + S(4), S(200), S(18), t, DT_LEFT | DT_SINGLELINE | DT_NOCLIP, 0);
    }
    /* sag ust: yuzdelikler ve eksik rapor tahmini */
    FmtUs(a, 32, js.p50);
    FmtUs(c, 32, js.p95);
    FmtUs(d2, 32, js.p99);
    FmtUs(e, 32, js.sd);
    swprintf_s(t, 160, Tr(STR_G_JIT_STATS_FMT), a, c, d2, e, js.n);
    Txt(dc, fSmall, C_TEXT, px, gy + S(4), pw - S(10), S(18), t, DT_RIGHT | DT_SINGLELINE, 0);
    if (ms->valid) {
        WCHAR pc[32];
        swprintf_s(pc, 32, L"%.2f", ms->pct);
        DecSep(pc);
        swprintf_s(t, 160, Tr(STR_G_JIT_MISSED_FMT), ms->missed, pc);
    } else {
        wcscpy_s(t, 160, Tr(STR_G_JIT_MISSED_NA));
    }
    Txt(dc, fSmall, C_TEXT, px, gy + S(22), pw - S(10), S(18), t, DT_RIGHT | DT_SINGLELINE, 0);
    if (over > 0) {
        swprintf_s(t, 160, Tr(STR_G_JIT_OVER_FMT), over);
        Txt(dc, fSmall, C_DIM, px, gy + S(40), pw - S(10), S(18), t, DT_RIGHT | DT_SINGLELINE, 0);
    }
}

/* Kucuk eylem dugmesi (sag hizali, x = sag kenar) */
static void SmallButton(HDC dc, RECT *rc, int x, int y, const WCHAR *label, int active) {
    SelectObject(dc, fLabel);
    SetTextCharacterExtra(dc, S(1));
    SIZE sz;
    GetTextExtentPoint32W(dc, label, (int)wcslen(label), &sz);
    SetTextCharacterExtra(dc, 0);
    int w = sz.cx + S(20), h = S(24);
    x -= w;
    SetRect(rc, x, y, x + w, y + h);
    if (active) {
        Fill(dc, x, y, w, h, C_TEXT);
        Txt(dc, fLabel, C_BG, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    } else {
        Frame(dc, x, y, w, h, C_LINE);
        Txt(dc, fLabel, C_DIM, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE, S(1));
    }
}

/* ======================================================================
 *  Ayarlar sayfasi: uzun sureli kayit ve ekran paneli
 * ====================================================================== */
static void AddCtl(const RECT *rc, int id) {
    if (id == CTL_NONE || g_nctl >= MAXCTL) return;
    g_ctl[g_nctl].rc = *rc;
    g_ctl[g_nctl].id = id;
    g_nctl++;
}

static int TabButton(HDC dc, RECT *rc, int x, int y, const WCHAR *label, int active);

static int CtlBtn(HDC dc, int x, int y, const WCHAR *label, int active, int id) {
    RECT rc;
    int r = TabButton(dc, &rc, x, y, label, active);
    AddCtl(&rc, id);
    return r;
}

static void Section(HDC dc, int x0, int y, int cw, const WCHAR *title) {
    Txt(dc, fLabel, C_DIM, x0, y, cw, S(16), title, DT_LEFT | DT_SINGLELINE, S(1));
    Fill(dc, x0, y + S(22), cw, 1, C_LINE);
}

static void RowLabel(HDC dc, int x0, int y, const WCHAR *label) {
    Txt(dc, fSmall, C_DIM, x0, y, S(120), S(30), label, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
}

static void DrawSettingsPage(HDC dc, int x0, int y, int cw, int W, int H) {
    WCHAR t[1024];
    static WCHAR dir[MAX_PATH];
    if (!dir[0] && !GetOutputDir(dir, MAX_PATH)) wcscpy_s(dir, MAX_PATH, L"Documents\\PollingRateTest");
    const int infoW = cw > S(980) ? S(980) : cw;
    const int lx = x0 + S(120); /* satir dugmelerinin basladigi sutun */

    Txt(dc, fName, C_TEXT, x0, y, cw, S(38), Tr(STR_SET_TITLE), DT_LEFT | DT_SINGLELINE, 0);
    {
        RECT rc;
        SmallButton(dc, &rc, x0 + cw, y + S(6), Tr(STR_SET_CLOSE), 0);
        AddCtl(&rc, CTL_CLOSE);
    }
    y += S(54);

    /* ---- uzun sureli kayit ---- */
    Section(dc, x0, y, cw, Tr(STR_SET_LOG_SECTION));
    y += S(34);
    int on = LogIsOn();
    int x = CtlBtn(dc, x0, y, on ? Tr(STR_SET_LOG_STOP) : Tr(STR_SET_LOG_START), on, CTL_LOG_TOGGLE) + S(8);
    x = CtlBtn(dc, x, y, Tr(STR_SET_OPEN_FOLDER), 0, CTL_OPEN_FOLDER) + S(18);
    if (on) {
        ULONGLONG s = LogElapsedMs() / 1000;
        swprintf_s(t, 1024, Tr(STR_SET_LOG_ON_FMT), (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
    } else {
        wcscpy_s(t, 1024, Tr(STR_SET_LOG_OFF));
    }
    Txt(dc, fMid, on ? C_TEXT : C_DIM, x, y, x0 + cw - x, S(30), t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    y += S(42);
    swprintf_s(t, 1024, Tr(STR_SET_LOG_INFO_FMT), dir);
    Txt(dc, fSmall, C_DIM, x0, y, infoW, S(70), t, DT_LEFT | DT_WORDBREAK, 0);
    y += S(76);

    /* ---- ekran paneli ---- */
    Section(dc, x0, y, cw, Tr(STR_SET_OV_SECTION));
    y += S(30);
    RowLabel(dc, x0, y, Tr(STR_SET_OV_STATE));
    x = CtlBtn(dc, lx, y, Tr(STR_SET_ON), g_ov.on, g_ov.on ? CTL_NONE : CTL_OV_TOGGLE) + S(6);
    CtlBtn(dc, x, y, Tr(STR_SET_OFF), !g_ov.on, g_ov.on ? CTL_OV_TOGGLE : CTL_NONE);
    y += S(34);
    {
        /* Windows 11 arka plan fare kisitlamasi (throttle.c): panelin oyun ondeyken dogru olcmesi icin */
        int ts = ThrottleState();
        if (ts != THR_NA) {
            int regOff = (ts == THR_OFF || ts == THR_PENDING_OFF);
            RowLabel(dc, x0, y, Tr(STR_SET_THR_ROW));
            x = CtlBtn(dc, lx, y, Tr(STR_SET_THR_OFF_BTN), regOff, regOff ? CTL_NONE : CTL_THR_OFF) + S(6);
            x = CtlBtn(dc, x, y, Tr(STR_SET_THR_ON_BTN), !regOff, regOff ? CTL_THR_ON : CTL_NONE) + S(14);
            y += S(34);
        }
    }
    RowLabel(dc, x0, y, Tr(STR_SET_OV_MONITOR));
    x = lx;
    {
        OvMonitor mons[OV_MAX_MON];
        int nMon = OverlayListMonitors(mons, OV_MAX_MON);
        int selMon = OverlaySelectedMonitor(mons, nMon);
        for (int i = 0; i < nMon; i++) {
            int mw = mons[i].rcMon.right - mons[i].rcMon.left;
            int mh = mons[i].rcMon.bottom - mons[i].rcMon.top;
            WCHAR ml[64];
            if (nMon <= 4) {
                if (mons[i].primary) swprintf_s(ml, 64, L"%d · %d×%d (%s)", i + 1, mw, mh, Tr(STR_SET_MON_PRIMARY));
                else swprintf_s(ml, 64, L"%d · %d×%d", i + 1, mw, mh);
            } else {
                if (mons[i].primary) swprintf_s(ml, 64, L"%d (%s)", i + 1, Tr(STR_SET_MON_PRIMARY));
                else swprintf_s(ml, 64, L"%d", i + 1);
            }
            x = CtlBtn(dc, x, y, ml, i == selMon, CTL_OV_MON0 + i) + S(6);
        }
    }
    y += S(34);
    RowLabel(dc, x0, y, Tr(STR_SET_OV_CORNER));
    x = lx;
    {
        const StrId corners[4] = {STR_SET_TL, STR_SET_TR, STR_SET_BL, STR_SET_BR};
        for (int i = 0; i < 4; i++) x = CtlBtn(dc, x, y, Tr(corners[i]), g_ov.corner == i, CTL_OV_CORNER0 + i) + S(6);
    }
    y += S(34);
    RowLabel(dc, x0, y, Tr(STR_SET_OV_SIZE));
    {
        /* 4 kademeli kaydirmali boyut secici (tiklama + surukleme, main.c) */
        const int tw = S(210), th = S(30), padX = S(10);
        const int sz = (g_ov.size < 0) ? 0 : (g_ov.size > 3) ? 3 : g_ov.size;
        SetRect(&g_rcOvSizeTrack, lx, y, lx + tw, y + th);
        int xL = lx + padX, xR = lx + tw - padX, span = xR - xL;
        int cy = y + th / 2;
        int trackH = S(2) < 2 ? 2 : S(2);
        int thumbX = xL + (span * sz + 1) / 3;
        Fill(dc, xL, cy - trackH / 2, span, trackH, C_LINE);
        if (thumbX > xL) Fill(dc, xL, cy - trackH / 2, thumbX - xL, trackH, C_TEXT);
        for (int i = 0; i < 4; i++) {
            int tx = xL + (span * i + 1) / 3;
            int tickH = S(8);
            Fill(dc, tx - S(1), cy - tickH / 2, S(2) < 2 ? 2 : S(2), tickH, i <= sz ? C_TEXT : C_DIM);
        }
        int kw = S(12), kh = S(18);
        Fill(dc, thumbX - kw / 2 - 1, cy - kh / 2 - 1, kw + 2, kh + 2, C_BG);
        Fill(dc, thumbX - kw / 2, cy - kh / 2, kw, kh, C_TEXT);

        const StrId szLbl[4] = {STR_SET_SZ0, STR_SET_SZ1, STR_SET_SZ2, STR_SET_SZ3};
        swprintf_s(t, 1024, L"%d / 4  ·  %s", sz + 1, Tr(szLbl[sz]));
        Txt(dc, fSmall, C_TEXT, lx + tw + S(14), y, x0 + cw - (lx + tw + S(14)), th, t,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    }
    y += S(34);
    RowLabel(dc, x0, y, Tr(STR_SET_OV_SHOW));
    x = CtlBtn(dc, lx, y, Tr(STR_TAB_MOUSE), (g_ov.mask & CAP_M) != 0, CTL_OV_MOUSE) + S(6);
    x = CtlBtn(dc, x, y, Tr(STR_TAB_KB), (g_ov.mask & CAP_K) != 0, CTL_OV_KB) + S(6);
    CtlBtn(dc, x, y, Tr(STR_TAB_PAD), (g_ov.mask & CAP_P) != 0, CTL_OV_PAD);
    y += S(34);
    RowLabel(dc, x0, y, Tr(STR_SET_OV_BG));
    x = CtlBtn(dc, lx, y, Tr(STR_SET_BG_CLEAR), !g_ov.dimBg, CTL_OV_BG_CLEAR) + S(6);
    CtlBtn(dc, x, y, Tr(STR_SET_BG_DIM), g_ov.dimBg, CTL_OV_BG_DIM);
    y += S(36);

    /* ---- alt bilgi ---- */
    int footerH = S(30), fy = H - footerH;
    int infoH = fy - S(10) - y;
    if (infoH > S(20))
        Txt(dc, fSmall, C_DIM, x0, y, infoW, infoH, Tr(STR_SET_OV_INFO), DT_LEFT | DT_WORDBREAK, 0);
    Fill(dc, 0, fy - S(6), W, 1, C_GRID);
    int toast = GetTickCount64() < g_toastUntil && g_toast[0];
    Txt(dc, fSmall, toast ? C_TEXT : C_FAINT, x0, fy, cw, footerH - S(6), toast ? g_toast : Tr(STR_SET_FOOTER),
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | (toast ? DT_PATH_ELLIPSIS : DT_END_ELLIPSIS), 0);
}

static void GetKbStats(int i, KbStats *out) {
    const Dev *d = &g_snap[i];
    if (SameKbKey(&g_kbStatCache[i].key, &g_snapKbKey[i]) && g_kbStatCache[i].usbMaxHz == d->usbMaxHz) {
        *out = g_kbStatCache[i].ks;
        return;
    }
    ComputeKb(d, g_snapKb[i].iv, out);
    g_kbStatCache[i].key = g_snapKbKey[i];
    g_kbStatCache[i].usbMaxHz = d->usbMaxHz;
    g_kbStatCache[i].ks = *out;
}

/* ======================================================================
 *  Ana cizim
 * ====================================================================== */
void Paint(HDC dc, int W, int H) {
    g_nctl = 0;
    SetRectEmpty(&g_rcOvSizeTrack);
    Fill(dc, 0, 0, W, H, C_BG);
    SetBkMode(dc, TRANSPARENT);

    const int isKb = (g_tab == 1);
    const int isPad = (g_tab == TAB_PAD);
    const int wantType = isKb ? RIM_TYPEKEYBOARD : isPad ? RIM_PAD : RIM_TYPEMOUSE;

    EnterCriticalSection(&g_cs);
    g_nsnap = g_ndev;
    /* Kilit TIME_CRITICAL giris is parcaciginla paylasilir: yalnizca bu sekmede
     * kullanilan cihazlari tam kopyala (cihaz basina ~9 KB); digerlerinin sadece turu
     * gerekir (ShowOnTab ve tum satir / secim kodu once tur ve show[] ile suzer). */
    const LONG epoch = g_statsEpoch;
    for (int i = 0; i < g_ndev; i++) {
        if (g_dev[i].type == wantType) {
            g_snap[i] = g_dev[i];
            if (isKb) SnapshotKb(i, epoch);
            else if (g_view == 1) SnapshotJit(i, epoch);
        } else {
            g_snap[i].type = g_dev[i].type;
        }
    }
    const InputDiag dg = g_diag;
    static KeyTest kt; /* tus testi anlik kopyasi (~11 KB, yalnizca o gorunumde) */
    if (isKb && g_kbView) kt = g_kt;
    LeaveCriticalSection(&g_cs);

    /* bu sekmede listelenecek cihazlar */
    unsigned char show[MAXDEV];
    for (int i = 0; i < g_nsnap; i++) show[i] = (unsigned char)ShowOnTab(i, wantType);

    /* onceki oturumda kilitlenen cihaz (settings.c): gorundugu anda yeniden kilitle */
    if (g_pendingLock[g_tab][0]) {
        for (int i = 0; i < g_nsnap; i++)
            if (show[i] && _wcsicmp(g_snap[i].path, g_pendingLock[g_tab]) == 0) {
                g_sel = i;
                g_locked = 1;
                g_pendingLock[g_tab][0] = 0;
                break;
            }
    }

    /* otomatik secim: son 0.5 sn'de en cok rapor gonderen */
    ULONGLONG now = GetTickCount64();
    int bestI = -1;
    long long bestSum = 0;
    long long recent[MAXDEV];
    int nType = 0;
    for (int i = 0; i < g_nsnap; i++) {
        Dev *d = &g_snap[i];
        long long s = 0;
        if (!show[i]) { recent[i] = 0; continue; }
        nType++;
        if (isKb) {
            ULONGLONG age = now - d->lastActive;
            s = (d->kbEvents > 0 && age < 2000) ? (long long)(2000 - age) : 0; /* en son kullanilan */
        } else {
            for (int k = 0; k < 5 && k < d->len; k++) s += d->hist[(d->head - 1 - k + HIST * 2) % HIST].cnt;
        }
        recent[i] = s;
        if (s > bestSum) { bestSum = s; bestI = i; }
    }
    if (!g_locked && bestI >= 0) g_sel = bestI;
    if (g_sel >= g_nsnap || (g_sel >= 0 && !show[g_sel])) {
        g_sel = -1;
        g_locked = 0; /* kilitli cihaz listeden dustu: "KILITLI" etiketi takili kalmasin */
    }
    if (g_sel < 0 && nType > 0) {
        /* henuz hareket yoksa: asil islevi bu sekmenin turu olan, bagli, gercek cihazi tercih et */
        const int wantFn = isKb ? DEVFN_KEYBOARD : isPad ? DEVFN_UNKNOWN : DEVFN_MOUSE;
        int bestScore = -1;
        for (int i = 0; i < g_nsnap; i++) {
            Dev *d = &g_snap[i];
            if (!show[i]) continue;
            int score = 0;
            if (!d->removed) score += 8;
            if (!d->isVirtual && wcscmp(d->conn, Tr(STR_D_CONN_RDP)) != 0) score += 4;
            if (wantFn && d->primary == wantFn) score += 2;
            if (d->usbMaxHz > 0) score += 1;
            if (score > bestScore) { bestScore = score; g_sel = i; }
        }
    }
    Dev *sd = g_sel >= 0 ? &g_snap[g_sel] : NULL;
    Stats st;
    memset(&st, 0, sizeof st);
    KbStats ks;
    memset(&ks, 0, sizeof ks);
    if (sd && !isKb) {
        if (isPad) ComputeStatsPad(sd, &st);
        else ComputeStats(sd, &st);
    }
    if (sd && isKb) GetKbStats(g_sel, &ks);
    int active = sd && (now - sd->lastActive) < 400 && sd->total > 0 && sd->lastRate > 0;

    const int pad = S(28);
    int x0 = pad, cw = W - pad * 2;
    int y = S(22);
    WCHAR b[512], b2[256];

    /* ---- baslik + dugmeler ---- */
    Txt(dc, fTitle, C_DIM, x0, y, cw, S(30), L"POLLING RATE TEST", DT_LEFT | DT_VCENTER | DT_SINGLELINE, S(2));
    {
        int tx = x0 + S(190);
        tx = TabButton(dc, &g_rcTab[0], tx, y, Tr(STR_TAB_MOUSE), g_tab == 0) + S(6);
        tx = TabButton(dc, &g_rcTab[1], tx, y, Tr(STR_TAB_KB), isKb) + S(6);
        tx = TabButton(dc, &g_rcTab[TAB_PAD], tx, y, Tr(STR_TAB_PAD), isPad) + S(18);
        TabButton(dc, &g_rcSettings, tx, y, Tr(STR_TAB_SETTINGS), g_settingsOpen);
    }
    int bx = x0 + cw;
    Button(dc, &g_rcReset, bx, y, isKb ? Tr(STR_BTN_RESET) : Tr(STR_BTN_RESET_KEY), 0);
    bx = g_rcReset.left - S(10);
    Button(dc, &g_rcPause, bx, y, g_paused ? (isKb ? Tr(STR_BTN_RESUME) : Tr(STR_BTN_RESUME_KEY)) : (isKb ? Tr(STR_BTN_PAUSE) : Tr(STR_BTN_PAUSE_KEY)), g_paused);
    bx = g_rcPause.left - S(10);
    if (g_locked) Button(dc, &g_rcAuto, bx, y, Tr(STR_BTN_AUTO), 0);
    else SetRectEmpty(&g_rcAuto);
    y += S(44);

    if (g_settingsOpen) {
        SetRectEmpty(&g_rcCopy);
        SetRectEmpty(&g_rcExport);
        SetRectEmpty(&g_rcLog);
        for (int k = 0; k < 3; k++) SetRectEmpty(&g_rcSeg[k]);
        SetRectEmpty(&g_rcTrailCanvas);
        SetRectEmpty(&g_rcKtReset);
        g_nrows = 0;
        DrawSettingsPage(dc, x0, y, cw, W, H);
        return;
    }

    /* ---- eylemler: disa aktar / panoya kopyala (klavye sekmesinde kisayolsuz);
     *      kayit surerken gosterge (tiklaninca AYARLAR acilir) ---- */
    {
        int ay = y - S(4), ax = x0 + cw;
        SmallButton(dc, &g_rcCopy, ax, ay, isKb ? Tr(STR_BTN_COPY) : Tr(STR_BTN_COPY_KEY), 0);
        ax = g_rcCopy.left - S(8);
        SmallButton(dc, &g_rcExport, ax, ay, isKb ? Tr(STR_BTN_EXPORT) : Tr(STR_BTN_EXPORT_KEY), 0);
        ax = g_rcExport.left - S(8);
        if (LogIsOn()) {
            ULONGLONG s = LogElapsedMs() / 1000;
            swprintf_s(b2, 256, Tr(STR_BTN_LOG_ON_FMT), (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
            SmallButton(dc, &g_rcLog, ax, ay, b2, 1);
        } else {
            SetRectEmpty(&g_rcLog);
        }
    }

    /* ---- cihaz ---- */
    Txt(dc, fLabel, C_DIM, x0, y, cw, S(16),
        isKb    ? (g_locked ? Tr(STR_LBL_KB_LOCKED) : Tr(STR_LBL_KB_DETECTED))
        : isPad ? (g_locked ? Tr(STR_LBL_PAD_LOCKED) : Tr(STR_LBL_PAD_DETECTED))
                : (g_locked ? Tr(STR_LBL_MOUSE_LOCKED) : Tr(STR_LBL_MOUSE_DETECTED)),
        DT_LEFT | DT_SINGLELINE, S(1));
    y += S(18);
    if (sd) {
        DisplayName(sd, b, 256);
        Txt(dc, fName, C_TEXT, x0, y, cw, S(38), b, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        y += S(38);
        WCHAR ids[64];
        if (sd->hasIds) swprintf_s(ids, 64, L"VID %04X   PID %04X", sd->vid, sd->pid);
        else wcscpy_s(ids, 64, Tr(STR_NO_IDS));
        WCHAR btn[128];
        if (isKb) wcscpy_s(btn, 128, Tr(STR_KEYS_NOT_LOGGED));
        else if (sd->buttons > 0) swprintf_s(btn, 128, Tr(STR_BUTTONS_FMT), sd->buttons);
        else wcscpy_s(btn, 128, Tr(STR_BUTTONS_UNKNOWN));
        if (isPad && sd->padSize > 0) {
            WCHAR tmp[128];
            swprintf_s(tmp, 128, Tr(STR_PAD_REPORT_FMT), btn, sd->padRid, (int)sd->padSize);
            wcscpy_s(btn, 128, tmp);
        }
        WCHAR conn[96];
        if (sd->usbMaxHz > 0) swprintf_s(conn, 96, Tr(STR_CONN_USBMAX_FMT), sd->conn, UsbSpeedName(sd->usbSpeed), sd->usbMaxHz);
        else wcscpy_s(conn, 96, sd->conn);
        swprintf_s(b, 512, Tr(STR_DEVLINE_FMT), sd->mfg, ids, conn, btn,
                   sd->removed ? Tr(STR_DISCONNECTED) : L"");
        Txt(dc, fSmall, C_DIM, x0, y, cw, S(20), b, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    } else {
        Txt(dc, fName, C_TEXT, x0, y, cw, S(38), isKb ? Tr(STR_NO_KB) : isPad ? Tr(STR_NO_PAD) : Tr(STR_NO_MOUSE),
            DT_LEFT | DT_SINGLELINE, 0);
        y += S(38);
        Txt(dc, fSmall, C_DIM, x0, y, cw, S(20), isKb ? Tr(STR_HINT_KB) : isPad ? Tr(STR_HINT_PAD) : Tr(STR_HINT_MOUSE),
            DT_LEFT | DT_SINGLELINE, 0);
    }
    y += S(34);

    /* ---- istatistik kutulari ---- */
    Fill(dc, x0, y, cw, 1, C_LINE);
    int sy = y + S(16), sh = S(92);
    const int NC = 6;
    int cellW = cw / NC;
    const WCHAR *labels[6] = {Tr(STR_M_CURRENT), Tr(STR_M_AVERAGE), Tr(STR_M_PEAK), Tr(STR_M_STABILITY), Tr(STR_M_MODE), Tr(STR_M_INTERVAL)};
    WCHAR vals[6][32], subs[6][48];
    if (active) swprintf_s(vals[0], 32, L"%.0f", sd->lastRate); else wcscpy_s(vals[0], 32, L"—");
    wcscpy_s(subs[0], 48, Tr(STR_SUB_LAST100));
    if (st.avg > 0) swprintf_s(vals[1], 32, L"%.0f", st.avg); else wcscpy_s(vals[1], 32, L"—");
    wcscpy_s(subs[1], 48, isPad ? Tr(STR_SUB_ACTIVE) : Tr(STR_SUB_MOVING));
    if (st.peak > 0) swprintf_s(vals[2], 32, L"%.0f", st.peak); else wcscpy_s(vals[2], 32, L"—");
    wcscpy_s(subs[2], 48, Tr(STR_SUB_WINDOW));
    if (st.nSus >= 3 && st.avg > 0) swprintf_s(vals[3], 32, Tr(STR_STAB_FMT), st.stability); else wcscpy_s(vals[3], 32, L"—");
    wcscpy_s(subs[3], 48, Tr(STR_SUB_STAB));
    if (st.nominal) swprintf_s(vals[4], 32, L"%d", st.nominal);
    else if (st.nonStandard) swprintf_s(vals[4], 32, L"≈%.0f", st.nominalRaw);
    else wcscpy_s(vals[4], 32, L"—");
    wcscpy_s(subs[4], 48, st.nonStandard ? Tr(STR_SUB_NONSTD) : L"Hz");
    if (st.avg > 0) {
        double us = 1e6 / st.avg;
        if (us >= 1000) swprintf_s(vals[5], 32, L"%.2f", us / 1000.0), DecSep(vals[5]), wcscpy_s(subs[5], 48, Tr(STR_SUB_MS_BETWEEN));
        else swprintf_s(vals[5], 32, L"%.0f", us), wcscpy_s(subs[5], 48, Tr(STR_SUB_US_BETWEEN));
    } else {
        wcscpy_s(vals[5], 32, L"—");
        wcscpy_s(subs[5], 48, Tr(STR_SUB_INTERVAL));
    }
    const WCHAR *kbLabels[6] = {Tr(STR_K_EVENTS), Tr(STR_K_SHORT), Tr(STR_K_SHORTEST), Tr(STR_K_SAME), Tr(STR_K_MODE), Tr(STR_K_CONF)};
    if (isKb) {
        for (int i = 0; i < 6; i++) labels[i] = kbLabels[i];
        FmtInt(vals[0], 32, ks.events);
        wcscpy_s(subs[0], 48, Tr(STR_SUB_PRESS_RELEASE));
        FmtInt(vals[1], 32, ks.nShort);
        wcscpy_s(subs[1], 48, Tr(STR_SUB_SHORT));
        if (ks.mode) swprintf_s(vals[2], 32, L"%.0f", ks.interval); else wcscpy_s(vals[2], 32, L"—");
        wcscpy_s(subs[2], 48, Tr(STR_SUB_US_BETWEEN));
        FmtInt(vals[3], 32, ks.same);
        wcscpy_s(subs[3], 48, Tr(STR_SUB_SAME));
        if (ks.mode) swprintf_s(vals[4], 32, ks.atFloor ? L"≥%d" : L"%d", ks.mode); else wcscpy_s(vals[4], 32, L"—");
        wcscpy_s(subs[4], 48, ks.mode && (ks.conf < 2 || ks.atFloor) ? Tr(STR_SUB_ATLEAST) : L"Hz");
        const WCHAR *cf[3] = {Tr(STR_CONF_LOW), Tr(STR_CONF_MID), Tr(STR_CONF_HIGH)};
        wcscpy_s(vals[5], 32, ks.mode ? cf[ks.conf] : L"—");
        wcscpy_s(subs[5], 48, Tr(STR_SUB_CONF));
    }
    for (int i = 0; i < NC; i++) {
        int cx = x0 + i * cellW;
        if (i > 0) Fill(dc, cx, sy, 1, sh, C_LINE);
        int tx = cx + (i > 0 ? S(18) : 0);
        int tw = cellW - S(20);
        Txt(dc, fLabel, C_DIM, tx, sy, tw, S(16), labels[i], DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, S(1));
        Txt(dc, fBig, (i == 4 && st.nominal == 8000) ? C_TEXT : C_TEXT, tx, sy + S(16), tw, S(52), vals[i],
            DT_LEFT | DT_SINGLELINE | DT_VCENTER, 0);
        Txt(dc, fSmall, C_DIM, tx, sy + S(68), tw, S(20), subs[i], DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    }
    y = sy + sh + S(14);

    /* ---- karar seridi ---- */
    int vh = S(46);
    int ok = 0;
    if (isKb) {
        if (!sd || !ks.mode)
            wcscpy_s(b, 512, Tr(STR_V_KB_HINT));
        else if (ks.capped && ks.conf >= 1) {
            ok = 1;
            swprintf_s(b, 512, Tr(STR_V_KB_CAPPED_FMT), ks.mode, UsbSpeedName(sd->usbSpeed), sd->usbMaxHz);
        } else if (ks.atFloor && ks.conf >= 1) {
            /* Windows teslim tabani: bundan hizli kademeler ayirt edilemez (stats.c) */
            if (sd->usbMaxHz > 0) swprintf_s(b, 512, Tr(STR_V_KB_FLOOR_FMT), ks.mode, ks.floorUs, sd->usbMaxHz);
            else swprintf_s(b, 512, Tr(STR_V_KB_FLOOR_NOUSB_FMT), ks.mode, ks.floorUs);
        } else if (ks.mode == 8000 && ks.conf == 2) {
            ok = 1;
            swprintf_s(b, 512, Tr(STR_V_KB_8K_FMT), ks.interval);
        } else if (ks.conf == 2)
            swprintf_s(b, 512, Tr(STR_V_KB_LIKELY_FMT), ks.mode, ks.interval, ks.nCluster);
        else {
            /* yuksek guven icin kumede 10, toplamda 20 aralik gerekir (stats.c) */
            double pc = ks.nCluster / 10.0, pn = ks.n / 20.0;
            int pct = (int)(100.0 * (pc < pn ? pc : pn));
            if (pct > 99) pct = 99;
            swprintf_s(b, 512, Tr(STR_V_KB_ATLEAST_FMT), ks.mode, pct);
        }
    } else if (isPad) {
        if (sd && sd->total == 0 && sd->padType == PADT_SWITCH && wcscmp(sd->conn, L"USB") == 0)
            wcscpy_s(b, 512, Tr(STR_V_PAD_SWITCH_USB)); /* USB'de el sikismasi olmadan rapor yok */
        else if (!sd || st.nSus < 10)
            wcscpy_s(b, 512, Tr(STR_V_PAD_HINT));
        else if ((sd->padType == PADT_PS4 || sd->padType == PADT_PS5) && wcscmp(sd->conn, L"Bluetooth") == 0 &&
                 sd->padRid == 0x01)
            swprintf_s(b, 512, Tr(STR_V_PAD_BT_BASIC_FMT), st.avg); /* DS4/DualSense BT temel mod: rapor 0x01 */
        else if (st.nominal && st.stability >= 60) {
            ok = 1;
            swprintf_s(b, 512, Tr(STR_V_PAD_OK_FMT), st.nominal, st.avg, st.stability);
        } else if (st.nominal)
            swprintf_s(b, 512, Tr(STR_V_PAD_UNSTABLE_FMT), st.nominal, st.avg, st.stability);
        else
            swprintf_s(b, 512, Tr(STR_V_PAD_NONSTD_FMT), st.nominalRaw);
    } else if (!sd || st.nSus < 10) {
        wcscpy_s(b, 512, Tr(STR_V_MOUSE_HINT));
    } else if (st.nominal == 8000 && st.stability >= 60) {
        ok = 1;
        swprintf_s(b, 512, Tr(STR_V_8K_OK_FMT), st.avg, st.stability);
    } else if (st.nominal == 8000) {
        ok = 1;
        swprintf_s(b, 512, Tr(STR_V_8K_ACTIVE_FMT), st.peak, st.stability);
    } else if (st.nominal) {
        swprintf_s(b, 512, Tr(STR_V_LOWER_FMT), st.nominal);
    } else {
        swprintf_s(b, 512, Tr(STR_V_ABOVE_FMT), st.nominalRaw);
    }
    if (ok) {
        Fill(dc, x0, y, cw, vh, C_TEXT);
        Txt(dc, fVerdict, C_BG, x0 + S(16), y, cw - S(32), vh, b, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    } else {
        Frame(dc, x0, y, cw, vh, C_LINE);
        Txt(dc, fMid, C_TEXT, x0 + S(16), y, cw - S(32), vh, b, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    }
    y += vh + S(20);

    /* ---- cihaz tablosu yuksekligi ---- */
    int rowH = S(26);
    int nShow = nType < 5 ? nType : 5;
    if (nShow < 1) nShow = 1;
    int tableH = S(24) + rowH * nShow;
    int footerH = S(30);
    int gy = y, gh = H - y - tableH - footerH - S(48);
    if (gh < S(120)) gh = S(120);

    /* ---- grafik: gorunum secici (belirgin sekme grubu) + aciklama ---- */
    const int view = isKb ? g_kbView : (isPad && g_view == 2) ? 0 : g_view;
    const int jitView = !isKb && view == 1;
    const int trailView = !isKb && !isPad && view == 2;
    const int keyView = isKb && view == 1;
    {
        const WCHAR *segs[3];
        int nSeg;
        if (isKb) { segs[0] = Tr(STR_SEG_KB_HIST); segs[1] = Tr(STR_SEG_KB_KEYS); nSeg = 2; }
        else {
            segs[0] = Tr(STR_SEG_RATE); segs[1] = Tr(STR_SEG_JIT); segs[2] = Tr(STR_SEG_TRAIL);
            nSeg = isPad ? 2 : 3;
        }
        int sx = x0;
        for (int k = 0; k < 3; k++) {
            if (k < nSeg) sx = TabButton(dc, &g_rcSeg[k], sx, gy, segs[k], view == k) + S(6);
            else SetRectEmpty(&g_rcSeg[k]);
        }
        const WCHAR *legend = isKb ? (keyView ? Tr(STR_G_KEYS_LEGEND) : Tr(STR_G_KB_LEGEND))
                            : trailView ? Tr(STR_TRAIL_LEGEND)
                            : jitView ? Tr(STR_G_JIT_LEGEND) : Tr(STR_G_MOUSE_LEGEND);
        Txt(dc, fSmall, C_DIM, sx + S(12), gy, x0 + cw - sx - S(12), S(30), legend,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    }
    gy += S(40);
    gh -= S(40);
    SetRectEmpty(&g_rcTrailCanvas);
    SetRectEmpty(&g_rcKtReset);
    int axisW = S(48);
    int px = x0 + axisW, pw = cw - axisW, ph = gh;
    if (trailView || keyView) {
        /* tam genislik tuval: eksen yok */
        if (trailView) {
            SetRect(&g_rcTrailCanvas, x0, gy, x0 + cw, gy + gh);
            TrailRender(dc, x0, gy, cw, gh);
        } else {
            Fill(dc, x0, gy, cw, gh, C_PANEL);
            KeyTestDraw(dc, &kt, x0, gy, cw, gh, &g_rcKtReset);
        }
        Frame(dc, x0, gy, cw, gh, C_LINE);
        goto graph_done; /* tablo konumu (gy + ph) diger gorunumlerle ayni */
    }

    Fill(dc, px, gy, pw, ph, C_PANEL);

    if (isKb) DrawKbHistogram(dc, sd, sd ? g_snapKb[g_sel].iv : NULL, &ks, x0, axisW, px, gy, pw, ph);
    else if (jitView) {
        MissStats ms;
        ComputeMissed(sd, &st, isPad, &ms);
        DrawJitHistogram(dc, sd ? g_sel : -1, &st, &ms, x0, axisW, px, gy, pw, ph);
    } else {
    static WinRec w[HIST];
    int n = 0;
    if (sd) Chrono(sd, w, &n);
    int start = n > GRAPH_N ? n - GRAPH_N : 0;
    double vmax = 0;
    for (int i = start; i < n; i++)
        if (w[i].ms > 0) { double r = w[i].cnt * 1000.0 / w[i].ms; if (r > vmax) vmax = r; }
    if (st.nominal > vmax) vmax = st.nominal;
    static const int kScale[] = {150, 300, 600, 1200, 2400, 4800, 9600, 12000, 20000, 40000};
    double ymax = 1200;
    for (int i = 0; i < 10; i++)
        if (kScale[i] >= vmax * 1.04) { ymax = kScale[i]; break; }
    if (vmax * 1.04 > 40000) ymax = vmax * 1.1;
    /* fare: en az 1200 olcek; kumanda (60-1000 Hz) icin daha dar olcek */
    if (isPad) { if (ymax < 300) ymax = 300; }
    else if (ymax < 1200) ymax = 1200;

    /* yatay kilavuz cizgileri: standart hizlar */
    const int *tiers = isPad ? kPadStd : kStd;
    const int nTiers = isPad ? 8 : 7;
    for (int i = 0; i < nTiers; i++) {
        double v = tiers[i];
        if (v > ymax || v < ymax / 14.0) continue;
        int yy = gy + ph - (int)(v / ymax * ph);
        Fill(dc, px, yy, pw, 1, C_GRID);
        swprintf_s(b2, 256, L"%d", tiers[i]);
        Txt(dc, fSmall, C_FAINT, x0, yy - S(9), axisW - S(8), S(18), b2, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    }
    Txt(dc, fSmall, C_FAINT, x0, gy + ph - S(9), axisW - S(8), S(18), L"0", DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    /* dikey: saniye isaretleri */
    for (int s = 0; s <= 15; s += 5) {
        int xx = px + pw - (int)((double)s * 10 / (GRAPH_N - 1) * pw);
        if (xx <= px) xx = px;
        Fill(dc, xx, gy, 1, ph, C_GRID);
        swprintf_s(b2, 256, s == 0 ? Tr(STR_G_NOW) : Tr(STR_G_SEC_FMT), s);
        /* "simdi" grafigin sag kenarina hizalanir, cerceveden tasmaz */
        if (s == 0) Txt(dc, fSmall, C_FAINT, xx - S(80), gy + ph + S(4), S(80), S(18), b2, DT_RIGHT | DT_SINGLELINE, 0);
        else Txt(dc, fSmall, C_FAINT, xx - S(40), gy + ph + S(4), S(80), S(18), b2, DT_CENTER | DT_SINGLELINE, 0);
    }

    if (n - start >= 2) {
        static POINT pts[GRAPH_N + 4];
        int np = 0;
        for (int i = start; i < n; i++) {
            double r = w[i].ms > 0 ? w[i].cnt * 1000.0 / w[i].ms : 0;
            if (r > ymax) r = ymax;
            int idx = i - (n - GRAPH_N);
            pts[np].x = px + (int)((double)idx / (GRAPH_N - 1) * (pw - 1));
            pts[np].y = gy + ph - 1 - (int)(r / ymax * (ph - 2));
            np++;
        }
        /* dolgu */
        pts[np].x = pts[np - 1].x; pts[np].y = gy + ph;
        pts[np + 1].x = pts[0].x; pts[np + 1].y = gy + ph;
        SelectObject(dc, GetStockObject(NULL_PEN));
        SetDCBrushColor(dc, C_FILL);
        SelectObject(dc, GetStockObject(DC_BRUSH));
        Polygon(dc, pts, np + 2);
        /* cizgi */
        /* kalem bir kez olusturulur (DPI acilista sabitlenir) */
        static HPEN pen = NULL;
        static int penW = 0;
        int wantW = S(1.6) < 1 ? 1 : S(1.6);
        if (!pen || penW != wantW) {
            if (pen) DeleteObject(pen);
            pen = CreatePen(PS_SOLID, wantW, C_TEXT);
            penW = wantW;
        }
        HGDIOBJ op = SelectObject(dc, pen);
        Polyline(dc, pts, np);
        SelectObject(dc, op);
    } else {
        Txt(dc, fMid, C_FAINT, px, gy, pw, ph, isPad ? Tr(STR_G_WAIT_PAD) : Tr(STR_G_WAIT_MOUSE),
            DT_CENTER | DT_VCENTER | DT_SINGLELINE, 0);
    }
    if (st.nominal) {
        int yy = gy + ph - 1 - (int)(st.nominal / ymax * (ph - 2));
        for (int xx = px; xx < px + pw; xx += S(8)) Fill(dc, xx, yy, S(4), 1, C_DIM);
        swprintf_s(b2, 256, L"%d Hz", st.nominal);
        Txt(dc, fSmall, C_DIM, px + S(8), yy - S(20), S(120), S(18), b2, DT_LEFT | DT_SINGLELINE, 0);
    }
    } /* fare grafigi */
    Frame(dc, px, gy, pw, ph, C_LINE);
graph_done:;

    /* ---- cihaz tablosu ---- */
    int ty = gy + ph + S(30);
    int colName = x0, colId = x0 + (int)(cw * 0.48), colConn = x0 + (int)(cw * 0.60), colHz = x0 + (int)(cw * 0.72),
        colTot = x0 + (int)(cw * 0.80);
    swprintf_s(b2, 256, L"%s  (%d)", isKb ? Tr(STR_T_KBS) : isPad ? Tr(STR_T_PADS) : Tr(STR_T_MICE), nType);
    Txt(dc, fLabel, C_DIM, colName + S(14), ty, colId - colName - S(24), S(18), b2, DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colId, ty, S(120), S(18), L"VID:PID", DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colConn, ty, S(120), S(18), Tr(STR_T_CONN), DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colHz, ty, S(100), S(18), isKb ? Tr(STR_T_ESTIMATE) : Tr(STR_T_NOW_HZ), DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colTot, ty, x0 + cw - colTot, S(18), isKb ? Tr(STR_T_TOTAL_EVENTS) : Tr(STR_T_TOTAL_REPORTS),
        DT_RIGHT | DT_SINGLELINE | DT_NOCLIP, 0);
    ty += S(22);
    Fill(dc, x0, ty, cw, 1, C_LINE);

    /* siralama: secili once, sonra aktivite, sonra toplam */
    int order[MAXDEV], no = 0;
    for (int i = 0; i < g_nsnap; i++)
        if (show[i]) order[no++] = i;
    for (int i = 0; i < no; i++)
        for (int j = i + 1; j < no; j++) {
            int a = order[i], c = order[j];
            long long ta = isKb ? g_snap[a].kbEvents : g_snap[a].total;
            long long tc2 = isKb ? g_snap[c].kbEvents : g_snap[c].total;
            long long ka = (a == g_sel ? (1LL << 60) : 0) + recent[a] * 1000000LL + ta;
            long long kc = (c == g_sel ? (1LL << 60) : 0) + recent[c] * 1000000LL + tc2;
            if (kc > ka) { order[i] = c; order[j] = a; }
        }
    g_nrows = 0;
    if (nType == 0) {
        Txt(dc, fTable, C_FAINT, colName + S(14), ty + S(2), cw, rowH,
            isKb ? Tr(STR_T_NONE_KB) : isPad ? Tr(STR_T_NONE_PAD) : Tr(STR_T_NONE_MOUSE),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
    }
    for (int r = 0; r < nShow && r < no; r++) {
        int i = order[r];
        Dev *d = &g_snap[i];
        int ry = ty + S(2) + r * rowH;
        int isSel = (i == g_sel);
        int act = (now - d->lastActive) < 400 && (isKb ? d->kbEvents : d->total) > 0;
        COLORREF tc = isSel ? C_TEXT : (act ? C_TEXT : C_DIM);
        if (d->removed) tc = C_FAINT;
        if (isSel) Fill(dc, x0, ry + S(5), S(3), rowH - S(10), C_TEXT);
        DisplayName(d, b, 256);
        if (d->removed) wcscat_s(b, 512, Tr(STR_T_REMOVED));
        Txt(dc, isSel ? fTableB : fTable, tc, colName + S(14), ry, colId - colName - S(24), rowH, b, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        if (d->hasIds) swprintf_s(b2, 256, L"%04X:%04X", d->vid, d->pid); else wcscpy_s(b2, 256, L"—");
        Txt(dc, fTable, tc, colId, ry, colConn - colId, rowH, b2, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
        Txt(dc, fTable, tc, colConn, ry, colHz - colConn, rowH, d->conn, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        if (isKb) {
            KbStats rk;
            GetKbStats(i, &rk);
            if (rk.mode) swprintf_s(b2, 256, (rk.conf < 2 || rk.atFloor) ? L"≥ %d Hz" : L"%d Hz", rk.mode); else wcscpy_s(b2, 256, L"—");
        } else if (act) swprintf_s(b2, 256, L"%.0f", d->lastRate);
        else wcscpy_s(b2, 256, L"—");
        Txt(dc, fTable, tc, colHz, ry, colTot - colHz, rowH, b2, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
        FmtInt(b2, 256, isKb ? d->kbEvents : d->total);
        Txt(dc, fTable, tc, colTot, ry, x0 + cw - colTot, rowH, b2, DT_RIGHT | DT_VCENTER | DT_SINGLELINE, 0);
        SetRect(&g_rcRows[g_nrows], x0, ry, x0 + cw, ry + rowH);
        g_rowDev[g_nrows] = i;
        g_nrows++;
    }

    /* ---- alt bilgi ---- */
    int fy = H - footerH;
    Fill(dc, 0, fy - S(6), W, 1, C_GRID);
    /* kumanda HID raporlari arka planda da tam hizla gelir; uyari gerekmez */
    /* fare: Windows 11 arka plan kisitlamasi kapatildiysa veya arka plan kancasi etkinse uyari gerekmez */
    const WCHAR *bgWarn = (GetForegroundWindow() != g_hwnd && !isPad && (isKb || BgMouseThrottled()))
        ? (isKb ? Tr(STR_F_BG_KB) : Tr(STR_F_BG_MOUSE))
        : L"";
    int diagLine = g_diagOn && !isKb;
    int toast = GetTickCount64() < g_toastUntil && g_toast[0];
    if (toast) {
        wcscpy_s(b, 512, g_toast);
        diagLine = 1; /* vurgulu renk */
    } else if (diagLine) {
        /* giris tanilama (input.c): 8000 Hz'de eksik sayimin nedenini ayirt etmek icin */
        if (!dg.valid) wcscpy_s(b, 512, Tr(STR_DIAG_WAIT));
        else {
            WCHAR mv[16];
            swprintf_s(mv, 16, L"%.1f", dg.avgMove);
            DecSep(mv);
            swprintf_s(b, 512, Tr(STR_DIAG_FMT), dg.pkts, dg.viaBuf, dg.viaMsg, dg.sw, dg.sinkPct, mv, dg.maxBatch,
                       dg.idleWakes, dg.stray, dg.cpu, dg.cpuKind == 1 ? L" (E-core)" : dg.cpuKind == 2 ? L" (P-core)" : L"");
        }
    } else if (isKb)
        swprintf_s(b, 512, (g_ov.on && (g_ov.mask & CAP_K)) ? Tr(STR_F_KB_OV_FMT) : Tr(STR_F_KB_FMT), bgWarn);
    else if (isPad)
        swprintf_s(b, 512, Tr(STR_F_PAD_FMT), bgWarn);
    else
        swprintf_s(b, 512, Tr(STR_F_MOUSE_FMT), bgWarn);
    Txt(dc, fSmall, (bgWarn[0] || diagLine) ? C_TEXT : C_FAINT, x0, fy, cw, footerH - S(6), b,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | (toast ? DT_PATH_ELLIPSIS : DT_END_ELLIPSIS), 0);
}
