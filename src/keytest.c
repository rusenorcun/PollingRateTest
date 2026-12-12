/*
 * Polling Rate Test - klavye tus testi / keyboard key test
 *
 * KLAVYE sekmesinin grafik alaninda "TUS TESTI" gorunumu. Ekranda 105 tuslu (ISO,
 * sayi tuslu) bir klavye cizilir; basili tus yesil, en az bir kez basilip birakilmis
 * tus beyaz olur. Ayni tusa KT_DBL_MS icinde ikinci kez basilmasi (tus "cift basiyor",
 * chatter) kirmizi cerceve ve sayacla isaretlenir. Ustteki seritte ozet ve son basislar
 * (cift basislarda iki basis arasi sure) listelenir.
 *
 * Gizlilik: tus kodlari yalnizca bu yapida bellekte tutulur ve ekranda gosterilir;
 * kayit / disa aktarma dosyalarina hicbir zaman yazilmaz. Yalnizca KLAVYE sekmesi acik
 * ve pencere ondeyken (hassas klavye modu) dinlenir.
 */
#include "app.h"

KeyTest g_kt;

#define KT_PAUSE 0x1FF  /* Pause / Break icin ozel kimlik (E1 dizisi) */

/* ---------------------------------------------------------------- olaylar */
/* Ham klavye olayini tus testi kimligine cevirir; 0 = yok say. */
static unsigned KeyId(const RAWKEYBOARD *k) {
    if (k->Flags & RI_KEY_E1) return KT_PAUSE;
    unsigned id = (k->MakeCode & 0xFF) | ((k->Flags & RI_KEY_E0) ? 0x100 : 0);
    if (id == 0x146) return KT_PAUSE;           /* Ctrl + Pause = Break */
    if (id == 0x145) return 0x45;               /* NumLock bazi klavyelerde E0 ile gelir */
    if (id == 0x54) return 0x137;               /* Alt + PrtSc = SysRq */
    if (id == 0x12A || id == 0x136) return 0;   /* NumLock / PrtSc'nin urettigi sahte Shift */
    if ((id & 0xFF) == 0) return 0;
    return id;
}

void KeyTestEvent(const RAWKEYBOARD *k, LONGLONG qpc, LONGLONG qpf) {
    static LONGLONG lastE1Qpc = 0;
    unsigned id = KeyId(k);
    if (id == KT_PAUSE && (k->Flags & RI_KEY_E1)) lastE1Qpc = qpc;
    else if (id == 0x45 && lastE1Qpc && (qpc - lastE1Qpc) * 1000 < qpf * 5) return; /* Pause dizisinin 2. parcasi */
    if (id == 0 || id >= KT_KEYS) return;
    KeyTest *t = &g_kt;
    if (k->Flags & RI_KEY_BREAK) {
        t->down[id] = 0;
    } else {
        if (t->down[id]) return; /* otomatik tekrar */
        t->down[id] = 1;
        t->used[id] = 1;
        if (t->presses[id] < 0xFFFF) t->presses[id]++;
        float gap = -1.0f;
        if (t->lastDown[id]) gap = (float)((double)(qpc - t->lastDown[id]) * 1000.0 / (double)qpf);
        int dbl = gap >= 0 && gap < KT_DBL_MS;
        if (dbl) {
            if (t->dbl[id] < 0xFFFF) t->dbl[id]++;
            t->totalDbl++;
        }
        t->lastDown[id] = qpc;
        t->total++;
        KtEvent *e = &t->ev[t->evHead];
        e->key = (unsigned short)id;
        e->dbl = (unsigned char)dbl;
        e->gapMs = gap;
        t->evHead = (t->evHead + 1) % KT_EV;
        if (t->evLen < KT_EV) t->evLen++;
    }
    InterlockedIncrement(&g_uiGen);
}

void KeyTestReleaseAll(void) {
    memset(g_kt.down, 0, sizeof g_kt.down);
}

