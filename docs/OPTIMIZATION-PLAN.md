# Optimizasyon Planı / Optimization Plan (v1.1.x)

Kural: **ölçüm yolu değişmez.** Giriş iş parçacığının veri varken çalışan kodu
(GetRawInputBuffer döngüsü, 100 ms pencere, klavye spin) ve istatistik algoritmaları
olduğu gibi kalır. Kazanç arayüz ve boşta çalışma tarafından gelir.

Başlangıç ölçümü (boşta, fare tabı, 15 sn): tek çekirdeğin **%3,75**'i.

| # | Sorun | Çözüm | Dosya |
|---|-------|-------|-------|
| 1 | Pencere hiçbir şey değişmese de 30 FPS yeniden çiziliyor. | Kirli sayaç (`g_uiGen`): giriş iş parçacığı veri geldiğinde / pencere kapanırken, cihaz iş parçacığı bilgi güncellediğinde artırır. Zamanlayıcı yalnızca sayaç değiştiyse veya 250 ms nabız dolduysa çizer (400 ms "aktif" sönmesi ve odak uyarısı için). | main.c, input.c, app.h |
| 2 | Giriş iş parçacığı boşta saniyede ~200 kez uyanıyor (5 ms üst sınır). | Önceki ve mevcut pencerede hiç paket yoksa pencere sonuna kadar uyu. Giriş gelince `MWMO_INPUTAVAILABLE` zaten hemen uyandırır; veri varken 5 ms sınırı aynen kalır. | input.c |
| 3 | Her karede `g_cs` altında tüm cihazlar (cihaz başına ~9 KB) kopyalanıyor; kilit TIME_CRITICAL giriş iş parçacığıyla paylaşılıyor. | Yalnızca aktif sekmenin türündeki cihazlar tam kopyalanır, diğerlerinin sadece `type` alanı. | ui.c |
| 4 | Klavye sekmesinde her kare, her klavye için 32 KB aralık kopyası + 8192 elemanlı `qsort` (`ComputeKb`) iki kez (satır + seçili). | Cihaz başına önbellek: (`ivHead`, `ivLen`, `kbEvents`, `usbMaxHz`) değişmediyse kopya ve `ComputeKb` atlanır. | ui.c |
| 5 | Grafik kalemi her karede oluşturulup siliniyor. | Kalem bir kez oluşturulur. | ui.c |

## Sonuç

- Derleme: uyarısız (`/W3`).
- Boşta CPU, 10 sn, önce → sonra (ölçüm sırasında bilgisayar kullanılıyordu, mutlak
  değerler gürültülü; 3 çiftin hepsinde aynı yön): %2,97 → %1,09 · %8,74 → %2,50 · %14,37 → %4,52.
- İşlevsel: açılış, fare / klavye / kumanda sekmeleri, Sıfırla ve sekmeye geri dönüş
  pencere görüntüsüyle doğrulandı.
- Elle doğrulanacak: 8000 Hz fare ve avuç-basma klavye ölçümünün önceki sürümle aynı sonucu vermesi.

Test: derleme (`build.bat /nopause`), boşta CPU karşılaştırması (önce/sonra),
uygulamanın açılıp çalıştığı, sekme geçişi ve hareket ile grafiğin güncellendiği.
