<p align="center"><img src="docs/icon.png" width="96" alt="Polling Rate Test icon"></p>

# Polling Rate Test

**🇹🇷 [Türkçe](#türkçe) · 🇬🇧 [English](#english)**

Fare, klavye ve oyun kumandalarının gerçek **polling rate** (rapor hızı) değerini ölçen, 8000 Hz'e kadar destekleyen, tek `.exe` dosyalık hafif bir Windows uygulaması.

A lightweight, single-`.exe` Windows app that measures the real **polling rate** of mice, keyboards and gamepads, up to 8000 Hz.

<p align="center">
  <img src="docs/screenshot-mouse.png" width="49%" alt="Mouse test">
  <img src="docs/screenshot-keyboard.png" width="49%" alt="Keyboard test">
</p>

---

## Türkçe

### Özellikler
- **Fare testi:** 125 / 250 / 500 / 1000 / 2000 / 4000 / **8000 Hz** modlarını gerçek zamanlı ölçer. Anlık, ortalama ve en yüksek hızı, kararlılığı, rapor aralığını (µs) ve son 15 saniyenin grafiğini gösterir.
- **Klavye testi:** Tuş olayları arasındaki süreleri ölçer, aralık histogramı çizer ve klavyenin polling rate'ini tahmin eder.
- **Kumanda testi:** USB veya Bluetooth oyun kumandalarının rapor hızını ölçer (60 / 125 / 250 / 500 / 1000 Hz ve standart dışı hızlar). DualSense, DualShock, Xbox, Switch, 8BitDo, HORI, PowerA, PDP, Razer, Logitech gibi markalardan 560'tan fazla modeli VID/PID'den tanır. Tanınmayan markalar **"Bilinmeyen kumanda"** olarak görünür ama rapor hızı yine ölçülür. DualSense ve DualShock 4'ün Bluetooth temel modda olduğunu da gösterir.
- **Otomatik cihaz tespiti:** Marka, model, VID/PID ve bağlantı türünü (USB, Bluetooth, PS/2) cihazın kendisinden okur. Her sekmede yalnızca o türdeki gerçek cihazlar listelenir: klavyelerin fare arayüzleri, farelerin klavye (makro) arayüzleri ve yazılımsal sanal cihazlar (örn. Logitech G HUB sanal klavyesi, ekran paylaşım sürücüleri) gizlenir; bunlar o sekmede gerçekten veri gönderirse görünür. Birden çok fare veya klavye varsa o an kullanılanı seçer. İstenen cihaz listeden tıklanarak sabitlenebilir.
- **Aralık (jitter) analizi:** Fare ve kumanda sekmesinde `J` ile grafik, raporlar arası süre dağılımına geçer: medyan, p95, p99, standart sapma ve **eksik rapor tahmini** (tespit edilen moda göre beklenen ile sayılan rapor farkı, üst sınır). Windows 8000 Hz girişi toplu teslim ettiği için değerler okuma başına ortalamadır.
- **Ayarlar menüsü:** Üst bardaki **AYARLAR** düğmesi uzun süreli kaydı ve ekran panelini yönetir.
- **Uzun süreli kayıt:** AYARLAR'daki **KAYDI BAŞLAT** düğmesiyle (veya fare / kumanda sekmesinde `L`) başlar. Her 100 ms pencere ve dakikalık özet (ortalama, p10/p50/p90, en düşük/en yüksek Hz) `Belgeler\PollingRateTest` klasörüne CSV olarak yazılır; Excel'in bölgesel ayarına uygun ayırıcı kullanılır. Pencere arka plandayken veya simge durumundayken de sürer: bu sırada bildirim alanında simge görünür, pencere arka plana ilk alındığında bir bildirim gösterilir ve simgeye sağ tıklayarak kayıt durdurulabilir. Windows'un arka plan kısıtlamasına denk gelen pencereler CSV'de `background = 1` olarak işaretlenir.
- **Ekran paneli:** Ekranın seçilen köşesinde (sol/sağ üst, sol/sağ alt) fare ve kumandanın anlık rapor hızını, klavyenin saniyedeki tuş olayını gösteren, arkası şeffaf (isteğe bağlı yarı saydam), tıklamaları engellemeyen ve her zaman üstte duran bir panel. Hangi cihazların gösterileceği seçilebilir. Özel tam ekran oyunlarda görünmez; kenarlıksız pencere modunu kullanın.
- **Dışa aktarma ve paylaşım:** `E` seçili cihazın son 60 saniyesini, istatistiklerini ve aralık dağılımını JSON olarak kaydeder. `C` pencerenin görüntüsünü panoya kopyalar (Ctrl+V ile yapıştırın).
- **Ayarlar hatırlanır:** Son sekme, pencere konumu ve boyutu, grafik görünümü ve kilitli cihazlar `%APPDATA%\PollingRateTest\settings.ini` dosyasında saklanır.
- **Tek dosya:** Kurulum, ek DLL veya .NET / VC++ runtime gerektirmez. 64-bit Windows 7, 8, 10 ve 11'de çalışır.
- **Sade arayüz:** Siyah zemin üzerine kirli beyaz yazılar ve grafikler.

### Kullanım
1. [Releases](../../releases) sayfasından `PollingRateTest.exe` dosyasını indirip çalıştırın.
2. **FARE** sekmesi: Fareyi masada 2–3 saniye boyunca **hızlı ve kesintisiz daireler** çizerek hareket ettirin.
3. **KLAVYE** sekmesi: Avucunuzu harf tuşlarının üzerine düz şekilde bastırıp kaldırın; bunu 10–20 kez tekrarlayın.
4. **KUMANDA** sekmesi: İki analog çubuğu da 2–3 saniye boyunca sürekli daireler çizerek döndürün.
5. Kısayollar (fare ve kumanda sekmelerinde): `Boşluk` duraklat, `R` sıfırla, `Esc` otomatik cihaz seçimine dön, `J` aralık dağılımı, `L` kayıt, `E` dışa aktar, `C` panoya kopyala, `D` [tanı satırını](#tanı-debug-modu) aç/kapat (saniyedeki paket sayısı, Windows'un uygulamayı arka planda sayıp saymadığı, okuma yolu ve iş parçacığının çalıştığı çekirdek; 8000 Hz'de eksik ölçümün nedenini bulmak için).

### Tanı (debug) modu
Fare veya kumanda sekmesindeyken `D` tuşu, alt bilgi satırını **tanı satırıyla** değiştirir; tekrar `D` ile eski satıra dönülür. Klavye sekmesinde kısayollar kapalı olduğu için tanı satırı yoktur. Satır yaklaşık saniyede bir yenilenir ve 8000 Hz'de eksik ölçümün nedenini ayırt etmek için kullanılır:

<p align="center"><img src="docs/screenshot-diag.png" width="80%" alt="Tanı satırı açık fare testi"></p>
<p align="center"><sub>Pencerenin en altındaki satır: <code>TANI · 5153 paket/sn (toplu 3801 · tekil 1351 · yazılım 0) · arka plan %0 · … · CPU 22 (E-core)</code></sub></p>

| Alan | Anlamı |
|---|---|
| `paket/sn` | Saniyede işlenen fare / kumanda paketi sayısı. Bu, uygulamanın gerçekten aldığı ham rapor sayısıdır. |
| `toplu` | `GetRawInputBuffer` ile toplu okunan paketler. Normal yol budur. |
| `tekil` | Tek tek `WM_INPUT` iletisiyle okunan paketler. Yüksek olması, iş parçacığının yetişemediğini gösterebilir. |
| `yazılım` | `SendInput` gibi yazılımla üretilen, cihazsız paketler. Ölçüme katılmazlar. |
| `arka plan %` | Paketlerin kaçının Windows tarafından "uygulama arka planda" diye iletildiği. Sıfırdan büyükse Windows girişi kısıtlıyor olabilir. |
| `ort. hareket` | Paket başına ortalama \|dx\|+\|dy\|. Birleştirilmiş paketler büyük görünür. |
| `en büyük yığın` | Tek okumada gelen en fazla paket. Büyüyorsa iş parçacığı gecikiyor demektir. |
| `boş uyanma` | Veri olmadan iş parçacığının uyanma sayısı (saniyede). |
| `diğer ileti` | Ham giriş kuyruğundan çıkan başka iletiler (açılıştan beri toplam). |
| `CPU` | Giriş iş parçacığının çalıştığı mantıksal işlemci. Hibrit işlemcilerde `(P-core)` veya `(E-core)` eklenir; E-core'da çalışması düşük ölçüme yol açabilir. |

Veri yokken satır "TANI · toplanıyor…" gösterir. Fareyi hareket ettirince değerler dolar.

> **SmartScreen uyarısı:** Uygulama dijital olarak imzalı olmadığından Windows ilk açılışta "Windows bilgisayarınızı korudu" uyarısı gösterebilir. **Ek bilgi → Yine de çalıştır** ile açabilirsiniz. Kaynak kodun tamamı bu depodadır.

### Nasıl çalışır?
**Fare:** Fare hareket ettiği sürece her polling döngüsünde bir HID raporu gönderir. Uygulama bu raporları Windows Raw Input ile yüksek öncelikli ayrı bir iş parçacığında alır. Her 100 ms'lik pencerede gelen rapor sayısını, `QueryPerformanceCounter` ile ölçülen gerçek süreye böler. Fare ayarlandığı hızın üzerinde rapor gönderemez, bu yüzden mod, son 60 saniyedeki sürekli hareket pencerelerinin en yükseklerinden (tek tük sıçramalar atılarak) ölçülen değerin sığdığı en küçük standart kademe olarak belirlenir. Raporlar `GetRawInputBuffer` ile toplu okunur; cihaz takma / çıkarma bilgisi Raw Input kuyruğundan değil Windows'un PnP bildiriminden alınır, çünkü Raw Input'un cihaz bildirimi toplu okumayla uyumsuzdur ve kuyruğu tıkayabilir.

**Kumanda:** Fare ile aynı yöntem kullanılır: 100 ms'lik pencerelerde gelen HID raporları sayılır. DualSense ve DualShock 4 jiroskop verisi yüzünden sürekli rapor gönderir; Xbox kumandaları ise yalnızca bir şey değiştiğinde rapor gönderdiği için ölçüm sırasında çubukların hareket etmesi gerekir. Switch Pro kumandası USB'de, Steam gibi bir program onu başlatmadan rapor göndermez; uygulama kumandaya komut göndermediği için bu durumda bir uyarı gösterir. Kumandalar Bluetooth'ta standart dışı hızlarda da çalışabildiği için mod, ölçülen değere en yakın standart kademe olarak belirlenir; %15'ten fazla sapma varsa ölçülen değer olduğu gibi gösterilir.

**Klavye:** Klavye yalnızca tuş durumu değiştiğinde rapor gönderir; sürekli bir akış yoktur. Ancak iki ayrı rapor arasındaki süre polling aralığının altına inemez: 1000 Hz'de 1 ms, 8000 Hz'de 0,125 ms. Avuçla birçok tuşa aynı anda basıldığında çok sayıda kısa aralık oluşur. Histogramda bu aralıklar polling aralığının katlarında kümelenir ve en soldaki küme rapor aralığını verir. Windows bazen iki raporu birlikte teslim ettiği için tek tük aralıklar gerçekte olduğundan kısa görünebilir; bu yüzden uygulama en kısa aralığa değil, her standart hızın çevresindeki **kümenin yoğunluğuna** bakar. Sonuç, yeterince yoğun kümesi olan en hızlı kademedir. Ayrıca USB ile bağlı cihazlarda uygulama, cihazın USB tanımlayıcısından host'un onu en sık ne kadar sorgulayabileceğini okur (Full-Speed: en fazla 1000 Hz, High-Speed: en fazla 8000 Hz) ve klavye sonucunu bu sınırın üzerine çıkarmaz. Bu sınır cihaz satırında da gösterilir. Windows tuş olaylarını tek tek işlediği için (klavye kancası kuran programlar bunu artırır) iki olay arasında genellikle en az ~0,3–0,5 ms kalır; bu nedenle yaklaşık 2000 Hz'in üstü ayırt edilemez. Sonuç bu sınıra dayanırsa ve USB bağlantısı daha yüksek hıza izin veriyorsa, sonuç **"en az X Hz"** olarak gösterilir. Bu nedenle klavye sonucu bir **tahmindir**. Az örnekle "en az X Hz" olarak gösterilir, örnek sayısı arttıkça kesinleşir.

### Doğru ölçüm için ipuçları
- Pencere **önde** olsun. Windows, arka plandaki uygulamaların fare girişini kısıtlayabilir.
- Fareyi veya alıcıyı **anakartın arka panelindeki** bir USB portuna takın; hub ve ön panel portlarından kaçının.
- 8000 Hz'de yavaş hareket daha düşük değer gösterir. Bu normaldir, çünkü fare yalnızca hareket olduğunda rapor gönderir.
- Polling rate'i fare veya klavyenin kendi yazılımından (Razer Synapse, Logitech G HUB vb.) ayarlayın.

### Gizlilik ve güvenlik
- İnternete bağlanmaz, kayıt defterine dokunmaz, yönetici izni istemez. Yalnızca ayarları (`%APPDATA%\PollingRateTest\settings.ini`) ve sizin başlattığınız kayıt / dışa aktarma dosyalarını (`Belgeler\PollingRateTest`) yazar.
- **Klavye ölçümü yalnızca KLAVYE sekmesi açıkken ve pencere öndeyken yapılır.** Ekran panelinde klavye açıksa panel için arka planda da yalnızca tuş olayı **sayısı** alınır; aralık ölçülmez.
- **Hangi tuşa basıldığı hiçbir yerde saklanmaz.** Yalnızca olaylar arasındaki süre tutulur. Fareden de yalnızca rapor sayısı alınır. Kumandadan rapor sayısı, rapor kimliği ve boyutu alınır; tuş ve çubuk durumu okunmaz.
- Yazılımla üretilen (`SendInput`) sahte girişler ölçüme katılmaz.
- DLL'ler yalnızca `System32` klasöründen yüklenir (DLL hijacking koruması). Exe; CFG, CET, ASLR, DEP ve `/sdl` sertleştirmeleriyle derlenir.

### Kaynaktan derleme
Gereksinim: **Visual Studio 2022 Build Tools**, "C++ ile masaüstü geliştirme" iş yüküyle birlikte.

```bat
build.bat
```

Her çalıştırmada `output\` klasörüne tarih ve saat damgalı yeni bir exe üretilir, örneğin `PollingRateTest_20261127_174226.exe`. Pencerenin beklememesi için `build.bat /nopause` kullanabilirsiniz.

---

## English

### Features
- **Mouse test:** Measures 125 / 250 / 500 / 1000 / 2000 / 4000 / **8000 Hz** modes in real time. Shows current, average and peak rate, stability, report interval (µs) and a 15-second graph.
- **Keyboard test:** Measures the time between key events, draws an interval histogram and estimates the keyboard's polling rate.
- **Gamepad test:** Measures the report rate of USB or Bluetooth gamepads (60 / 125 / 250 / 500 / 1000 Hz and non-standard rates). Recognizes more than 560 models from brands such as Sony, Xbox, Nintendo, 8BitDo, HORI, PowerA, PDP, Razer and Logitech by VID/PID. Gamepads from unknown brands are shown as **"Unknown gamepad"**, and their report rate is still measured. Also shows when a DualSense or DualShock 4 is in Bluetooth basic mode.
- **Automatic device detection:** Reads brand, model, VID/PID and connection type (USB, Bluetooth, PS/2) from the device itself. Each tab lists only real devices of that type: a keyboard's mouse interfaces, a mouse's keyboard (macro) interfaces and software-only virtual devices (e.g. the Logitech G HUB virtual keyboard, screen-sharing drivers) are hidden, and they appear if they actually send data on that tab. With several mice or keyboards connected, it picks the one in use. Click a row in the list to lock onto a specific device.
- **Interval (jitter) analysis:** On the mouse and gamepad tabs, `J` switches the graph to the distribution of time between reports: median, p95, p99, standard deviation and a **missing-report estimate** (expected vs. counted reports at the detected mode, an upper bound). Windows delivers 8000 Hz input in batches, so values are averaged per read.
- **Settings menu:** The **SETTINGS** button in the top bar manages long-term recording and the on-screen panel.
- **Long-term recording:** Start it with **START RECORDING** in SETTINGS (or `L` on the mouse / gamepad tab). Every 100 ms window and a per-minute summary (mean, p10/p50/p90, min/max Hz) are written as CSV to `Documents\PollingRateTest`, using the separator your Excel locale expects. It keeps running while the window is in the background or minimized: a tray icon shows meanwhile, a notification appears the first time the window goes to the background, and you can stop recording from the icon's right-click menu. Windows hit by Windows' background throttling are marked `background = 1` in the CSV.
- **On-screen panel:** A small always-on-top, click-through panel with a transparent (optionally semi-transparent) background in the corner of your choice, showing the live report rate of the mouse and gamepad and key events per second for the keyboard. You choose which devices it shows. Not visible over exclusive fullscreen games; use borderless window mode.
- **Export and sharing:** `E` saves the selected device's last 60 seconds, statistics and interval distribution as JSON. `C` copies a screenshot of the window to the clipboard (paste with Ctrl+V).
- **Remembers settings:** Last tab, window position and size, graph view and locked devices are stored in `%APPDATA%\PollingRateTest\settings.ini`.
- **Single file:** No installer, extra DLLs, or .NET / VC++ runtime needed. Runs on 64-bit Windows 7, 8, 10 and 11.
- **Minimal UI:** Off-white text and graphs on a black background.

### Usage
1. Download `PollingRateTest.exe` from [Releases](../../releases) and run it.
2. **FARE (Mouse)** tab: Move the mouse in **fast, continuous circles** on your desk for 2–3 seconds.
3. **KLAVYE (Keyboard)** tab: Press your palm flat onto the letter keys and lift it; repeat 10–20 times.
4. **KUMANDA (Gamepad)** tab: Rotate both analog sticks in continuous circles for 2–3 seconds.
5. Shortcuts (mouse and gamepad tabs): `Space` pause, `R` reset, `Esc` return to automatic device selection, `J` interval distribution, `L` record, `E` export, `C` copy to clipboard, `D` toggle the [diagnostics line](#diagnostics-debug-mode) (packets per second, whether Windows treats the app as background, the read path and the CPU core of the input thread; useful when 8000 Hz reads low).

### Diagnostics (debug) mode
On the mouse or gamepad tab, the `D` key replaces the footer with a **diagnostics line**; press `D` again to go back. The keyboard tab has shortcuts disabled, so it has no diagnostics line. The line refreshes about once per second and helps tell why 8000 Hz reads low:

<p align="center"><img src="docs/screenshot-diag.png" width="80%" alt="Mouse test with the diagnostics line on"></p>
<p align="center"><sub>The bottom line of the window: <code>DIAG · 5153 pkt/s (batch 3801 · single 1351 · software 0) · background 0% · … · CPU 22 (E-core)</code></sub></p>

| Field | Meaning |
|---|---|
| `pkt/s` | Mouse / gamepad packets processed per second: the raw report count the app actually receives. |
| `batch` | Packets read in batches with `GetRawInputBuffer`. This is the normal path. |
| `single` | Packets read one by one through `WM_INPUT` messages. A high value can mean the thread is not keeping up. |
| `software` | Device-less packets generated in software (e.g. `SendInput`). They are ignored by the measurement. |
| `background %` | Share of packets that Windows delivered as "app is in the background". Above zero, Windows may be throttling input. |
| `avg move` | Average \|dx\|+\|dy\| per packet. Coalesced packets look larger. |
| `max batch` | Most packets returned by a single read. If it grows, the thread is lagging. |
| `idle wakes` | Times the thread woke up without data (per second). |
| `other msgs` | Other messages that came out of the raw input queue (total since launch). |
| `CPU` | Logical processor the input thread runs on. On hybrid CPUs `(P-core)` or `(E-core)` is appended; running on an E-core can cause low readings. |

With no data yet, the line shows "DIAGNOSTICS · collecting…". Move the mouse and the values fill in.

> **SmartScreen warning:** The app is not code-signed, so Windows may show "Windows protected your PC" on first launch. Click **More info → Run anyway**. The full source code is in this repository.

### How it works
**Mouse:** While moving, a mouse sends one HID report per polling cycle. The app receives these reports via Windows Raw Input on a dedicated high-priority thread. It divides the number of reports in each 100 ms window by the real elapsed time measured with `QueryPerformanceCounter`. A mouse cannot report faster than its configured rate, so the mode is the smallest standard rate that fits the highest sustained-motion windows of the last 60 seconds (isolated spikes are discarded). Reports are read in batches with `GetRawInputBuffer`; device arrival and removal come from Windows PnP notifications rather than the Raw Input queue, because Raw Input's device notifications are incompatible with batched reads and can clog the queue.

**Gamepad:** Same method as the mouse: HID reports are counted in 100 ms windows. A DualSense or DualShock 4 reports continuously because of its gyro data, while Xbox controllers only report when something changes, so keep the sticks moving during the test. Over USB, a Switch Pro controller sends nothing until a program such as Steam initializes it; the app never sends commands to the controller, so it shows a hint in that case. Bluetooth gamepads can run at non-standard rates, so the mode is the closest standard rate to the measured value; if it is more than 15% off, the measured value is shown as is.

**Keyboard:** A keyboard only sends a report when a key changes state; there is no continuous stream. However, two separate reports can never be closer together than one polling interval: 1 ms at 1000 Hz, 0.125 ms at 8000 Hz. Pressing many keys at once with your palm creates many short intervals. In the histogram they cluster at multiples of the polling interval, and the leftmost cluster gives the report interval. Windows sometimes delivers two reports together, so a few intervals can look shorter than they really were; the app therefore does not trust the single shortest interval but looks at the **density of the cluster** around each standard rate. The result is the fastest rate with a dense enough cluster. For USB devices the app also reads, from the device's USB descriptor, how often the host can poll it at most (Full-Speed: up to 1000 Hz, High-Speed: up to 8000 Hz) and never reports the keyboard above that limit. The limit is also shown in the device line. Windows processes key events one at a time (programs that install keyboard hooks add to this), so two events usually arrive at least ~0.3–0.5 ms apart; rates above roughly 2000 Hz therefore cannot be told apart. When the result reaches that floor and the USB link allows a higher rate, it is shown as **"at least X Hz"**. The keyboard result is therefore an **estimate**. With few samples it is shown as "at least X Hz" and becomes definite as more samples arrive.

### Tips for accurate results
- Keep the window **in the foreground**. Windows may throttle mouse input to background apps.
- Plug the mouse or receiver into a **rear motherboard USB port**; avoid hubs and front-panel ports.
- At 8000 Hz, slow movement reads lower. This is expected, because the mouse only reports when there is movement.
- Set the polling rate in the device's own software (Razer Synapse, Logitech G HUB, etc.).

### Privacy & security
- No network access, doesn't touch the registry, and needs no administrator rights. It only writes its settings (`%APPDATA%\PollingRateTest\settings.ini`) and the recording / export files you start (`Documents\PollingRateTest`).
- **The keyboard is only measured while the KEYBOARD tab is open and the window is in the foreground.** If the on-screen panel shows the keyboard, only the key event **count** is also taken in the background for the panel; no intervals are measured.
- **Which key was pressed is never stored.** Only the time between events is kept. From the mouse, only the report count is used. From a gamepad, only the report count, report ID and size are used; button and stick states are not read.
- Synthetic input (`SendInput`) is ignored.
- DLLs are loaded only from `System32` (DLL-hijacking protection). The exe is built with CFG, CET, ASLR, DEP and `/sdl` hardening.

### Building from source
Requirement: **Visual Studio 2022 Build Tools** with the "Desktop development with C++" workload.

```bat
build.bat
```

Every run creates a new date- and time-stamped exe in `output\`, for example `PollingRateTest_20261127_174226.exe`. Use `build.bat /nopause` to skip the final pause.

---

## Proje yapısı / Project structure

| Dosya / File | Açıklama | Description |
|---|---|---|
| `src/app.h` | Ortak tipler, sabitler, paylaşılan durum ve fonksiyon bildirimleri | Shared types, constants, state and function declarations |
| `src/main.c` | Giriş noktası, pencere, mesaj döngüsü, simge | Entry point, window, message loop, icon |
| `src/input.c` | Raw Input yakalama iş parçacığı (fare + klavye + kumanda) | Raw Input capture thread (mouse + keyboard + gamepad) |
| `src/devinfo.c` | Marka/model tespiti (HID dizgileri, VID ve kumanda tabloları, CfgMgr32) | Brand/model detection (HID strings, VID and gamepad tables, CfgMgr32) |
| `src/padlist.h` | Bilinen kumanda tablosu (SDL'den üretilir) | Known gamepad table (generated from SDL) |
| `src/stats.c` | Fare / kumanda hız istatistikleri ve klavye aralık tahmini | Mouse / gamepad rate statistics and keyboard interval estimation |
| `src/ui.c` | GDI ile tüm çizim: istatistikler, grafik, histogram, tablo | All GDI rendering: stats, graph, histogram, table |
| `src/logger.c` | Uzun süreli CSV kaydı ve JSON dışa aktarma | Long-term CSV recording and JSON export |
| `src/overlay.c` | Ekran paneli (şeffaf, her zaman üstte) | On-screen panel (transparent, always on top) |
| `src/settings.c` | Ayarların kaydı (`settings.ini`) | Persisted settings (`settings.ini`) |
| `src/version.h` | Tek sürüm kaynağı (exe ve dışa aktarma) | Single version source (exe and export) |
| `src/security.c` | Güvenli DLL yükleme | Secure DLL loading |
| `src/app.rc` | Exe ikonu ve sürüm bilgisi | Exe icon and version information |
| `src/app.ico` | Uygulama ikonu | App icon |
| `docs/llms.txt` | Yapay zeka araçları için proje özeti | Project summary for AI tools ([llms.txt](https://llmstxt.org)) |
| `tools/gen-padlist.py` | `src/padlist.h` dosyasını SDL'in `controller_list.h` dosyasından üretir | Generates `src/padlist.h` from SDL's `controller_list.h` |
| `tools/make-icon.ps1` | `app.ico` dosyasını yeniden üretir | Regenerates `app.ico` |
| `build.bat` | MSVC derleme betiği | MSVC build script |

## Teşekkür / Acknowledgements

**🇹🇷** Kumanda model tablosu (`src/padlist.h`), [SDL](https://github.com/libsdl-org/SDL) projesindeki `controller_list.h` dosyasından üretilmiştir (Copyright © Valve Corporation, zlib lisansı).

**🇬🇧** The controller model table (`src/padlist.h`) is generated from `controller_list.h` in the [SDL](https://github.com/libsdl-org/SDL) project (Copyright © Valve Corporation, zlib license).

## Lisans / License

**🇹🇷** Ticari olmayan amaçlarla herkes ücretsiz kullanabilir. Kaynak kodu ise **referans vermek koşuluyla** ticari kullanım dahil her amaçla ücretsiz kullanılabilir, değiştirilebilir ve dağıtılabilir. Referans verildikten sonra başka bir koşul yoktur. Ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.

**🇬🇧** Free for anyone to use for non-commercial purposes. The source code may be used, modified and distributed for any purpose, including commercial use, free of charge **as long as attribution is given**. Once credited, there are no further conditions. See [LICENSE](LICENSE) for details.

Örnek referans / Example credit:

```
Based on Polling Rate Test by rusenorcun
https://github.com/rusenorcun/PollingRateTest
```
