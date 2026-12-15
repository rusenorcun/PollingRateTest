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
    X(STR_DECIMAL_SEP, L".", L",") \
    /* ---- ust bar ---- */ \
    X(STR_TAB_MOUSE, L"MOUSE", L"FARE") \
    X(STR_TAB_KB, L"KEYBOARD", L"KLAVYE") \
    X(STR_TAB_PAD, L"GAMEPAD", L"KUMANDA") \
    X(STR_BTN_RESET, L"RESET", L"SIFIRLA") \
    X(STR_BTN_RESET_KEY, L"RESET  (R)", L"SIFIRLA  (R)") \
    X(STR_BTN_RESUME, L"RESUME", L"DEVAM") \
    X(STR_BTN_RESUME_KEY, L"RESUME  (SPACE)", L"DEVAM  (BOŞLUK)") \
    X(STR_BTN_PAUSE, L"PAUSE", L"DURAKLAT") \
    X(STR_BTN_PAUSE_KEY, L"PAUSE  (SPACE)", L"DURAKLAT  (BOŞLUK)") \
    X(STR_BTN_AUTO, L"AUTO SELECT", L"OTOMATİK SEÇİM") \
    X(STR_BTN_COPY, L"COPY", L"KOPYALA") \
    X(STR_BTN_COPY_KEY, L"COPY  (C)", L"KOPYALA  (C)") \
    X(STR_BTN_EXPORT, L"EXPORT", L"DIŞA AKTAR") \
    X(STR_BTN_EXPORT_KEY, L"EXPORT  (E)", L"DIŞA AKTAR  (E)") \
    X(STR_TAB_SETTINGS, L"SETTINGS", L"AYARLAR") \
    X(STR_BTN_LOG_ON_FMT, L"●  RECORDING  %d:%02d:%02d", L"●  KAYITTA  %d:%02d:%02d") \
    /* ---- grafik gorunum secici ---- */ \
    X(STR_SEG_RATE, L"REPORT RATE  ·  J", L"RAPOR HIZI  ·  J") \
    X(STR_SEG_JIT, L"INTERVALS  ·  J", L"ARALIKLAR  ·  J") \
    X(STR_SEG_TRAIL, L"TRAIL TEST  ·  T", L"İZ TESTİ  ·  T") \
    X(STR_SEG_KB_HIST, L"INTERVAL HISTOGRAM", L"ARALIK HİSTOGRAMI") \
    X(STR_SEG_KB_KEYS, L"KEY TEST", L"TUŞ TESTİ") \
    /* ---- iz testi ---- */ \
    X(STR_TRAIL_HINT, L"Move the mouse over this area  ·  every report leaves a dot that fades over 2.5 s",                       L"Fareyi bu alanda hareket ettirin  ·  her rapor 2,5 sn'de sönen bir nokta bırakır") \
    X(STR_TRAIL_STATS_FMT, L"%s reports in the trail  ·  %s Hz  ·  largest step %s counts  ·  jumps %d",                            L"İzde %s rapor  ·  %s Hz  ·  en büyük adım %s sayım  ·  sıçrama %d") \
    X(STR_TRAIL_LEGEND, L"Even chain = healthy  ·  red = a report that moved over 2.5× the recent average (skipped / merged report or sensor jump)",                         L"Eşit aralıklı zincir = sağlıklı  ·  kırmızı = son ortalamanın 2,5 katından fazla hareket eden rapor (atlanan / birleşen rapor veya sensör sıçraması)") \
    X(STR_TRAIL_FROZEN, L"FROZEN  ·  Space: resume", L"DONDURULDU  ·  Boşluk: devam") \
    X(STR_TRAIL_KEYS, L"Space: freeze  ·  R: clear  ·  the trail follows the cursor; jumps are detected from raw sensor counts", L"Boşluk: dondur  ·  R: temizle  ·  iz imlece oturur; sıçramalar ham sensör hareketinden tespit edilir") \
    /* ---- tus testi ---- */ \
    X(STR_G_KEYS_LEGEND, L"Green = held  ·  white = pressed and released  ·  red = double press (same key again within 80 ms)",                          L"Yeşil = basılı  ·  beyaz = basılıp bırakıldı  ·  kırmızı = çift basma (aynı tuşa 80 ms içinde tekrar)") \
    X(STR_KT_SUMMARY_FMT, L"Keys pressed %d / %d  ·  presses %ld  ·  double presses %ld",                           L"Basılan tuş %d / %d  ·  basma %ld  ·  çift basma %ld") \
    X(STR_KT_RESET, L"RESET KEYS", L"TUŞLARI SIFIRLA") \
    X(STR_KT_SPACE, L"Space", L"Boşluk") \
    X(STR_KT_EMPTY, L"Press keys: each key lights up on the layout and the last presses are listed here",                     L"Tuşlara basın: her tuş düzende yanar, son basışlar burada listelenir") \
    /* ---- bildirimler ---- */ \
    X(STR_TOAST_COPIED, L"Screenshot copied to the clipboard — paste it with Ctrl+V.", L"Ekran görüntüsü panoya kopyalandı — Ctrl+V ile yapıştırın.") \
    X(STR_TOAST_COPY_FAIL, L"Could not copy to the clipboard.", L"Panoya kopyalanamadı.") \
    X(STR_TOAST_DIR_FAIL, L"Could not create the output folder or file.", L"Çıktı klasörü veya dosyası oluşturulamadı.") \
    X(STR_TOAST_LOG_ON_FMT, L"Recording started — it keeps running in the background and while minimized (tray icon). Folder: %s", \
                            L"Kayıt başladı — pencere arka plandayken ve simge durumundayken de sürer (bildirim alanı simgesi). Klasör: %s") \
    X(STR_TOAST_OV_ON, L"On-screen panel is on — closing the window keeps it running in the tray.", \
                       L"Ekran paneli açık — pencereyi kapatırsanız bildirim alanında çalışmaya devam eder.") \
    /* ---- bildirim alani ---- */ \
    X(STR_TRAY_TIP_FMT, L"Polling Rate Test — recording %d:%02d:%02d", L"Polling Rate Test — kayıt %d:%02d:%02d") \
    X(STR_TRAY_BALLOON_TITLE, L"Recording continues in the background", L"Kayıt arka planda sürüyor") \
    X(STR_TRAY_BALLOON, L"Mouse and gamepad reports are still being written. Windows may throttle input to background apps; those windows are marked background = 1 in the CSV. Right-click this icon to stop.", \
                        L"Fare ve kumanda raporları yazılmaya devam ediyor. Windows arka plandaki uygulamaların girişini kısıtlayabilir; bu pencereler CSV'de background = 1 olarak işaretlenir. Durdurmak için simgeye sağ tıklayın.") \
    X(STR_TRAY_SHOW, L"Show window", L"Pencereyi göster") \
    X(STR_TRAY_STOP, L"Stop recording", L"Kaydı durdur") \
    X(STR_TRAY_OV_OFF, L"Turn off on-screen panel", L"Ekran panelini kapat") \
    X(STR_TRAY_EXIT, L"Exit", L"Çıkış") \
    X(STR_TRAY_TIP_OV, L"Polling Rate Test — on-screen panel is on", L"Polling Rate Test — ekran paneli açık") \
    X(STR_TRAY_OV_BALLOON_TITLE, L"Still running in the tray", L"Bildirim alanında çalışmaya devam ediyor") \
    X(STR_TRAY_OV_BALLOON, L"The on-screen panel stays on and keeps measuring. Click this icon to show the window, right-click it to exit.", \
                           L"Ekran paneli açık kalır ve ölçmeye devam eder. Pencere için simgeye tıklayın, çıkmak için sağ tıklayın.") \
    /* ---- Windows 11 arka plan fare kisitlamasi ---- */ \
    X(STR_THR_DLG_TITLE, L"On-screen panel — background measurement", L"Ekran paneli — arka planda ölçüm") \
    X(STR_THR_DLG, L"While another window (for example a game) is in front, Windows 11 throttles the mouse reports that background apps receive to about 125 Hz. Because of this the panel reads the mouse too low as soon as this app loses focus.\n\n" \
                   L"This throttle can be turned off in your user settings (HKEY_CURRENT_USER\\Control Panel\\Mouse, RawMouseThrottleEnabled = 0). No administrator rights are needed and you can undo it at any time on the Settings page. Games and other apps are not affected; the change takes effect after you sign out and back in or restart the PC.\n\n" \
                   L"Yes: turn the throttle off and open the panel\nNo: open the panel without changing it (mouse values may read low in the background)\nCancel: do not open the panel", \
                   L"Başka bir pencere (ör. bir oyun) öndeyken Windows 11, arka plandaki uygulamalara gelen fare raporlarını yaklaşık 125 Hz'e düşürür. Bu yüzden panel, bu uygulama odağı kaybettiği anda fare hızını olduğundan düşük gösterir.\n\n" \
                   L"Bu kısıtlama kullanıcı ayarlarından kapatılabilir (HKEY_CURRENT_USER\\Control Panel\\Mouse, RawMouseThrottleEnabled = 0). Yönetici izni gerekmez ve Ayarlar sayfasından istediğiniz an geri alabilirsiniz. Oyunlar ve diğer uygulamalar etkilenmez; değişiklik oturumu kapatıp açtığınızda veya bilgisayarı yeniden başlattığınızda etkinleşir.\n\n" \
                   L"Evet: kısıtlamayı kapat ve paneli aç\nHayır: değiştirmeden paneli aç (fare değerleri arka planda düşük görünebilir)\nİptal: paneli açma") \
    X(STR_THR_WRITE_FAIL, L"Could not change the Windows setting; the panel is open, mouse values may read low in the background.", \
                          L"Windows ayarı değiştirilemedi; panel açık, fare değerleri arka planda düşük görünebilir.") \
    X(STR_TOAST_THR_PENDING, L"Background throttle turned off — sign out and back in (or restart) for it to take effect.", \
                             L"Arka plan kısıtlaması kapatıldı — etkinleşmesi için oturumu kapatıp açın (veya yeniden başlatın).") \
    X(STR_TOAST_THR_RESTORED, L"Windows default restored — takes effect after you sign out and back in (or restart).", \
                              L"Windows varsayılanı geri yüklendi — oturumu kapatıp açınca (veya yeniden başlatınca) etkinleşir.") \
    X(STR_SET_THR_ROW, L"Windows limit", L"Windows sınırı") \
    X(STR_SET_THR_OFF_BTN, L"FULL RATE IN BACKGROUND", L"ARKA PLANDA TAM HIZ") \
    X(STR_SET_THR_ON_BTN, L"WINDOWS DEFAULT", L"WINDOWS VARSAYILANI") \
    X(STR_SET_THR_ST_OFF, L"Off — the mouse is measured at full rate in the background too", L"Kapalı — fare arka planda da tam hızda ölçülür") \
    X(STR_SET_THR_ST_ON, L"On — the mouse drops to ~125 Hz while another window is in front", L"Açık — başka pencere öndeyken fare ~125 Hz'e düşer") \
    X(STR_SET_THR_ST_PEND_OFF, L"Turned off — sign out and back in (or restart) to apply", L"Kapatıldı — uygulamak için oturumu kapatıp açın (veya yeniden başlatın)") \
    X(STR_SET_THR_ST_PEND_ON, L"Restored — still off until you sign out and back in", L"Geri alındı — oturumu kapatıp açana kadar kapalı kalır") \
    /* ---- ayarlar sayfasi ---- */ \
    X(STR_SET_TITLE, L"Settings", L"Ayarlar") \
    X(STR_SET_CLOSE, L"CLOSE  (ESC)", L"KAPAT  (ESC)") \
    X(STR_SET_LOG_SECTION, L"LONG-TERM RECORDING", L"UZUN SÜRELİ KAYIT") \
    X(STR_SET_LOG_START, L"●  START RECORDING", L"●  KAYDI BAŞLAT") \
    X(STR_SET_LOG_STOP, L"■  STOP RECORDING", L"■  KAYDI DURDUR") \
    X(STR_SET_OPEN_FOLDER, L"OPEN FOLDER", L"KLASÖRÜ AÇ") \
    X(STR_SET_LOG_ON_FMT, L"Recording  ·  %d:%02d:%02d", L"Kayıtta  ·  %d:%02d:%02d") \
    X(STR_SET_LOG_OFF, L"Not recording  ·  shortcut L on the mouse / gamepad tab", L"Kayıt kapalı  ·  fare / kumanda sekmesinde kısayol: L") \
    X(STR_SET_LOG_INFO_FMT, L"Mouse and gamepad reports are written as 100 ms windows plus a per-minute summary (mean, p10/p50/p90 Hz) to CSV files in %s. Recording keeps running when the window is in the background or minimized; a tray icon shows while it runs. Windows may throttle input to background apps, so those windows are marked background = 1. While the KEYBOARD tab is open and in front, mouse and gamepad are not captured (to keep the keyboard measurement precise).", \
                            L"Fare ve kumanda raporları 100 ms pencereler ve dakikalık özet (ortalama, p10/p50/p90 Hz) olarak CSV dosyalarına yazılır: %s. Pencere arka plandayken veya simge durumundayken kayıt sürer; bu sırada bildirim alanında simge görünür. Windows arka plandaki uygulamaların girişini kısıtlayabilir, bu pencereler background = 1 olarak işaretlenir. KLAVYE sekmesi açık ve pencere öndeyken fare ve kumanda dinlenmez (klavye ölçümünün hassasiyeti için).") \
    X(STR_SET_OV_SECTION, L"ON-SCREEN PANEL", L"EKRAN PANELİ") \
    X(STR_SET_OV_STATE, L"Panel", L"Panel") \
    X(STR_SET_ON, L"ON", L"AÇIK") \
    X(STR_SET_OFF, L"OFF", L"KAPALI") \
    X(STR_SET_OV_MONITOR, L"Screen", L"Ekran") \
    X(STR_SET_MON_PRIMARY, L"PRIMARY", L"BİRİNCİL") \
    X(STR_SET_OV_CORNER, L"Corner", L"Köşe") \
    X(STR_SET_TL, L"TOP LEFT", L"SOL ÜST") \
    X(STR_SET_TR, L"TOP RIGHT", L"SAĞ ÜST") \
    X(STR_SET_BL, L"BOTTOM LEFT", L"SOL ALT") \
    X(STR_SET_BR, L"BOTTOM RIGHT", L"SAĞ ALT") \
    X(STR_SET_OV_SIZE, L"Size", L"Boyut") \
    X(STR_SET_SZ0, L"Small (80%)", L"Küçük (%80)") \
    X(STR_SET_SZ1, L"Normal (100%)", L"Normal (%100)") \
    X(STR_SET_SZ2, L"Large (125%)", L"Büyük (%125)") \
    X(STR_SET_SZ3, L"Extra large (155%)", L"Çok büyük (%155)") \
    X(STR_SET_OV_SHOW, L"Show", L"Göster") \
    X(STR_SET_OV_BG, L"Background", L"Zemin") \
    X(STR_SET_BG_CLEAR, L"TRANSPARENT", L"ŞEFFAF") \
    X(STR_SET_BG_DIM, L"SEMI-TRANSPARENT", L"YARI SAYDAM") \
    X(STR_SET_OV_INFO, L"A small always-on-top panel on the selected screen; clicks pass through it. Mouse and gamepad show reports per second over the last 0.3 s, the keyboard shows key events per second (its polling rate can only be estimated with the palm test on the KEYBOARD tab). While the panel is on, the selected device types are captured regardless of the tab and also in the background; for the keyboard only the event count is used, keys are never read or stored. Closing the window while the panel is on keeps the app running in the tray. Turn off the Windows limit above to measure the mouse at full rate while a game is in front. The panel stays on top of borderless and most fullscreen games (DirectX 11/12 with fullscreen optimizations); only legacy exclusive fullscreen hides it, the measurement itself keeps running.", \
                       L"Seçilen ekranda her zaman üstte duran küçük bir panel; tıklamaları engellemez. Fare ve kumanda son 0,3 sn'deki saniyelik rapor sayısını, klavye saniyedeki tuş olayını gösterir (klavyenin polling hızı yalnızca KLAVYE sekmesindeki avuç testiyle tahmin edilebilir). Panel açıkken seçilen cihaz türleri sekmeden bağımsız ve arka planda da dinlenir; klavyeden yalnızca olay sayısı alınır, hangi tuşa basıldığı okunmaz ve saklanmaz. Panel açıkken pencereyi kapatmak uygulamayı bildirim alanına küçültür. Oyun öndeyken fareyi tam hızda ölçmek için yukarıdaki Windows sınırını kapatın. Panel kenarlıksız ve çoğu tam ekran oyunun (tam ekran iyileştirmeli DirectX 11/12) üstünde kalır; yalnızca eski özel tam ekran modu paneli gizler, ölçüm yine sürer.") \
    X(STR_SET_FOOTER, L"Esc: close  ·  Settings are saved automatically when the app closes", L"Esc: kapat  ·  Ayarlar uygulama kapanırken otomatik kaydedilir") \
    X(STR_OV_KB_FMT, L"%.0f /s", L"%.0f /sn") \
    X(STR_TOAST_LOG_OFF_FMT, L"Recording stopped and saved: %s", L"Kayıt durdu ve kaydedildi: %s") \
    X(STR_TOAST_NO_DEVICE, L"No device selected to export.", L"Dışa aktarılacak seçili cihaz yok.") \
    X(STR_TOAST_EXPORTED_FMT, L"Exported: %s", L"Dışa aktarıldı: %s") \
    /* ---- cihaz basligi ---- */ \
    X(STR_LBL_KB_LOCKED, L"SELECTED KEYBOARD (LOCKED)", L"SEÇİLİ KLAVYE (KİLİTLİ)") \
    X(STR_LBL_KB_DETECTED, L"DETECTED KEYBOARD", L"ALGILANAN KLAVYE") \
    X(STR_LBL_MOUSE_LOCKED, L"SELECTED MOUSE (LOCKED)", L"SEÇİLİ FARE (KİLİTLİ)") \
    X(STR_LBL_MOUSE_DETECTED, L"DETECTED MOUSE", L"ALGILANAN FARE") \
    X(STR_LBL_PAD_LOCKED, L"SELECTED GAMEPAD (LOCKED)", L"SEÇİLİ KUMANDA (KİLİTLİ)") \
    X(STR_LBL_PAD_DETECTED, L"DETECTED GAMEPAD", L"ALGILANAN KUMANDA") \
    X(STR_PAD_REPORT_FMT, L"%s  ·  report 0x%02X, %d bytes", L"%s  ·  rapor 0x%02X, %d bayt") \
    X(STR_NO_IDS, L"No VID / PID", L"VID / PID yok") \
    X(STR_KEYS_NOT_LOGGED, L"key codes are only shown in the key test, never saved", L"tuş kodları yalnızca tuş testinde gösterilir, kaydedilmez") \
    X(STR_BUTTONS_FMT, L"%d buttons", L"%d tuş") \
    X(STR_BUTTONS_UNKNOWN, L"buttons ?", L"tuş sayısı ?") \
    X(STR_CONN_USBMAX_FMT, L"%s (%s, up to %d Hz)", L"%s (%s, en fazla %d Hz)") \
    X(STR_DEVLINE_FMT, L"Manufacturer: %s     ·     %s     ·     Connection: %s     ·     %s%s", \
                       L"Üretici: %s     ·     %s     ·     Bağlantı: %s     ·     %s%s") \
    X(STR_DISCONNECTED, L"     ·     DISCONNECTED", L"     ·     BAĞLANTI KESİLDİ") \
    X(STR_NO_KB, L"No keyboard found", L"Klavye bulunamadı") \
    X(STR_NO_MOUSE, L"No mouse found", L"Fare bulunamadı") \
    X(STR_NO_PAD, L"No gamepad found", L"Kumanda bulunamadı") \
    X(STR_HINT_KB, L"Connect a keyboard and press some keys.", L"Bir klavye bağlayın ve tuşlara basın.") \
    X(STR_HINT_MOUSE, L"Connect a mouse and move it.", L"Bir fare bağlayın ve hareket ettirin.") \
    X(STR_HINT_PAD, L"Connect a gamepad (USB or Bluetooth) and move the analog sticks.", \
                    L"Bir kumanda bağlayın (USB veya Bluetooth) ve analog çubukları oynatın.") \
    /* ---- fare istatistik kutulari ---- */ \
    X(STR_M_CURRENT, L"CURRENT", L"ANLIK") \
    X(STR_M_AVERAGE, L"AVERAGE", L"ORTALAMA") \
    X(STR_M_PEAK, L"PEAK", L"EN YÜKSEK") \
    X(STR_M_STABILITY, L"STABILITY", L"KARARLILIK") \
    X(STR_M_MODE, L"DETECTED MODE", L"TESPİT EDİLEN MOD") \
    X(STR_M_INTERVAL, L"REPORT INTERVAL", L"RAPOR ARALIĞI") \
    X(STR_SUB_LAST100, L"Hz  ·  last 100 ms", L"Hz  ·  son 100 ms") \
    X(STR_SUB_MOVING, L"Hz  ·  while moving", L"Hz  ·  hareket halinde") \
    X(STR_SUB_ACTIVE, L"Hz  ·  while active", L"Hz  ·  aktifken") \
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
    X(STR_K_SHORTEST, L"REPORT INTERVAL", L"RAPOR ARALIĞI") \
    X(STR_K_SAME, L"SAME REPORT", L"AYNI RAPORDA") \
    X(STR_K_MODE, L"ESTIMATED MODE", L"TAHMİNİ MOD") \
    X(STR_K_CONF, L"CONFIDENCE", L"GÜVEN") \
    X(STR_SUB_PRESS_RELEASE, L"press + release", L"basma + bırakma") \
    X(STR_SUB_SHORT, L"intervals under 2 ms", L"2 ms altı aralık") \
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
    X(STR_V_KB_LIKELY_FMT, L"The keyboard is most likely running at %d Hz (report interval %.0f µs, %d samples in the cluster).", \
                           L"Klavye büyük olasılıkla %d Hz'de çalışıyor (rapor aralığı %.0f µs, kümede %d örnek).") \
    X(STR_V_KB_CAPPED_FMT, L"✓   KEYBOARD %d Hz   —   its USB link (%s) allows at most %d Hz; shorter gaps come from Windows delivering key events late.", \
                           L"✓   KLAVYE %d Hz   —   USB bağlantısı (%s) en fazla %d Hz'e izin verir; daha kısa aralıklar Windows'taki iletim gecikmesinden.") \
    X(STR_V_KB_FLOOR_FMT, L"At least %d Hz — Windows passes key events at least ~%.0f µs apart, so faster rates can't be told apart. USB limit: %d Hz.", \
                          L"En az %d Hz — Windows tuş olaylarını en az ~%.0f µs arayla iletiyor, daha hızlısı ayırt edilemiyor. USB sınırı: %d Hz.") \
    X(STR_V_KB_FLOOR_NOUSB_FMT, L"At least %d Hz — Windows passes key events at least ~%.0f µs apart, so faster rates can't be told apart.", \
                                L"En az %d Hz — Windows tuş olaylarını en az ~%.0f µs arayla iletiyor, daha yüksek hızlar ayırt edilemiyor.") \
    X(STR_V_KB_ATLEAST_FMT, L"At least %d Hz seen so far — keep pressing with your palm for a definite result (data: %d%%).", \
                            L"Şu ana kadar en az %d Hz görüldü — kesin sonuç için avuçla basmaya devam edin (veri: %%%d).") \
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
    X(STR_V_PAD_HINT, L"To measure, rotate both analog sticks in continuous circles (at least 2–3 seconds). Some gamepads only report when something changes.", \
                      L"Ölçüm için iki analog çubuğu da sürekli daireler çizerek döndürün (en az 2–3 saniye). Bazı kumandalar yalnızca bir şey değiştiğinde rapor yollar.") \
    X(STR_V_PAD_OK_FMT, L"✓   GAMEPAD %d Hz   —   your gamepad is sending ~%.0f reports per second (stability %d%%).", \
                        L"✓   KUMANDA %d Hz   —   kumandanız saniyede ~%.0f rapor gönderiyor (kararlılık %%%d).") \
    X(STR_V_PAD_UNSTABLE_FMT, L"Closest standard rate: %d Hz (measured ~%.0f Hz, stability %d%%). Keep the sticks moving without pauses.", \
                              L"En yakın standart hız: %d Hz (ölçülen ~%.0f Hz, kararlılık %%%d). Çubukları durmadan hareket ettirmeye devam edin.") \
    X(STR_V_PAD_NONSTD_FMT, L"Measured rate ≈ %.0f Hz — not a standard rate. This is common for Bluetooth gamepads.", \
                            L"Ölçülen hız ≈ %.0f Hz — standart bir değer değil. Bluetooth kumandalarda bu olağandır.") \
    X(STR_V_PAD_BT_BASIC_FMT, L"≈ %.0f Hz — the gamepad is in Bluetooth basic mode (report 0x01). Games or Steam usually switch it to full mode, which reports faster.", \
                              L"≈ %.0f Hz — kumanda Bluetooth temel modunda (rapor 0x01). Oyunlar veya Steam genellikle onu daha hızlı rapor yollayan tam moda geçirir.") \
    X(STR_V_PAD_SWITCH_USB, L"No reports yet — over USB, Switch gamepads only start sending after a program such as Steam initializes them. Try Bluetooth, or keep Steam open.", \
                            L"Henüz rapor yok — Switch kumandaları USB'de ancak Steam gibi bir program onları başlattıktan sonra rapor gönderir. Bluetooth ile deneyin ya da Steam'i açık tutun.") \
    /* ---- grafik ---- */ \
    X(STR_G_KB_TITLE, L"TIME BETWEEN KEY EVENTS  ·  0–2 ms", L"TUŞ OLAYLARI ARASI SÜRE  ·  0–2 ms") \
    X(STR_G_MOUSE_TITLE, L"REPORT RATE  ·  LAST 15 SECONDS", L"RAPOR HIZI  ·  SON 15 SANİYE") \
    X(STR_G_KB_LEGEND, L"Bars cluster at multiples of the polling interval  ·  leftmost cluster = report interval", \
                       L"Çubuklar polling aralığının katlarında toplanır  ·  en soldaki küme = rapor aralığı") \
    X(STR_G_MOUSE_LEGEND, L"━  measured Hz        ┄  detected mode", L"━  ölçülen Hz        ┄  tespit edilen mod") \
    X(STR_G_NOW, L"now", L"şimdi") \
    X(STR_G_SEC_FMT, L"-%d s", L"-%d sn") \
    X(STR_G_SHORTEST_FMT, L"interval %.0f µs", L"aralık %.0f µs") \
    X(STR_G_WAIT_KB, L"Waiting for data — press your palm on the letter keys and lift it", \
                     L"Veri bekleniyor — avucunuzu harf tuşlarına bastırıp kaldırın") \
    X(STR_G_WAIT_MOUSE, L"Waiting for data — move the mouse", L"Veri bekleniyor — fareyi hareket ettirin") \
    X(STR_G_WAIT_PAD, L"Waiting for data — move the analog sticks", L"Veri bekleniyor — analog çubukları oynatın") \
    X(STR_G_JIT_TITLE, L"TIME BETWEEN REPORTS  ·  AVERAGE PER READ", L"RAPORLAR ARASI SÜRE  ·  OKUMA BAŞINA ORTALAMA") \
    X(STR_G_JIT_LEGEND, L"Windows delivers fast input in batches, so values are averaged per read", \
                        L"Windows hızlı girişi toplu teslim eder; değerler okuma başına ortalamadır") \
    X(STR_G_JIT_STATS_FMT, L"median %s  ·  p95 %s  ·  p99 %s  ·  σ %s  ·  n = %d", L"medyan %s  ·  p95 %s  ·  p99 %s  ·  σ %s  ·  n = %d") \
    X(STR_G_JIT_MISSED_FMT, L"Missing reports (estimate, upper bound): ~%.0f  (%s%%)", L"Eksik rapor (tahmini, üst sınır): ~%.0f  (%%%s)") \
    X(STR_G_JIT_MISSED_NA, L"Missing reports: needs a detected mode (keep moving)", L"Eksik rapor: önce mod tespit edilmeli (hareket ettirmeye devam edin)") \
    X(STR_G_JIT_OVER_FMT, L"%d samples beyond the axis", L"eksen dışında %d örnek") \
    X(STR_G_WAIT_JIT, L"Waiting for data — move the mouse / sticks continuously", L"Veri bekleniyor — fareyi / çubukları sürekli hareket ettirin") \
    /* ---- cihaz tablosu ---- */ \
    X(STR_T_KBS, L"DETECTED KEYBOARDS", L"TESPİT EDİLEN KLAVYELER") \
    X(STR_T_MICE, L"DETECTED MICE", L"TESPİT EDİLEN FARELER") \
    X(STR_T_PADS, L"DETECTED GAMEPADS", L"TESPİT EDİLEN KUMANDALAR") \
    X(STR_T_CONN, L"CONNECTION", L"BAĞLANTI") \
    X(STR_T_ESTIMATE, L"ESTIMATE", L"TAHMİN") \
    X(STR_T_NOW_HZ, L"CURRENT Hz", L"ANLIK Hz") \
    X(STR_T_TOTAL_EVENTS, L"TOTAL EVENTS", L"TOPLAM OLAY") \
    X(STR_T_TOTAL_REPORTS, L"TOTAL REPORTS", L"TOPLAM RAPOR") \
    X(STR_T_NONE_KB, L"No keyboard detected yet.", L"Henüz klavye tespit edilmedi.") \
    X(STR_T_NONE_MOUSE, L"No mouse detected yet.", L"Henüz fare tespit edilmedi.") \
    X(STR_T_NONE_PAD, L"No gamepad detected yet.", L"Henüz kumanda tespit edilmedi.") \
    X(STR_T_REMOVED, L"  (removed)", L"  (çıkarıldı)") \
    /* ---- alt bilgi ---- */ \
    X(STR_F_BG_KB, L"Window is in the background — keyboard measurement STOPPED (keys are not captured in the background). Click the window to continue.     ", \
                   L"Pencere arka planda — klavye ölçümü DURDU (arka planda tuş dinlenmez). Devam için pencereye tıklayın.     ") \
    X(STR_F_BG_MOUSE, L"WARNING: Window is in the background — Windows may throttle mouse input to background apps, click the window to test.     ", \
                      L"UYARI: Pencere arka planda — Windows arka plandaki uygulamaların fare girişini kısıtlayabilir, test için pencereye tıklayın.     ") \
    X(STR_F_KB_FMT, L"%sKey codes are never saved (the key test only shows them on screen)  ·  The keyboard is captured only while this tab is open and the window is in front  ·  Shortcuts are disabled on this tab", \
                    L"%sTuş kodları kaydedilmez (tuş testi yalnızca ekranda gösterir)  ·  Klavye sadece bu sekme açıkken ve pencere öndeyken dinlenir  ·  Bu sekmede kısayollar kapalı") \
    X(STR_F_KB_OV_FMT, L"%sKey codes are never saved (the key test only shows them on screen)  ·  Precise measurement only while this tab is open and the window is in front  ·  On-screen panel: key event count is also captured in the background", \
                       L"%sTuş kodları kaydedilmez (tuş testi yalnızca ekranda gösterir)  ·  Hassas ölçüm yalnızca bu sekme açıkken ve pencere öndeyken  ·  Ekran paneli: tuş olayı sayısı arka planda da alınır") \
    X(STR_F_MOUSE_FMT, L"%sClick a row to lock the device  ·  Space: pause  ·  R: reset  ·  J: intervals  ·  T: trail test  ·  L: record  ·  E: export  ·  C: copy  ·  D: diagnostics  ·  Statistics cover the last 60 s", \
                       L"%sSatıra tıklayarak cihazı kilitleyin  ·  Boşluk: duraklat  ·  R: sıfırla  ·  J: aralıklar  ·  T: iz testi  ·  L: kayıt  ·  E: dışa aktar  ·  C: kopyala  ·  D: tanı  ·  İstatistikler son 60 sn") \
    X(STR_F_PAD_FMT, L"%sClick a row to lock the device  ·  Space: pause  ·  R: reset  ·  J · L · E · C  ·  D: diagnostics  ·  Only the report count is used; button and stick states are not read", \
                     L"%sSatıra tıklayarak cihazı kilitleyin  ·  Boşluk: duraklat  ·  R: sıfırla  ·  J · L · E · C  ·  D: tanı  ·  Yalnızca rapor sayısı kullanılır; tuş ve çubuk durumu okunmaz") \
    X(STR_DIAG_FMT, L"DIAG  ·  %ld pkt/s (batch %ld · single %ld · software %ld)  ·  background %d%%  ·  avg move %s  ·  max batch %ld  ·  idle wakes %ld/s  ·  other msgs %ld  ·  CPU %d%s  ·  D: hide", \
                    L"TANI  ·  %ld paket/sn (toplu %ld · tekil %ld · yazılım %ld)  ·  arka plan %%%d  ·  ort. hareket %s  ·  en büyük yığın %ld  ·  boş uyanma %ld/sn  ·  diğer ileti %ld  ·  CPU %d%s  ·  D: gizle") \
    X(STR_DIAG_WAIT, L"DIAGNOSTICS  ·  collecting…  ·  D: hide", L"TANI  ·  toplanıyor…  ·  D: gizle") \
    /* ---- cihaz tespiti (devinfo.c) ---- */ \
    X(STR_D_VIRTUAL_NAME, L"Virtual / software input", L"Sanal / yazılımsal giriş") \
    X(STR_D_CONN_VIRTUAL, L"Virtual", L"Sanal") \
    X(STR_D_UNKNOWN_MFG, L"Unknown manufacturer", L"Bilinmeyen üretici") \
    X(STR_D_CONN_RDP, L"Remote desktop", L"Uzak masaüstü") \
    X(STR_D_CONN_PS2, L"PS/2 / internal", L"PS/2 / dahili") \
    X(STR_D_CONN_OTHER, L"Other", L"Diğer") \
    X(STR_D_KIND_KB, L"keyboard", L"klavye") \
    X(STR_D_KIND_MOUSE, L"mouse", L"fare") \
    X(STR_D_KIND_PAD, L"gamepad", L"kumanda") \
    X(STR_D_UNKNOWN_PAD, L"Unknown gamepad", L"Bilinmeyen kumanda") \
    X(STR_D_UNKNOWN_PAD_FMT, L"Unknown gamepad (%s)", L"Bilinmeyen kumanda (%s)") \
    X(STR_D_COMPAT_FMT, L"%s-compatible gamepad", L"%s uyumlu kumanda") \
    X(STR_D_CONN_XBOX_WL, L"Xbox Wireless", L"Xbox Kablosuz") \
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