void KeyTestReset(void) {
    memset(&g_kt, 0, sizeof g_kt);
    InterlockedIncrement(&g_uiGen);
}

/* ---------------------------------------------------------------- duzen */
/* Konum ve boyut ceyrek tus (0,25u) biriminde. Tam boy ISO: 22,5u x 6,5u = 90 x 26. */
typedef struct { unsigned short id; unsigned char x, y, w, h; const WCHAR *label; } KtKey;
#define K(id, x, y, lbl) {id, x, y, 4, 4, lbl}
#define KW(id, x, y, w, lbl) {id, x, y, w, 4, lbl}
#define KH(id, x, y, h, lbl) {id, x, y, 4, h, lbl}
static const KtKey kLayout[] = {
    /* satir 0 */
    K(0x01, 0, 0, L"Esc"),
    K(0x3B, 8, 0, L"F1"), K(0x3C, 12, 0, L"F2"), K(0x3D, 16, 0, L"F3"), K(0x3E, 20, 0, L"F4"),
    K(0x3F, 26, 0, L"F5"), K(0x40, 30, 0, L"F6"), K(0x41, 34, 0, L"F7"), K(0x42, 38, 0, L"F8"),
    K(0x43, 44, 0, L"F9"), K(0x44, 48, 0, L"F10"), K(0x57, 52, 0, L"F11"), K(0x58, 56, 0, L"F12"),
    K(0x137, 61, 0, L"PrtSc"), K(0x46, 65, 0, L"ScrLk"), K(KT_PAUSE, 69, 0, L"Pause"),
    /* satir 1 */
    K(0x29, 0, 6, L"`"),
    K(0x02, 4, 6, L"1"), K(0x03, 8, 6, L"2"), K(0x04, 12, 6, L"3"), K(0x05, 16, 6, L"4"), K(0x06, 20, 6, L"5"),
    K(0x07, 24, 6, L"6"), K(0x08, 28, 6, L"7"), K(0x09, 32, 6, L"8"), K(0x0A, 36, 6, L"9"), K(0x0B, 40, 6, L"0"),
    K(0x0C, 44, 6, L"-"), K(0x0D, 48, 6, L"="), KW(0x0E, 52, 6, 8, L"Backspace"),
    K(0x152, 61, 6, L"Ins"), K(0x147, 65, 6, L"Home"), K(0x149, 69, 6, L"PgUp"),
    K(0x45, 74, 6, L"Num"), K(0x135, 78, 6, L"/"), K(0x37, 82, 6, L"*"), K(0x4A, 86, 6, L"-"),
    /* satir 2 */
    KW(0x0F, 0, 10, 6, L"Tab"),
    K(0x10, 6, 10, L"Q"), K(0x11, 10, 10, L"W"), K(0x12, 14, 10, L"E"), K(0x13, 18, 10, L"R"), K(0x14, 22, 10, L"T"),
    K(0x15, 26, 10, L"Y"), K(0x16, 30, 10, L"U"), K(0x17, 34, 10, L"I"), K(0x18, 38, 10, L"O"), K(0x19, 42, 10, L"P"),
    K(0x1A, 46, 10, L"["), K(0x1B, 50, 10, L"]"), KW(0x1C, 54, 10, 6, L"Enter"),
    K(0x153, 61, 10, L"Del"), K(0x14F, 65, 10, L"End"), K(0x151, 69, 10, L"PgDn"),
    K(0x47, 74, 10, L"7"), K(0x48, 78, 10, L"8"), K(0x49, 82, 10, L"9"), KH(0x4E, 86, 10, 8, L"+"),
    /* satir 3 */
    KW(0x3A, 0, 14, 7, L"Caps"),
    K(0x1E, 7, 14, L"A"), K(0x1F, 11, 14, L"S"), K(0x20, 15, 14, L"D"), K(0x21, 19, 14, L"F"), K(0x22, 23, 14, L"G"),
    K(0x23, 27, 14, L"H"), K(0x24, 31, 14, L"J"), K(0x25, 35, 14, L"K"), K(0x26, 39, 14, L"L"), K(0x27, 43, 14, L";"),
    K(0x28, 47, 14, L"'"), K(0x2B, 51, 14, L"#"), KW(0x1C, 55, 14, 5, L""), /* ISO Enter alt parcasi */
    K(0x4B, 74, 14, L"4"), K(0x4C, 78, 14, L"5"), K(0x4D, 82, 14, L"6"),
    /* satir 4 */
    KW(0x2A, 0, 18, 5, L"Shift"), K(0x56, 5, 18, L"<"),
    K(0x2C, 9, 18, L"Z"), K(0x2D, 13, 18, L"X"), K(0x2E, 17, 18, L"C"), K(0x2F, 21, 18, L"V"), K(0x30, 25, 18, L"B"),
    K(0x31, 29, 18, L"N"), K(0x32, 33, 18, L"M"), K(0x33, 37, 18, L","), K(0x34, 41, 18, L"."), K(0x35, 45, 18, L"/"),
    KW(0x36, 49, 18, 11, L"Shift"),
    K(0x148, 65, 18, L"\x2191"),
    K(0x4F, 74, 18, L"1"), K(0x50, 78, 18, L"2"), K(0x51, 82, 18, L"3"), KH(0x11C, 86, 18, 8, L"Enter"),
    /* satir 5 */
    KW(0x1D, 0, 22, 5, L"Ctrl"), KW(0x15B, 5, 22, 5, L"Win"), KW(0x38, 10, 22, 5, L"Alt"),
    KW(0x39, 15, 22, 25, L""),
    KW(0x138, 40, 22, 5, L"AltGr"), KW(0x15C, 45, 22, 5, L"Win"), KW(0x15D, 50, 22, 5, L"Menu"), KW(0x11D, 55, 22, 5, L"Ctrl"),
    K(0x14B, 61, 22, L"\x2190"), K(0x150, 65, 22, L"\x2193"), K(0x14D, 69, 22, L"\x2192"),
    KW(0x52, 74, 22, 8, L"0"), K(0x53, 82, 22, L","),
};
#define KT_NLAYOUT ((int)(sizeof kLayout / sizeof kLayout[0]))

