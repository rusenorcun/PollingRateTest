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
        if (rem > 0 && rem % 3 == 0 && o < n - 1) out[o++] = L'.';
    }
    out[o] = 0;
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
    if (ContainsI(d->name, d->mfg) || ContainsI(d->mfg, L"Bilinmeyen") || ContainsI(d->mfg, L"(OEM)") || d->h == NULL)
        wcsncpy_s(out, n, d->name, _TRUNCATE);
    else {
        /* "Razer Inc." icin ilk kelime yeterli olabilir; tumunu kullan */
        swprintf_s(out, n, L"%s %s", d->mfg, d->name);
    }
}



static void DrawKbHistogram(HDC dc, const Dev *d, const KbStats *ks, int x0, int axisW, int px, int gy, int pw, int ph) {
    enum { NB = 80 };
    const double binUs = KB_HIST_US / NB;
    int bins[NB];
    memset(bins, 0, sizeof bins);
    int maxc = 0;
    if (d)
        for (int i = 0; i < d->ivLen && i < KB_IV; i++) {
            double v = d->iv[i];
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
        Txt(dc, fSmall, C_FAINT, xx - S(40), gy + ph + S(4), S(80), S(18), t, DT_CENTER | DT_SINGLELINE, 0);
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
    for (int i = 0; i < 4; i++) {
        int xx = px + (int)(g[i].us / KB_HIST_US * (pw - 1));
        if (xx >= px + pw) xx = px + pw - 1;
        for (int yy = gy; yy < gy + ph; yy += S(8)) Fill(dc, xx, yy, 1, S(4), C_FAINT);
        Txt(dc, fSmall, C_DIM, xx + S(4), gy + S(4), S(80), S(18), g[i].lbl, DT_LEFT | DT_SINGLELINE | DT_NOCLIP, 0);
    }
    if (maxc == 0) {
        Txt(dc, fMid, C_FAINT, px, gy, pw, ph, L"Veri bekleniyor — avucunuzu harf tuşlarına bastırıp kaldırın",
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
        int xx = px + (int)(ks->tmin / KB_HIST_US * (pw - 1));
        if (xx < px + pw) {
            Fill(dc, xx, gy, S(2), ph, C_DIM);
            swprintf_s(t, 64, L"en kısa %.0f µs", ks->tmin);
            Txt(dc, fSmall, C_TEXT, xx + S(6), gy + S(24), S(140), S(18), t, DT_LEFT | DT_SINGLELINE | DT_NOCLIP, 0);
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

/* ======================================================================
 *  Ana cizim
 * ====================================================================== */
void Paint(HDC dc, int W, int H) {
    Fill(dc, 0, 0, W, H, C_BG);
    SetBkMode(dc, TRANSPARENT);

    EnterCriticalSection(&g_cs);
    g_nsnap = g_ndev;
    memcpy(g_snap, g_dev, sizeof(Dev) * g_ndev);
    LeaveCriticalSection(&g_cs);

    /* otomatik secim: son 0.5 sn'de en cok rapor gonderen */
    ULONGLONG now = GetTickCount64();
    int bestI = -1;
    long long bestSum = 0;
    long long recent[MAXDEV];
    const int isKb = (g_tab == 1);
    const int wantType = isKb ? RIM_TYPEKEYBOARD : RIM_TYPEMOUSE;
    int nType = 0;
    for (int i = 0; i < g_nsnap; i++) {
        Dev *d = &g_snap[i];
        long long s = 0;
        if (d->type != wantType) { recent[i] = 0; continue; }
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
    if (g_sel >= g_nsnap || (g_sel >= 0 && g_snap[g_sel].type != wantType)) g_sel = -1;
    if (g_sel < 0 && nType > 0) {
        /* henuz hareket yoksa: gercek bir HID cihazi tercih et. Klavyede,
         * farelerin makro icin actigi klavye arayuzlerini ve sanal (yazilim)
         * cihazlari geri plana at. */
        int bestScore = -1;
        for (int i = 0; i < g_nsnap; i++) {
            Dev *d = &g_snap[i];
            if (d->type != wantType || !d->h || d->removed || wcscmp(d->conn, L"Uzak masaüstü") == 0) continue;
            int score = 0;
            if (isKb) {
                int sharedWithMouse = 0;
                for (int j = 0; j < g_nsnap; j++)
                    if (g_snap[j].type == RIM_TYPEMOUSE && g_snap[j].hasIds && d->hasIds && g_snap[j].vid == d->vid &&
                        g_snap[j].pid == d->pid)
                        sharedWithMouse = 1;
                if (!sharedWithMouse) score += 2;
                if (!ContainsI(d->name, L"Vir") && !ContainsI(d->name, L"virtual")) score += 4;
                if (ContainsI(d->name, L"key") || ContainsI(d->name, L"klavye") || ContainsI(d->name, L"type")) score += 1;
            }
            if (score > bestScore) { bestScore = score; g_sel = i; }
        }
        if (g_sel < 0)
            for (int i = 0; i < g_nsnap; i++)
                if (g_snap[i].type == wantType) { g_sel = i; break; }
    }
    Dev *sd = g_sel >= 0 ? &g_snap[g_sel] : NULL;
    Stats st;
    memset(&st, 0, sizeof st);
    KbStats ks;
    memset(&ks, 0, sizeof ks);
    if (sd && !isKb) ComputeStats(sd, &st);
    if (sd && isKb) ComputeKb(sd, &ks);
    int active = sd && (now - sd->lastActive) < 400 && sd->total > 0 && sd->lastRate > 0;

    const int pad = S(28);
    int x0 = pad, cw = W - pad * 2;
    int y = S(22);
    WCHAR b[512], b2[256];

    /* ---- baslik + dugmeler ---- */
    Txt(dc, fTitle, C_DIM, x0, y, cw, S(30), L"POLLING RATE TEST", DT_LEFT | DT_VCENTER | DT_SINGLELINE, S(2));
    {
        int tx = x0 + S(190);
        tx = TabButton(dc, &g_rcTab[0], tx, y, L"FARE", !isKb) + S(6);
        TabButton(dc, &g_rcTab[1], tx, y, L"KLAVYE", isKb);
    }
    int bx = x0 + cw;
    Button(dc, &g_rcReset, bx, y, isKb ? L"SIFIRLA" : L"SIFIRLA  (R)", 0);
    bx = g_rcReset.left - S(10);
    Button(dc, &g_rcPause, bx, y, g_paused ? (isKb ? L"DEVAM" : L"DEVAM  (BOŞLUK)") : (isKb ? L"DURAKLAT" : L"DURAKLAT  (BOŞLUK)"), g_paused);
    bx = g_rcPause.left - S(10);
    if (g_locked) Button(dc, &g_rcAuto, bx, y, L"OTOMATİK SEÇİM", 0);
    else SetRectEmpty(&g_rcAuto);
    y += S(44);

    /* ---- cihaz ---- */
    Txt(dc, fLabel, C_DIM, x0, y, cw, S(16),
        isKb ? (g_locked ? L"SEÇİLİ KLAVYE (KİLİTLİ)" : L"ALGILANAN KLAVYE") : (g_locked ? L"SEÇİLİ FARE (KİLİTLİ)" : L"ALGILANAN FARE"),
        DT_LEFT | DT_SINGLELINE, S(1));
    y += S(18);
    if (sd) {
        DisplayName(sd, b, 256);
        Txt(dc, fName, C_TEXT, x0, y, cw, S(38), b, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        y += S(38);
        WCHAR ids[64];
        if (sd->hasIds) swprintf_s(ids, 64, L"VID %04X   PID %04X", sd->vid, sd->pid);
        else wcscpy_s(ids, 64, L"VID / PID yok");
        WCHAR btn[48];
        if (isKb) wcscpy_s(btn, 48, L"tuş kodları kaydedilmez");
        else if (sd->buttons > 0) swprintf_s(btn, 48, L"%d tuş", sd->buttons);
        else wcscpy_s(btn, 48, L"tuş sayısı ?");
        swprintf_s(b, 512, L"Üretici: %s     ·     %s     ·     Bağlantı: %s     ·     %s%s", sd->mfg, ids, sd->conn, btn,
                   sd->removed ? L"     ·     BAĞLANTI KESİLDİ" : L"");
        Txt(dc, fSmall, C_DIM, x0, y, cw, S(20), b, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
    } else {
        Txt(dc, fName, C_TEXT, x0, y, cw, S(38), isKb ? L"Klavye bulunamadı" : L"Fare bulunamadı", DT_LEFT | DT_SINGLELINE, 0);
        y += S(38);
        Txt(dc, fSmall, C_DIM, x0, y, cw, S(20), isKb ? L"Bir klavye bağlayın ve tuşlara basın." : L"Bir fare bağlayın ve hareket ettirin.",
            DT_LEFT | DT_SINGLELINE, 0);
    }
    y += S(34);

    /* ---- istatistik kutulari ---- */
    Fill(dc, x0, y, cw, 1, C_LINE);
    int sy = y + S(16), sh = S(92);
    const int NC = 6;
    int cellW = cw / NC;
    const WCHAR *labels[6] = {L"ANLIK", L"ORTALAMA", L"EN YÜKSEK", L"KARARLILIK", L"TESPİT EDİLEN MOD", L"RAPOR ARALIĞI"};
    WCHAR vals[6][32], subs[6][48];
    if (active) swprintf_s(vals[0], 32, L"%.0f", sd->lastRate); else wcscpy_s(vals[0], 32, L"—");
    wcscpy_s(subs[0], 48, L"Hz  ·  son 100 ms");
    if (st.avg > 0) swprintf_s(vals[1], 32, L"%.0f", st.avg); else wcscpy_s(vals[1], 32, L"—");
    wcscpy_s(subs[1], 48, L"Hz  ·  hareket halinde");
    if (st.peak > 0) swprintf_s(vals[2], 32, L"%.0f", st.peak); else wcscpy_s(vals[2], 32, L"—");
    wcscpy_s(subs[2], 48, L"Hz  ·  100 ms pencere");
    if (st.nSus >= 3 && st.avg > 0) swprintf_s(vals[3], 32, L"%%%d", st.stability); else wcscpy_s(vals[3], 32, L"—");
    wcscpy_s(subs[3], 48, L"hedefin ±%10 içinde");
    if (st.nominal) swprintf_s(vals[4], 32, L"%d", st.nominal);
    else if (st.nonStandard) swprintf_s(vals[4], 32, L"≈%.0f", st.nominalRaw);
    else wcscpy_s(vals[4], 32, L"—");
    wcscpy_s(subs[4], 48, st.nonStandard ? L"Hz  ·  standart dışı" : L"Hz");
    if (st.avg > 0) {
        double us = 1e6 / st.avg;
        if (us >= 1000) swprintf_s(vals[5], 32, L"%.2f", us / 1000.0), wcscpy_s(subs[5], 48, L"ms  ·  raporlar arası");
        else swprintf_s(vals[5], 32, L"%.0f", us), wcscpy_s(subs[5], 48, L"µs  ·  raporlar arası");
    } else {
        wcscpy_s(vals[5], 32, L"—");
        wcscpy_s(subs[5], 48, L"raporlar arası süre");
    }
    static const WCHAR *kbLabels[6] = {L"TUŞ OLAYI", L"KISA ARALIK", L"EN KISA ARALIK", L"AYNI RAPORDA", L"TAHMİNİ MOD", L"GÜVEN"};
    if (isKb) {
        for (int i = 0; i < 6; i++) labels[i] = kbLabels[i];
        FmtInt(vals[0], 32, ks.events);
        wcscpy_s(subs[0], 48, L"basma + bırakma");
        FmtInt(vals[1], 32, ks.nShort);
        wcscpy_s(subs[1], 48, L"< 2 ms örnek  ·  150+ ideal");
        if (ks.mode) swprintf_s(vals[2], 32, L"%.0f", ks.tmin); else wcscpy_s(vals[2], 32, L"—");
        wcscpy_s(subs[2], 48, L"µs  ·  raporlar arası");
        FmtInt(vals[3], 32, ks.same);
        wcscpy_s(subs[3], 48, L"eşzamanlı tuş olayı");
        if (ks.mode) swprintf_s(vals[4], 32, L"%d", ks.mode); else wcscpy_s(vals[4], 32, L"—");
        wcscpy_s(subs[4], 48, ks.mode && ks.conf < 2 ? L"Hz  ·  en az" : L"Hz");
        static const WCHAR *cf[3] = {L"Düşük", L"Orta", L"Yüksek"};
        wcscpy_s(vals[5], 32, ks.mode ? cf[ks.conf] : L"—");
        wcscpy_s(subs[5], 48, L"örnek sayısına göre");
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
            wcscpy_s(b, 512, L"Avucunuzu harf tuşlarının üzerine düz bastırıp kaldırın; 10–20 kez tekrarlayın. Tuş kodları kaydedilmez.");
        else if (ks.mode == 8000 && ks.conf == 2) {
            ok = 1;
            swprintf_s(b, 512, L"✓   KLAVYE 8000 Hz   —   %.0f µs aralıklı raporlar görüldü (8000 Hz'de rapor aralığı 125 µs).", ks.tmin);
        } else if (ks.conf == 2)
            swprintf_s(b, 512, L"Klavye büyük olasılıkla %d Hz'de çalışıyor (en kısa aralık %.0f µs, %d örnek).", ks.mode, ks.tmin, ks.nShort);
        else
            swprintf_s(b, 512, L"Şu ana kadar en az %d Hz görüldü — kesin sonuç için avuçla basmaya devam edin (%d / 150 örnek).", ks.mode, ks.nShort);
    } else if (!sd || st.nSus < 10) {
        wcscpy_s(b, 512, L"Ölçüm için fareyi masada hızlı ve sürekli daireler çizerek hareket ettirin (en az 2–3 saniye).");
    } else if (st.nominal == 8000 && st.stability >= 60) {
        ok = 1;
        swprintf_s(b, 512, L"✓   8000 Hz ÇALIŞIYOR   —   fareniz saniyede ~%.0f rapor gönderiyor (kararlılık %%%d).", st.avg, st.stability);
    } else if (st.nominal == 8000) {
        ok = 1;
        swprintf_s(b, 512, L"✓   8000 Hz MODU AKTİF   —   tepe %.0f Hz. Tam 8000'e yaklaşmak için daha hızlı hareket ettirin (kararlılık %%%d).", st.peak, st.stability);
    } else if (st.nominal) {
        swprintf_s(b, 512, L"Şu ana kadarki en yüksek seviye: %d Hz modu — 8000 Hz'e ulaşmadı. Daha hızlı hareket ettirin; değişmezse fare yazılımından 8000 Hz seçin.", st.nominal);
    } else {
        swprintf_s(b, 512, L"Ölçülen hız ≈ %.0f Hz, 8000 Hz'in üzerinde — olağan dışı. Sıfırlayıp (R) tekrar deneyin.", st.nominalRaw);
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

    /* ---- grafik ---- */
    Txt(dc, fLabel, C_DIM, x0, gy, cw, S(16), isKb ? L"TUŞ OLAYLARI ARASI SÜRE  ·  0–2 ms" : L"RAPOR HIZI  ·  SON 15 SANİYE",
        DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fSmall, C_DIM, x0, gy - S(2), cw, S(18),
        isKb ? L"Çubuklar polling aralığının katlarında toplanır  ·  en soldaki küme = rapor aralığı"
             : L"━  ölçülen Hz        ┄  tespit edilen mod",
        DT_RIGHT | DT_SINGLELINE, 0);
    gy += S(22);
    gh -= S(22);
    int axisW = S(48);
    int px = x0 + axisW, pw = cw - axisW, ph = gh;
    Fill(dc, px, gy, pw, ph, C_PANEL);

    if (isKb) DrawKbHistogram(dc, sd, &ks, x0, axisW, px, gy, pw, ph);
    else {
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
    if (ymax < 1200) ymax = 1200;

    /* yatay kilavuz cizgileri: standart hizlar */
    for (int i = 0; i < 7; i++) {
        double v = kStd[i];
        if (v > ymax || v < ymax / 14.0) continue;
        int yy = gy + ph - (int)(v / ymax * ph);
        Fill(dc, px, yy, pw, 1, C_GRID);
        swprintf_s(b2, 256, L"%d", kStd[i]);
        Txt(dc, fSmall, C_FAINT, x0, yy - S(9), axisW - S(8), S(18), b2, DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    }
    Txt(dc, fSmall, C_FAINT, x0, gy + ph - S(9), axisW - S(8), S(18), L"0", DT_RIGHT | DT_SINGLELINE | DT_VCENTER, 0);
    /* dikey: saniye isaretleri */
    for (int s = 0; s <= 15; s += 5) {
        int xx = px + pw - (int)((double)s * 10 / (GRAPH_N - 1) * pw);
        if (xx <= px) xx = px;
        Fill(dc, xx, gy, 1, ph, C_GRID);
        swprintf_s(b2, 256, s == 0 ? L"şimdi" : L"-%d sn", s);
        Txt(dc, fSmall, C_FAINT, xx - S(40), gy + ph + S(4), S(80), S(18), b2, DT_CENTER | DT_SINGLELINE, 0);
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
        HPEN pen = CreatePen(PS_SOLID, S(1.6) < 1 ? 1 : S(1.6), C_TEXT);
        HGDIOBJ op = SelectObject(dc, pen);
        Polyline(dc, pts, np);
        SelectObject(dc, op);
        DeleteObject(pen);
    } else {
        Txt(dc, fMid, C_FAINT, px, gy, pw, ph, L"Veri bekleniyor — fareyi hareket ettirin", DT_CENTER | DT_VCENTER | DT_SINGLELINE, 0);
    }
    if (st.nominal) {
        int yy = gy + ph - 1 - (int)(st.nominal / ymax * (ph - 2));
        for (int xx = px; xx < px + pw; xx += S(8)) Fill(dc, xx, yy, S(4), 1, C_DIM);
        swprintf_s(b2, 256, L"%d Hz", st.nominal);
        Txt(dc, fSmall, C_DIM, px + S(8), yy - S(20), S(120), S(18), b2, DT_LEFT | DT_SINGLELINE, 0);
    }
    } /* fare grafigi */
    Frame(dc, px, gy, pw, ph, C_LINE);

    /* ---- cihaz tablosu ---- */
    int ty = gy + ph + S(30);
    int colName = x0, colId = x0 + (int)(cw * 0.48), colConn = x0 + (int)(cw * 0.60), colHz = x0 + (int)(cw * 0.72),
        colTot = x0 + (int)(cw * 0.80);
    swprintf_s(b2, 256, L"%s  (%d)", isKb ? L"TESPİT EDİLEN KLAVYELER" : L"TESPİT EDİLEN FARELER", nType);
    Txt(dc, fLabel, C_DIM, colName + S(14), ty, colId - colName - S(24), S(18), b2, DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colId, ty, S(120), S(18), L"VID:PID", DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colConn, ty, S(120), S(18), L"BAĞLANTI", DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colHz, ty, S(100), S(18), isKb ? L"TAHMİN" : L"ANLIK Hz", DT_LEFT | DT_SINGLELINE, S(1));
    Txt(dc, fLabel, C_DIM, colTot, ty, x0 + cw - colTot, S(18), isKb ? L"TOPLAM OLAY" : L"TOPLAM RAPOR",
        DT_RIGHT | DT_SINGLELINE | DT_NOCLIP, 0);
    ty += S(22);
    Fill(dc, x0, ty, cw, 1, C_LINE);

    /* siralama: secili once, sonra aktivite, sonra toplam */
    int order[MAXDEV], no = 0;
    for (int i = 0; i < g_nsnap; i++)
        if (g_snap[i].type == wantType) order[no++] = i;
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
        Txt(dc, fTable, C_FAINT, colName + S(14), ty + S(2), cw, rowH, isKb ? L"Henüz klavye tespit edilmedi." : L"Henüz fare tespit edilmedi.",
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
        if (d->removed) wcscat_s(b, 512, L"  (çıkarıldı)");
        Txt(dc, isSel ? fTableB : fTable, tc, colName + S(14), ry, colId - colName - S(24), rowH, b, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        if (d->hasIds) swprintf_s(b2, 256, L"%04X:%04X", d->vid, d->pid); else wcscpy_s(b2, 256, L"—");
        Txt(dc, fTable, tc, colId, ry, colConn - colId, rowH, b2, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
        Txt(dc, fTable, tc, colConn, ry, colHz - colConn, rowH, d->conn, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
        if (isKb) {
            KbStats rk;
            ComputeKb(d, &rk);
            if (rk.mode) swprintf_s(b2, 256, rk.conf < 2 ? L"≥ %d Hz" : L"%d Hz", rk.mode); else wcscpy_s(b2, 256, L"—");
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
    const WCHAR *bgWarn = (GetForegroundWindow() != g_hwnd)
        ? (isKb ? L"Pencere arka planda — klavye ölçümü DURDU (arka planda tuş dinlenmez). Devam için pencereye tıklayın.     "
                : L"UYARI: Pencere arka planda — Windows arka plandaki uygulamaların fare girişini kısıtlayabilir, test için pencereye tıklayın.     ")
        : L"";
    if (isKb)
        swprintf_s(b, 512, L"%sTuş kodları kaydedilmez, yalnızca zaman ölçülür  ·  Klavye sadece bu sekme açıkken ve pencere öndeyken dinlenir  ·  Bu sekmede kısayollar kapalı", bgWarn);
    else
        swprintf_s(b, 512, L"%sSatıra tıklayarak cihazı kilitleyin  ·  Boşluk: duraklat  ·  R: sıfırla  ·  İstatistikler son 60 sn", bgWarn);
    Txt(dc, fSmall, bgWarn[0] ? C_TEXT : C_FAINT, x0, fy, cw, footerH - S(6), b, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, 0);
}
