/*
 * Polling Rate Test - arayuz metinleri / UI strings
 *
 * Her satir: X(kimlik, English, Türkçe)
 * Yeni dil eklemek icin: her satira bir sutun ekleyin, lang.c'deki
 * tabloya ve AppLang enum'una yeni dili ekleyin.
 * Bicim dizgilerinde (%d, %s, %.0f ...) belirtec sirasi tum dillerde ayni olmalidir.
 */
#ifndef POLLRATE_LANG_H
#define POLLRATE_LANG_H

#define APP_STRINGS(X) \
    /* ---- genel ---- */ \
    X(STR_THOUSANDS_SEP, L",", L".") \
    /* ---- ust bar ---- */ \
    X(STR_TAB_MOUSE, L"MOUSE", L"FARE") \
    X(STR_TAB_KB, L"KEYBOARD", L"KLAVYE") \
    X(STR_BTN_RESET, L"RESET", L"SIFIRLA") \
    X(STR_BTN_RESET_KEY, L"RESET  (R)", L"SIFIRLA  (R)") \
    X(STR_BTN_RESUME, L"RESUME", L"DEVAM") \
    X(STR_BTN_RESUME_KEY, L"RESUME  (SPACE)", L"DEVAM  (BOŞLUK)") \
    X(STR_BTN_PAUSE, L"PAUSE", L"DURAKLAT") \
    X(STR_BTN_PAUSE_KEY, L"PAUSE  (SPACE)", L"DURAKLAT  (BOŞLUK)") \
    X(STR_BTN_AUTO, L"AUTO SELECT", L"OTOMATİK SEÇİM") \
    /* ---- cihaz basligi ---- */ \
    X(STR_LBL_KB_LOCKED, L"SELECTED KEYBOARD (LOCKED)", L"SEÇİLİ KLAVYE (KİLİTLİ)") \
    X(STR_LBL_KB_DETECTED, L"DETECTED KEYBOARD", L"ALGILANAN KLAVYE") \
    X(STR_LBL_MOUSE_LOCKED, L"SELECTED MOUSE (LOCKED)", L"SEÇİLİ FARE (KİLİTLİ)") \
    X(STR_LBL_MOUSE_DETECTED, L"DETECTED MOUSE", L"ALGILANAN FARE") \
    X(STR_NO_IDS, L"No VID / PID", L"VID / PID yok") \
    X(STR_KEYS_NOT_LOGGED, L"key codes are not recorded", L"tuş kodları kaydedilmez") \
    X(STR_BUTTONS_FMT, L"%d buttons", L"%d tuş") \
    X(STR_BUTTONS_UNKNOWN, L"buttons ?", L"tuş sayısı ?") \
    X(STR_DEVLINE_FMT, L"Manufacturer: %s     ·     %s     ·     Connection: %s     ·     %s%s", \
                       L"Üretici: %s     ·     %s     ·     Bağlantı: %s     ·     %s%s") \
    X(STR_DISCONNECTED, L"     ·     DISCONNECTED", L"     ·     BAĞLANTI KESİLDİ") \
    X(STR_NO_KB, L"No keyboard found", L"Klavye bulunamadı") \
    X(STR_NO_MOUSE, L"No mouse found", L"Fare bulunamadı") \
    X(STR_HINT_KB, L"Connect a keyboard and press some keys.", L"Bir klavye bağlayın ve tuşlara basın.") \
    X(STR_HINT_MOUSE, L"Connect a mouse and move it.", L"Bir fare bağlayın ve hareket ettirin.") \
    /* ---- fare istatistik kutulari ---- */ \
    X(STR_M_CURRENT, L"CURRENT", L"ANLIK") \
    X(STR_M_AVERAGE, L"AVERAGE", L"ORTALAMA") \
    X(STR_M_PEAK, L"PEAK", L"EN YÜKSEK") \
    X(STR_M_STABILITY, L"STABILITY", L"KARARLILIK") \
    X(STR_M_MODE, L"DETECTED MODE", L"TESPİT EDİLEN MOD") \
    X(STR_M_INTERVAL, L"REPORT INTERVAL", L"RAPOR ARALIĞI") \
    X(STR_SUB_LAST100, L"Hz  ·  last 100 ms", L"Hz  ·  son 100 ms") \
    X(STR_SUB_MOVING, L"Hz  ·  while moving", L"Hz  ·  hareket halinde") \
    X(STR_SUB_WINDOW, L"Hz  ·  100 ms window", L"Hz  ·  100 ms pencere") \
    X(STR_STAB_FMT, L"%d%%", L"%%%d") \
    X(STR_SUB_STAB, L"within ±10% of target", L"hedefin ±%10 içinde") \
    X(STR_SUB_NONSTD, L"Hz  ·  non-standard", L"Hz  ·  standart dışı") \
    X(STR_SUB_MS_BETWEEN, L"ms  ·  between reports", L"ms  ·  raporlar arası") \
    X(STR_SUB_US_BETWEEN, L"µs  ·  between reports", L"µs  ·  raporlar arası") \
    X(STR_SUB_INTERVAL, L"time between reports", L"raporlar arası süre") \
    /* ---- klavye istatistik kutulari ---- */ \
    X(STR_K_EVENTS, L"KEY EVENTS", L"TUŞ OLAYI") \
    X(STR_K_SHORT, L"SHORT INTERVALS", L"KISA ARALIK") \
    X(STR_K_SHORTEST, L"SHORTEST INTERVAL", L"EN KISA ARALIK") \
    X(STR_K_SAME, L"SAME REPORT", L"AYNI RAPORDA") \
    X(STR_K_MODE, L"ESTIMATED MODE", L"TAHMİNİ MOD") \
    X(STR_K_CONF, L"CONFIDENCE", L"GÜVEN") \
    X(STR_SUB_PRESS_RELEASE, L"press + release", L"basma + bırakma") \
    X(STR_SUB_SHORT, L"< 2 ms samples  ·  150+ ideal", L"< 2 ms örnek  ·  150+ ideal") \
    X(STR_SUB_SAME, L"simultaneous key events", L"eşzamanlı tuş olayı") \
    X(STR_SUB_ATLEAST, L"Hz  ·  at least", L"Hz  ·  en az") \
    X(STR_CONF_LOW, L"Low", L"Düşük") \
    X(STR_CONF_MID, L"Medium", L"Orta") \
    X(STR_CONF_HIGH, L"High", L"Yüksek") \
    X(STR_SUB_CONF, L"based on sample count", L"örnek sayısına göre") \
    /* ---- karar seridi ---- */ \
    X(STR_V_KB_HINT, L"Press your palm flat on the letter keys and lift it; repeat 10–20 times. Key codes are not recorded.", \
                     L"Avucunuzu harf tuşlarının üzerine düz bastırıp kaldırın; 10–20 kez tekrarlayın. Tuş kodları kaydedilmez.") \
    X(STR_V_KB_8K_FMT, L"✓   KEYBOARD 8000 Hz   —   reports %.0f µs apart were seen (report interval at 8000 Hz is 125 µs).", \
                       L"✓   KLAVYE 8000 Hz   —   %.0f µs aralıklı raporlar görüldü (8000 Hz'de rapor aralığı 125 µs).") \
    X(STR_V_KB_LIKELY_FMT, L"The keyboard is most likely running at %d Hz (shortest interval %.0f µs, %d samples).", \
                           L"Klavye büyük olasılıkla %d Hz'de çalışıyor (en kısa aralık %.0f µs, %d örnek).") \
    X(STR_V_KB_ATLEAST_FMT, L"At least %d Hz seen so far — keep pressing with your palm for a definite result (%d / 150 samples).", \
                            L"Şu ana kadar en az %d Hz görüldü — kesin sonuç için avuçla basmaya devam edin (%d / 150 örnek).") \
    X(STR_V_MOUSE_HINT, L"To measure, move the mouse quickly in continuous circles on the desk (at least 2–3 seconds).", \
                        L"Ölçüm için fareyi masada hızlı ve sürekli daireler çizerek hareket ettirin (en az 2–3 saniye).") \
    X(STR_V_8K_OK_FMT, L"✓   8000 Hz WORKING   —   your mouse is sending ~%.0f reports per second (stability %d%%).", \
                       L"✓   8000 Hz ÇALIŞIYOR   —   fareniz saniyede ~%.0f rapor gönderiyor (kararlılık %%%d).") \
    X(STR_V_8K_ACTIVE_FMT, L"✓   8000 Hz MODE ACTIVE   —   peak %.0f Hz. Move faster to get closer to a full 8000 (stability %d%%).", \
                           L"✓   8000 Hz MODU AKTİF   —   tepe %.0f Hz. Tam 8000'e yaklaşmak için daha hızlı hareket ettirin (kararlılık %%%d).") \
    X(STR_V_LOWER_FMT, L"Highest level so far: %d Hz mode — 8000 Hz not reached. Move faster; if it does not change, select 8000 Hz in the mouse software.", \
                       L"Şu ana kadarki en yüksek seviye: %d Hz modu — 8000 Hz'e ulaşmadı. Daha hızlı hareket ettirin; değişmezse fare yazılımından 8000 Hz seçin.") \
    X(STR_V_ABOVE_FMT, L"Measured rate ≈ %.0f Hz, above 8000 Hz — unusual. Reset (R) and try again.", \
                       L"Ölçülen hız ≈ %.0f Hz, 8000 Hz'in üzerinde — olağan dışı. Sıfırlayıp (R) tekrar deneyin.") \
    /* ---- grafik ---- */ \
    X(STR_G_KB_TITLE, L"TIME BETWEEN KEY EVENTS  ·  0–2 ms", L"TUŞ OLAYLARI ARASI SÜRE  ·  0–2 ms") \
    X(STR_G_MOUSE_TITLE, L"REPORT RATE  ·  LAST 15 SECONDS", L"RAPOR HIZI  ·  SON 15 SANİYE") \
    X(STR_G_KB_LEGEND, L"Bars cluster at multiples of the polling interval  ·  leftmost cluster = report interval", \
                       L"Çubuklar polling aralığının katlarında toplanır  ·  en soldaki küme = rapor aralığı") \
    X(STR_G_MOUSE_LEGEND, L"━  measured Hz        ┄  detected mode", L"━  ölçülen Hz        ┄  tespit edilen mod") \
    X(STR_G_NOW, L"now", L"şimdi") \
    X(STR_G_SEC_FMT, L"-%d s", L"-%d sn") \
    X(STR_G_SHORTEST_FMT, L"shortest %.0f µs", L"en kısa %.0f µs") \
    X(STR_G_WAIT_KB, L"Waiting for data — press your palm on the letter keys and lift it", \
                     L"Veri bekleniyor — avucunuzu harf tuşlarına bastırıp kaldırın") \
    X(STR_G_WAIT_MOUSE, L"Waiting for data — move the mouse", L"Veri bekleniyor — fareyi hareket ettirin") \
    /* ---- cihaz tablosu ---- */ \
    X(STR_T_KBS, L"DETECTED KEYBOARDS", L"TESPİT EDİLEN KLAVYELER") \
    X(STR_T_MICE, L"DETECTED MICE", L"TESPİT EDİLEN FARELER") \
    X(STR_T_CONN, L"CONNECTION", L"BAĞLANTI") \
    X(STR_T_ESTIMATE, L"ESTIMATE", L"TAHMİN") \
    X(STR_T_NOW_HZ, L"CURRENT Hz", L"ANLIK Hz") \
    X(STR_T_TOTAL_EVENTS, L"TOTAL EVENTS", L"TOPLAM OLAY") \
    X(STR_T_TOTAL_REPORTS, L"TOTAL REPORTS", L"TOPLAM RAPOR") \
    X(STR_T_NONE_KB, L"No keyboard detected yet.", L"Henüz klavye tespit edilmedi.") \
    X(STR_T_NONE_MOUSE, L"No mouse detected yet.", L"Henüz fare tespit edilmedi.") \
    X(STR_T_REMOVED, L"  (removed)", L"  (çıkarıldı)") \
    /* ---- alt bilgi ---- */ \
    X(STR_F_BG_KB, L"Window is in the background — keyboard measurement STOPPED (keys are not captured in the background). Click the window to continue.     ", \
                   L"Pencere arka planda — klavye ölçümü DURDU (arka planda tuş dinlenmez). Devam için pencereye tıklayın.     ") \
    X(STR_F_BG_MOUSE, L"WARNING: Window is in the background — Windows may throttle mouse input to background apps, click the window to test.     ", \
                      L"UYARI: Pencere arka planda — Windows arka plandaki uygulamaların fare girişini kısıtlayabilir, test için pencereye tıklayın.     ") \
    X(STR_F_KB_FMT, L"%sKey codes are not recorded, only timing is measured  ·  The keyboard is captured only while this tab is open and the window is in front  ·  Shortcuts are disabled on this tab", \
                    L"%sTuş kodları kaydedilmez, yalnızca zaman ölçülür  ·  Klavye sadece bu sekme açıkken ve pencere öndeyken dinlenir  ·  Bu sekmede kısayollar kapalı") \
    X(STR_F_MOUSE_FMT, L"%sClick a row to lock the device  ·  Space: pause  ·  R: reset  ·  Statistics cover the last 60 s", \
                       L"%sSatıra tıklayarak cihazı kilitleyin  ·  Boşluk: duraklat  ·  R: sıfırla  ·  İstatistikler son 60 sn") \
    /* ---- cihaz tespiti (devinfo.c) ---- */ \
    X(STR_D_VIRTUAL_NAME, L"Virtual / software input", L"Sanal / yazılımsal giriş") \
    X(STR_D_CONN_VIRTUAL, L"Virtual", L"Sanal") \
    X(STR_D_UNKNOWN_MFG, L"Unknown manufacturer", L"Bilinmeyen üretici") \
    X(STR_D_CONN_RDP, L"Remote desktop", L"Uzak masaüstü") \
    X(STR_D_CONN_PS2, L"PS/2 / internal", L"PS/2 / dahili") \
    X(STR_D_CONN_OTHER, L"Other", L"Diğer") \
    X(STR_D_KIND_KB, L"keyboard", L"klavye") \
    X(STR_D_KIND_MOUSE, L"mouse", L"fare") \
    X(STR_D_RDP_FMT, L"Remote desktop %s", L"Uzak masaüstü %s") \
    X(STR_D_INTERNAL_KB, L"Internal / PS/2 keyboard", L"Dahili / PS/2 klavye") \
    X(STR_D_UNKNOWN_FMT, L"Unknown %s", L"Bilinmeyen %s")

#define APP_STR_ENUM(id, en, tr) id,
typedef enum { APP_STRINGS(APP_STR_ENUM) STR_COUNT } StrId;
#undef APP_STR_ENUM

typedef enum { APPLANG_EN = 0, APPLANG_TR, APPLANG_COUNT } AppLang;

extern AppLang g_lang;
void InitLang(void);              /* Windows arayuz dilinden secer: tr -> Turkce, digerleri -> Ingilizce */
const WCHAR *Tr(StrId id);

#endif