/* Karakter tuslarinin etiketi etkin klavye duzeninden (orn. Turkce Q: Ğ Ü Ş İ Ö Ç). */
static WCHAR g_lbl[KT_NLAYOUT][16];
static HKL g_lblHkl = (HKL)-1;

static int IsCharKey(unsigned id) {
    return (id >= 0x02 && id <= 0x0D) || (id >= 0x10 && id <= 0x1B) || (id >= 0x1E && id <= 0x29) ||
           (id >= 0x2B && id <= 0x35) || id == 0x56;
}

static void RefreshLabels(void) {
    HKL hkl = GetKeyboardLayout(0);
    if (hkl == g_lblHkl) return;
    g_lblHkl = hkl;
    for (int i = 0; i < KT_NLAYOUT; i++) {
        const KtKey *k = &kLayout[i];
        wcsncpy_s(g_lbl[i], 16, k->label, _TRUNCATE);
        if (!IsCharKey(k->id) || !k->label[0]) continue;
        WCHAR name[32];
        int n = GetKeyNameTextW((LONG)((k->id & 0xFF) << 16), name, 32);
        if (n >= 1 && n <= 2) {
            /* dile duyarli buyuk harf: Turkcede i -> İ */
            WCHAR up[8];
            int m = LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING, name, n, up, 7);
            if (m > 0) { up[m] = 0; wcsncpy_s(g_lbl[i], 16, up, _TRUNCATE); }
            else wcsncpy_s(g_lbl[i], 16, name, _TRUNCATE);
        }
    }
}

static const WCHAR *LabelOf(unsigned id) {
    for (int i = 0; i < KT_NLAYOUT; i++)
        if (kLayout[i].id == id && g_lbl[i][0]) return g_lbl[i];
    if (id == 0x39) return Tr(STR_KT_SPACE);
    return NULL;
}

