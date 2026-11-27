/*
 * Polling Rate Test - istatistik / statistics
 */
#include "app.h"

/* ======================================================================
 *  Istatistik
 * ====================================================================== */

const int kStd[7] = {125, 250, 500, 1000, 2000, 4000, 8000};

static int CmpD(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

void Chrono(const Dev *d, WinRec *out, int *n) {
    *n = d->len;
    for (int i = 0; i < d->len; i++) out[i] = d->hist[(d->head - d->len + i + HIST * 2) % HIST];
}

void ComputeStats(const Dev *d, Stats *st) {
    static WinRec w[HIST];
    static double r[HIST];
    int n;
    memset(st, 0, sizeof *st);
    Chrono(d, w, &n);
    int k = 0;
    for (int i = 1; i + 1 < n; i++) {
        if (w[i - 1].cnt > 0 && w[i].cnt > 0 && w[i + 1].cnt > 0 && w[i].ms > 0) {
            double rate = w[i].cnt * 1000.0 / w[i].ms;
            r[k++] = rate;
            if (rate > st->peak) st->peak = rate;
        }
    }
    st->nSus = k;
    if (k < 3) return;
    qsort(r, k, sizeof(double), CmpD);
    double p90 = r[(int)floor(0.9 * (k - 1))];
    st->nominalRaw = p90;
    /* Fare, ayarlandigi hizin UZERINDE rapor gonderemez (yalnizca yavas
     * harekette altinda kalabilir). Bu yuzden mod = olculen p90 degerinin
     * sigdigi en kucuk standart kademe (%12 olcum toleransi ile). */
    for (int i = 0; i < 7; i++)
        if (p90 <= kStd[i] * 1.12) { st->nominal = kStd[i]; break; }
    if (!st->nominal) st->nonStandard = 1;
    double ref = st->nominal ? st->nominal : p90;
    double sc = 0, sm = 0;
    int used = 0, inTol = 0;
    for (int i = 1; i + 1 < n; i++) {
        if (w[i - 1].cnt > 0 && w[i].cnt > 0 && w[i + 1].cnt > 0 && w[i].ms > 0) {
            double rate = w[i].cnt * 1000.0 / w[i].ms;
            if (rate >= 0.5 * ref) {
                sc += w[i].cnt;
                sm += w[i].ms;
                used++;
                if (fabs(rate - ref) <= 0.10 * ref) inTol++;
            }
        }
    }
    st->avg = sm > 0 ? sc * 1000.0 / sm : 0;
    st->stability = used ? (int)floor(100.0 * inTol / used + 0.5) : 0;
}

/* ======================================================================
 *  Klavye istatistigi
 *
 *  Klavye yalnizca tus durumu degistiginde rapor yollar; surekli akis
 *  yoktur. Ancak ayri raporlar arasindaki sure, polling araliginin
 *  (1000 Hz -> 1 ms, 8000 Hz -> 0,125 ms) altina inemez. Avucla birden cok
 *  tusa basildiginda bircok kisa aralik olusur; en kisa araliklar polling
 *  araligini verir. Sonuc bu yuzden bir alt sinir / tahmindir.
 * ====================================================================== */
static int CmpF(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

void ComputeKb(const Dev *d, KbStats *k) {
    static float s[KB_IV];
    memset(k, 0, sizeof *k);
    k->events = d->kbEvents;
    k->same = d->kbSame;
    int n = d->ivLen;
    if (n > KB_IV) n = KB_IV;
    k->n = n;
    for (int i = 0; i < n; i++) {
        s[i] = d->iv[i];
        if (s[i] < KB_HIST_US) k->nShort++;
    }
    if (k->nShort < 5) return;
    qsort(s, n, sizeof(float), CmpF);
    k->tmin = s[2];
    for (int i = 0; i < 7; i++)
        if (1e6 / kStd[i] <= k->tmin * 1.15) { k->mode = kStd[i]; break; }
    if (!k->mode) k->mode = 8000;
    if (k->mode == 8000 && k->nShort >= 10) k->conf = 2;
    else if (k->nShort >= 150) k->conf = 2;
    else if (k->nShort >= 50) k->conf = 1;
}
