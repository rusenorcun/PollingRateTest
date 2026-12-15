/*
 * Polling Rate Test - istatistik / statistics
 */
#include "app.h"

/* ======================================================================
 *  Istatistik
 * ====================================================================== */

const int kStd[7] = {125, 250, 500, 1000, 2000, 4000, 8000};
/* kumandalar: Joy-Con / Switch Pro (BT) ~60-67 Hz, DualSense / DS4 USB 250 Hz (ayarla 1000 Hz),
 * 8BitDo / bazi pro kumandalar 1000 Hz ve uzeri */
const int kPadStd[8] = {60, 125, 250, 500, 1000, 2000, 4000, 8000};

static int CmpD(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

void Chrono(const Dev *d, WinRec *out, int *n) {
    *n = d->len;
    for (int i = 0; i < d->len; i++) out[i] = d->hist[(d->head - d->len + i + HIST * 2) % HIST];
}

static void ComputeStatsEx(const Dev *d, Stats *st, int pad) {
    static WinRec w[HIST];
    static double r[HIST];
    int n;
    memset(st, 0, sizeof *st);
    Chrono(d, w, &n);

    /* Farede 1 piksellik dokunuslari elemek icin komsu pencerelerde en az 4 rapor ara;
     * kumandalarda (60 Hz BT = 6 rapor/100 ms) 1 rapor yeterlidir.
     * Ayrica Windows 11 arka planda fareyi ~125 Hz'e kisitladigi icin, on planda (!bg)
     * en az 3 surekli pencere varsa arka plan pencerelerini istatistikten haric tut. */
    const int minCnt = pad ? 1 : 4;
    int onlyFg = 0;
    if (!pad && BgMouseThrottled()) {
        int fgSus = 0;
        for (int i = 1; i + 1 < n; i++) {
            if (!w[i].bg && w[i - 1].cnt >= minCnt && w[i].cnt >= minCnt && w[i + 1].cnt >= minCnt && w[i].ms >= 50.0f)
                fgSus++;
        }
        if (fgSus >= 3) onlyFg = 1;
    }

    int k = 0;
    for (int i = 1; i + 1 < n; i++) {
        if (onlyFg && w[i].bg) continue;
        if (w[i - 1].cnt >= minCnt && w[i].cnt >= minCnt && w[i + 1].cnt >= minCnt && w[i].ms >= 50.0f) {
            double rate = w[i].cnt * 1000.0 / w[i].ms;
            r[k++] = rate;
            if (rate > st->peak) st->peak = rate;
        }
    }
    st->nSus = k;
    if (k < 3) return;
    qsort(r, k, sizeof(double), CmpD);

    if (pad) {
        /* Kumandalar (ozellikle Bluetooth'ta) standart olmayan hizlarda da
         * calisir (orn. 133 Hz) ve dusuk hizlarda 100 ms'lik pencerede az rapor
         * oldugu icin pencere degerleri +/-1 rapor oynar. Bu yuzden ust yari
         * pencerelerin toplam ortalamasi kullanilir ve buna en yakin standart
         * kademe, yalnizca %15 icindeyse kabul edilir. */
        double p90 = r[(int)floor(0.9 * (k - 1))];
        st->nominalRaw = p90;
        double p50 = r[(k - 1) / 2], c = 0, m = 0;
        for (int i = 1; i + 1 < n; i++)
            if (w[i - 1].cnt >= minCnt && w[i].cnt >= minCnt && w[i + 1].cnt >= minCnt && w[i].ms >= 50.0f &&
                w[i].cnt * 1000.0 / w[i].ms >= p50) { c += w[i].cnt; m += w[i].ms; }
        if (m > 0) st->nominalRaw = c * 1000.0 / m;
        double best = 1e9;
        for (int i = 0; i < 8; i++) {
            double dev = fabs(st->nominalRaw - kPadStd[i]) / kPadStd[i];
            if (dev <= 0.15 && dev < best) { best = dev; st->nominal = kPadStd[i]; }
        }
    } else {
        /* Fare ayarlandigi hizin UZERINDE surekli rapor gonderemez, ancak 60 sn'lik
         * gecmiste arayuzde yapilan yavas imlec hareketleri p90 yuzdeligini asagi
         * cekip 8000 Hz fareyi 2000/4000 Hz gibi gosterebilir. Bu yuzden tekil 1-2
         * pencerelik olasi kuyruk sicramasini eleyip en az 3 bagimsiz 100 ms pencereyle
         * dogrulanan ust hiz degeri (r[k - 1 - skip]) esas alinir. */
        int skip = (k >= 8) ? 2 : 1;
        double topSus = r[k - 1 - skip];
        st->nominalRaw = topSus;
        for (int i = 0; i < 7; i++)
            if (topSus <= kStd[i] * 1.12) { st->nominal = kStd[i]; break; }
        if (st->nominal && d->usbMaxHz > 0 && st->nominal > d->usbMaxHz) {
            int capped = 0;
            for (int i = 0; i < 7; i++)
                if (kStd[i] <= d->usbMaxHz) capped = kStd[i];
            if (capped > 0) st->nominal = capped;
        }
    }
    if (!st->nominal) st->nonStandard = 1;
    double ref = st->nominal ? st->nominal : st->nominalRaw;

    /* 4000/8000 Hz'de daire cizerken elin yon degistirdigi kisa yavaslamalar
     * sensor doygunlugunu gecici dusurur (< 0.75 * ref). Yeterli sayida tam hizli
     * pencere (>= 5) varsa ortalama ve kararliligi bu doygun pencerelerde olc;
     * gercekten paket kaciran (6000-7100 Hz bandinda kalan) sistemlerde ise bu
     * pencereler yine hesaba girerek dusuk kararliligi durustce gosterir. */
    double activeFloor = 0.50 * ref;
    if (!pad && ref >= 4000.0) {
        int nFast = 0;
        for (int i = 0; i < k; i++)
            if (r[i] >= 0.75 * ref) nFast++;
        if (nFast >= 5) activeFloor = 0.75 * ref;
    }

    double sc = 0, sm = 0;
    int used = 0, inTol = 0;
    for (int i = 1; i + 1 < n; i++) {
        if (onlyFg && w[i].bg) continue;
        if (w[i - 1].cnt >= minCnt && w[i].cnt >= minCnt && w[i + 1].cnt >= minCnt && w[i].ms >= 50.0f) {
            double rate = w[i].cnt * 1000.0 / w[i].ms;
            if (rate >= activeFloor) {
                sc += w[i].cnt;
                sm += w[i].ms;
                used++;
                double tol = 0.10 * ref;
                if (pad && 1500.0 / w[i].ms > tol) tol = 1500.0 / w[i].ms; /* +/-1,5 rapor nicemleme payi */
                if (fabs(rate - ref) <= tol) inTol++;
            }
        }
    }
    st->avg = sm > 0 ? sc * 1000.0 / sm : 0;
    st->stability = used ? (int)floor(100.0 * inTol / used + 0.5) : 0;
}

void ComputeStats(const Dev *d, Stats *st) { ComputeStatsEx(d, st, 0); }
void ComputeStatsPad(const Dev *d, Stats *st) { ComputeStatsEx(d, st, 1); }

/* ======================================================================
 *  Klavye istatistigi
 *
 *  Klavye yalnizca tus durumu degistiginde rapor yollar; surekli akis
 *  yoktur. Avucla birden cok tusa basildiginda ardisik polling
 *  dongulerinde raporlar gelir ve olaylar arasi sureler polling araliginin
 *  katlarinda (P, 2P, 3P ...) kumelenir.
 *
 *  Zaman damgasi raporun bilgisayara ulastigi an degil, uygulamanin onu
 *  isledigi andir. Windows bazen iki raporu birlikte teslim eder (USB kesme
 *  gruplama, is parcacigi zamanlamasi); o zaman aralarindaki sure gercekte
 *  oldugundan kisa gorunur. Bu yuzden "en kisa aralik" guvenilir degildir:
 *  1000 Hz bir klavyede birkac sikismis aralik onu 4000 Hz gibi gosterir.
 *
 *  Yontem (kume yogunlugu): her standart hiz icin donemin +/-%20'si icinde
 *  kalan aralik sayilir ve pencere genisligine bolunerek yogunluga cevrilir.
 *  Gercek polling araligi yogun bir kume olusturur; sikismis araliklar
 *  seyrek kalir. Sonuc: en yogun pencerenin en az yarisi kadar yogun ve
 *  yeterince dolu olan EN HIZLI kademe. (Simulasyonda 1800 senaryoda
 *  ~%98 dogru, fazla tahmin ~%0,1; yanilma yonu dusuk tahmin, ekranda "en az".)
 * ====================================================================== */
static int CmpF(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

static int CountRange(const float *s, int n, double lo, double hi, int *aOut, int *bOut) {
    int l = 0, r = n;
    while (l < r) { int m = (l + r) >> 1; if (s[m] < lo) l = m + 1; else r = m; }
    int a = l;
    r = n;
    while (l < r) { int m = (l + r) >> 1; if (s[m] < hi) l = m + 1; else r = m; }
    if (aOut) *aOut = a;
    if (bOut) *bOut = l;
    return l - a;
}

static double MedianRange(const float *s, int a, int b) {
    int c = b - a;
    if (c <= 0) return 0;
    return (c & 1) ? s[a + c / 2] : 0.5 * (s[a + c / 2 - 1] + s[a + c / 2]);
}

void ComputeKb(const Dev *d, const float *iv, KbStats *k) {
    static float s[KB_IV];
    memset(k, 0, sizeof *k);
    k->events = d->kbEvents;
    k->same = d->kbSame;
    if (!iv) return;
    int n = d->ivLen;
    if (n > KB_IV) n = KB_IV;
    k->n = n;
    for (int i = 0; i < n; i++) {
        s[i] = iv[i];
        if (s[i] < KB_HIST_US) k->nShort++;
    }
    if (n < 5) return;
    qsort(s, n, sizeof(float), CmpF);

    int maxTier = 6;
    if (d->usbMaxHz > 0) {
        maxTier = 0;
        for (int i = 0; i < 7; i++)
            if (kStd[i] <= d->usbMaxHz) maxTier = i;
    }

    if (n >= 15) {
        int fi = n / 50;
        if (fi < 1) fi = 1;
        k->floorUs = s[fi];
    }
    /* Windows teslim tabani (orn. WH_KEYBOARD_LL kancasi ~200-550 us):
     * en kisa araliklar 145..580 us arasinda bir tabana dayaniyorsa, Windows
     * ayni anda veya cok yakin gelen tuslari bu sureyle serilestiriyordur. */
    int hasFloor = (k->floorUs >= 145.0 && k->floorUs <= 580.0);
    double clearUs = hasFloor ? (k->floorUs * 1.32 + 45.0) : 0.0;

    int a[7], b[7], c1[7], cHarm[7], cOdd[7], onFloor[7];
    double c1Eff[7], score[7];
    for (int i = 0; i < 7; i++) {
        double P = 1e6 / kStd[i];
        double tol = 0.18 * P;
        if (tol > 180.0) tol = 180.0;
        if (tol < 24.0) tol = 24.0;
        c1[i] = CountRange(s, n, P - tol, P + tol, &a[i], &b[i]);
        int odd = 0, harm = 0;
        int maxM = (i == 6) ? 19 : 9;
        for (int m = 2; m <= maxM; m++) {
            double center = m * P;
            if (center > 9500.0) break;
            double htol = tol;
            if (htol > 0.15 * P) htol = 0.15 * P;
            int cnt = CountRange(s, n, center - htol, center + htol, NULL, NULL);
            harm += cnt;
            if ((m & 1) && center - htol >= clearUs) odd += cnt;
        }
        cHarm[i] = harm;
        cOdd[i] = odd;
        onFloor[i] = (hasFloor && P >= k->floorUs * 0.78 && P <= k->floorUs * 1.38);
        c1Eff[i] = (double)c1[i];
        if (onFloor[i]) {
            /* 1P penceresi teslim tabaniyla cakistigi icin c1[i] gecikmis eszamanli
             * tuslarla sismistir; yalnizca kuyruksuz tek katlari (3P, 5P, 7P) kadar guvenilirdir. */
            c1Eff[i] = cOdd[i] * 1.2;
        }
        double w = (i >= 5) ? 2.2 : (i == 4) ? 1.4 : 1.0;
        score[i] = (c1Eff[i] + 0.70 * cOdd[i] + 0.25 * (cHarm[i] - cOdd[i])) * w;
    }

    int chosen = -1;
    double bestScore = 0;
    for (int i = 0; i <= maxTier; i++)
        if (score[i] > bestScore) bestScore = score[i];
    if (bestScore <= 0) return;

    for (int i = maxTier; i >= 0; i--) {
        double effSup = c1Eff[i] + cOdd[i];
        int minReq = (i >= 5) ? 3 : 4;
        if (!onFloor[i] && c1[i] < 2 && !(i >= 5 && hasFloor && cOdd[i] >= 4)) continue;
        if (onFloor[i] && cOdd[i] < 3) continue;
        if (effSup < minReq) continue;
        if (score[i] < 0.55 * bestScore) continue;
        chosen = i;
        break;
    }
    if (chosen < 0) {
        for (int i = 0; i <= maxTier; i++)
            if (score[i] == bestScore) { chosen = i; break; }
    }
    if (chosen < 0) return;

    /* Teslim tabani (hasFloor) yuzunden < floorUs bolgesi kapanmissa:
     * Kuyruksuz bolgede [qLo .. 3200 us] orneklerin 1000 us, 500 us ve 250 us
     * izgaralarina ne kadar uyduguna bakilarak gercek 1000/2000/4000/8000 Hz ayirt edilir. */
    int resolvedByGrid = 0;
    if (maxTier >= 4 && hasFloor) {
        double qLo = clearUs > 580.0 ? clearUs : 580.0;
        int nQ = CountRange(s, n, qLo, 3200.0, NULL, NULL);
        if (nQ >= 10) {
            int g1000 = 0, g500 = 0, g250 = 0;
            for (int m = 1; m <= 3; m++) {
                double c = m * 1000.0;
                if (c - 130.0 >= qLo && c + 130.0 <= 3330.0)
                    g1000 += CountRange(s, n, c - 130.0, c + 130.0, NULL, NULL);
            }
            for (int m = 1; m <= 6; m++) {
                double c = m * 500.0;
                if (c - 80.0 >= qLo && c + 80.0 <= 3280.0)
                    g500 += CountRange(s, n, c - 80.0, c + 80.0, NULL, NULL);
            }
            for (int m = 2; m <= 12; m++) {
                double c = m * 250.0;
                if (c - 42.0 >= qLo && c + 42.0 <= 3242.0)
                    g250 += CountRange(s, n, c - 42.0, c + 42.0, NULL, NULL);
            }
            double f1000 = (double)g1000 / nQ;
            double f500 = (double)g500 / nQ;
            double f250 = (double)g250 / nQ;
            resolvedByGrid = 1;
            if (f500 < 0.46 && maxTier >= 5) {
                if (maxTier == 6 && (f250 < 0.48 || cOdd[6] >= cOdd[5])) chosen = 6;
                else chosen = 5;
            } else if (chosen == 4 && f1000 >= 0.52 && (g500 - g1000) * 3 < g1000) {
                chosen = 3;
            }
        }
    }

    k->mode = kStd[chosen];
    /* USB siniri: verilerde siniri asan (daha kisa) araliklardan olusan bir kume de var,
     * ama baglanti (orn. Full-Speed = en fazla 1000 Hz) buna izin vermez; o kisa araliklar
     * Windows'un tus olaylarini gec / toplu iletmesinden kaynaklanir. Sonuc sinira indirildi. */
    if (d->usbMaxHz > 0 && maxTier < 6 && chosen == maxTier)
        for (int i = maxTier + 1; i < 7; i++)
            if (c1[i] + cOdd[i] >= ((i >= 5) ? 3 : 4)) { k->capped = 1; break; }
    int effCluster = c1[chosen] + (cOdd[chosen] * 2 + cHarm[chosen]) / 3;
    if (chosen >= 5 && c1[chosen] < 3 && hasFloor)
        effCluster = cOdd[chosen] + cHarm[chosen];
    k->nCluster = effCluster > c1[chosen] ? effCluster : c1[chosen];
    if (c1[chosen] >= 2 && !(hasFloor && 1e6 / k->mode < k->floorUs * 0.85))
        k->interval = MedianRange(s, a[chosen], b[chosen]);
    else
        k->interval = 1e6 / k->mode;

    if (k->nCluster >= 10 && n >= 20) k->conf = 2;
    else if (k->nCluster >= 5 && n >= 10) k->conf = 1;

    if (hasFloor && !resolvedByGrid && chosen < maxTier && 1e6 / k->mode <= k->floorUs * 1.30)
        k->atFloor = 1;
}

/* ======================================================================
 *  Fare / kumanda okuma araligi dagilimi (jitter)
 *  iv: okuma basina ortalama rapor araligi (us), input.c JitFlush.
 * ====================================================================== */
static double Pct(const float *s, int n, double q) {
    if (n <= 0) return 0;
    double pos = q * (n - 1);
    int a = (int)floor(pos);
    if (a >= n - 1) return s[n - 1];
    double f = pos - a;
    return s[a] * (1.0 - f) + s[a + 1] * f;
}

void ComputeJitter(const float *iv, int n, JitStats *j) {
    static float s[JIT_N];
    memset(j, 0, sizeof *j);
    if (!iv || n <= 0) return;
    if (n > JIT_N) n = JIT_N;
    double sum = 0;
    for (int i = 0; i < n; i++) { s[i] = iv[i]; sum += iv[i]; }
    qsort(s, n, sizeof(float), CmpF);
    j->n = n;
    j->mean = sum / n;
    double v = 0;
    for (int i = 0; i < n; i++) { double d = s[i] - j->mean; v += d * d; }
    j->sd = n > 1 ? sqrt(v / (n - 1)) : 0;
    j->p1 = Pct(s, n, 0.01);
    j->p5 = Pct(s, n, 0.05);
    j->p50 = Pct(s, n, 0.50);
    j->p95 = Pct(s, n, 0.95);
    j->p99 = Pct(s, n, 0.99);
    j->minv = s[0];
    j->maxv = s[n - 1];
}

/* ======================================================================
 *  Eksik rapor tahmini
 *  Surekli hareket pencerelerinde (ComputeStatsEx ile ayni suzgec) beklenen rapor
 *  sayisi = tespit edilen mod x pencere suresi. Beklenenden az gelen her pencerenin
 *  acigi toplanir. Fare yalnizca hareket varken rapor yollar: el yavasladiginda da
 *  rapor azalir, bu yuzden sonuc bir UST SINIRDIR (gercek kayip bundan az olabilir).
 * ====================================================================== */
void ComputeMissed(const Dev *d, const Stats *st, int pad, MissStats *m) {
    static WinRec w[HIST];
    int n;
    memset(m, 0, sizeof *m);
    if (!d || !st || !st->nominal || st->nSus < 3) return;
    Chrono(d, w, &n);
    const int minCnt = pad ? 1 : 4;
    const double floorRate = 0.5 * st->nominal; /* bundan yavas pencere = el durdu, kayip degil */
    for (int i = 1; i + 1 < n; i++) {
        if (!(w[i - 1].cnt >= minCnt && w[i].cnt >= minCnt && w[i + 1].cnt >= minCnt && w[i].ms >= 50.0f)) continue;
        double rate = w[i].cnt * 1000.0 / w[i].ms;
        if (rate < floorRate) continue;
        double exp = st->nominal * w[i].ms / 1000.0;
        m->expected += exp;
        m->counted += w[i].cnt;
        if (w[i].cnt < exp) m->missed += exp - w[i].cnt;
    }
    if (m->expected > 0) {
        m->valid = 1;
        m->pct = 100.0 * m->missed / m->expected;
    }
}