/* ---------------------------------------------------------------- cizim */
static void FillR(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = {x, y, x + w, y + h};
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}

static void FrameR(HDC dc, int x, int y, int w, int h, int t, COLORREF c) {
    FillR(dc, x, y, w, t, c);
    FillR(dc, x, y + h - t, w, t, c);
    FillR(dc, x, y, t, h, c);
    FillR(dc, x + w - t, y, t, h, c);
}

/* Cerceve; ISO Enter'in alt parcasinda ust kenar cizilmez (ust parcayla birlesik). */
static void EdgeR(HDC dc, int x, int y, int w, int h, int t, COLORREF c, int openTop, int gap) {
    if (!openTop) { FrameR(dc, x, y, w, h, t, c); return; }
    FillR(dc, x, y + gap + 1, t, h - gap - 1, c);
    FillR(dc, x + w - t, y, t, h, c);
    FillR(dc, x, y + h - t, w, t, c);
}

static void TextR(HDC dc, HFONT f, COLORREF c, int x, int y, int w, int h, const WCHAR *s, UINT fmt) {
    RECT r = {x, y, x + w, y + h};
    SelectObject(dc, f);
    SetTextColor(dc, c);
    DrawTextW(dc, s, -1, &r, fmt | DT_NOPREFIX | DT_SINGLELINE);
}

static int TextW(HDC dc, HFONT f, const WCHAR *s) {
    SIZE sz;
    SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    return sz.cx;
}

#define C_HELD RGB(52, 199, 89)
#define C_DBL  RGB(255, 70, 60)

void KeyTestDraw(HDC dc, const KeyTest *kt, int x, int y, int w, int h, RECT *rcReset) {
    RefreshLabels();
    SetBkMode(dc, TRANSPARENT);
    const int pad = S(14);
    WCHAR b[256];

    /* ---- ust serit: ozet + sifirla ---- */
    int usedN = 0, totalN = 0;
    for (int i = 0; i < KT_NLAYOUT; i++) {
        if (i > 0 && kLayout[i].id == 0x1C && kLayout[i].label[0] == 0) continue; /* Enter ikinci parca */
        totalN++;
        if (kt->used[kLayout[i].id]) usedN++;
    }
    swprintf_s(b, 256, Tr(STR_KT_SUMMARY_FMT), usedN, totalN, kt->total, kt->totalDbl);
    {
        const WCHAR *rl = Tr(STR_KT_RESET);
        SelectObject(dc, fLabel);
        SetTextCharacterExtra(dc, S(1));
        SIZE sz;
        GetTextExtentPoint32W(dc, rl, (int)wcslen(rl), &sz);
        SetTextCharacterExtra(dc, 0);
        int bw = sz.cx + S(24), bh = S(26), bx = x + w - pad - bw, by = y + S(10);
        SetRect(rcReset, bx, by, bx + bw, by + bh);
        FrameR(dc, bx, by, bw, bh, 1, C_DIM);
        SetTextCharacterExtra(dc, S(1));
        TextR(dc, fLabel, C_TEXT, bx, by, bw, bh, rl, DT_CENTER | DT_VCENTER);
        SetTextCharacterExtra(dc, 0);
        TextR(dc, fTableB, kt->totalDbl ? C_DBL : C_TEXT, x + pad, by, bx - x - pad * 2, bh, b, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
    }

    /* ---- son basislar (en yeni solda) ---- */
    int cy = y + S(44), ch = S(24), cx = x + pad, cmax = x + w - pad;
    if (kt->evLen == 0) {
        TextR(dc, fSmall, C_FAINT, cx, cy, cmax - cx, ch, Tr(STR_KT_EMPTY), DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
    } else {
        for (int n = 0; n < kt->evLen; n++) {
            const KtEvent *e = &kt->ev[(kt->evHead - 1 - n + KT_EV * 2) % KT_EV];
            const WCHAR *lbl = LabelOf(e->key);
            WCHAR t[48], hex[8];
            if (!lbl) { swprintf_s(hex, 8, L"%03X", e->key); lbl = hex; }
            if (e->dbl) swprintf_s(t, 48, L"%s  %.0f ms", lbl, e->gapMs);
            else wcscpy_s(t, 48, lbl);
            int tw = TextW(dc, fTable, t) + S(16);
            if (cx + tw > cmax) break;
            if (e->dbl) {
                FillR(dc, cx, cy, tw, ch, C_DBL);
                TextR(dc, fTableB, RGB(255, 255, 255), cx, cy, tw, ch, t, DT_CENTER | DT_VCENTER);
            } else {
                FrameR(dc, cx, cy, tw, ch, 1, n == 0 ? C_DIM : C_LINE);
                TextR(dc, fTable, n == 0 ? C_TEXT : C_DIM, cx, cy, tw, ch, t, DT_CENTER | DT_VCENTER);
            }
            cx += tw + S(6);
        }
    }
    int sepY = y + S(78);
    FillR(dc, x + 1, sepY, w - 2, 1, C_LINE);

    /* ---- klavye ---- */
    int ky = sepY + S(12), kh = y + h - S(12) - ky, kw = w - pad * 2;
    if (kh < S(60)) return;
    double q = kw / 90.0;                  /* ceyrek tus -> piksel */
    if (kh / 26.0 < q) q = kh / 26.0;
    if (q > S(15)) q = S(15);              /* genis ekranda tuslar devlesmesin (1u = 60 px @96 DPI) */
    int ox = x + (w - (int)(q * 90)) / 2, oy = ky + (kh - (int)(q * 26)) / 2;
    int gap = (int)(q * 0.35);
    if (gap < 2) gap = 2;

    static HFONT fKey = NULL, fKeySmall = NULL;
    static int fKeyPx = 0;
    int px = (int)(q * 4 * 0.22);
    if (px < 9) px = 9;
    if (px > S(17)) px = S(17);
    if (!fKey || px != fKeyPx) {
        if (fKey) DeleteObject(fKey);
        if (fKeySmall) DeleteObject(fKeySmall);
        fKey = CreateFontW(-px, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fKeySmall = CreateFontW(-(px * 3 / 4 < 8 ? 8 : px * 3 / 4), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fKeyPx = px;
    }

    for (int i = 0; i < KT_NLAYOUT; i++) {
        const KtKey *k = &kLayout[i];
        int x0 = ox + (int)(k->x * q), y0 = oy + (int)(k->y * q);
        int x1 = ox + (int)((k->x + k->w) * q) - gap, y1 = oy + (int)((k->y + k->h) * q) - gap;
        int isEnterLow = (k->id == 0x1C && k->label[0] == 0);
        if (isEnterLow) y0 -= gap + 1; /* ISO Enter iki parcasini birlestir */
        int kw2 = x1 - x0, kh2 = y1 - y0;
        int held = kt->down[k->id], used = kt->used[k->id], dbl = kt->dbl[k->id];
        COLORREF fill = held ? C_HELD : used ? C_TEXT : C_FILL;
        COLORREF fg = (held || used) ? C_BG : C_DIM;
        FillR(dc, x0, y0, kw2, kh2, fill);
        if (!held && !used) EdgeR(dc, x0, y0, kw2, kh2, 1, C_LINE, isEnterLow, gap);
        if (dbl) EdgeR(dc, x0, y0, kw2, kh2, S(2) < 2 ? 2 : S(2), C_DBL, isEnterLow, gap);
        if (g_lbl[i][0]) TextR(dc, fKey, fg, x0, y0, kw2, kh2, g_lbl[i], DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
        if (dbl && !isEnterLow) {
            WCHAR c[16];
            swprintf_s(c, 16, L"\x00D7%d", (int)dbl);
            TextR(dc, fKeySmall, C_DBL, x0, y0 + S(1), kw2 - S(4), kh2 / 2, c, DT_RIGHT | DT_TOP);
        }
    }
}
