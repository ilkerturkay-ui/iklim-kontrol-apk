// =====================================================================================
// PROJE: BİTKİ BÜYÜTME ODASI / İKLİM KONTROL DENETLİĞİ
// GELİŞTİRİCİ: Dr. Öğr. Üyesi İLKER TÜRKAY
// AÇIKLAMA: ESP8266 tabanlı, sıcaklık, nem, basınç ve ışık verilerini sensörlerden
// okuyarak EEPROM'a kaydedilmiş hedeflere göre röleleri yöneten akıllı otomasyon sistemi.
// Ayrıca bir web arayüzü sunar, ThingSpeak'e veri yollar ve E-Posta ile uyarır.
// =====================================================================================
//
// V4.1 DUZELTMELERI (14.09.2026, kod denetimi sonrasi) ----------------------------------
// EEPROM Ayarlar yapisi DEGISMEDI: mevcut kayitli ayarlar korunur, fabrika sifirlama gerekmez.
//  1) Saat: setup'ta ModeUygula(), setTimeOffset(10800)'dan once calistigi icin acilista RTC
//     UTC'ye (3 saat geri) ayarlaniyordu; setup'taki NTP blogu 60 sn kurali yuzunden hic
//     calismiyordu. -> Saat farki NTPClient kurucusunda veriliyor, NTP tek yardimcidan
//     (NtpSenkronEt) tam epoch ile yapiliyor.
//  2) RTC yokken `now` hic ilerlemiyordu (saat kalici 00:00 -> aydinlatma hic yanmiyordu).
//     -> Yazilim saati (SaatiOku). RTC okumasi aralik + sureklilik denetiminden geciyor,
//     DS3231 pil kaybi (lostPower) algilaniyor. Hic gecerli saat yoksa fotoperiyot suresi
//     korunarak gunduz baslangicindan tahmini calisilir; web'den "Saati Bu Cihazdan Ayarla".
//  3) NTP erisilemezse (UDP 123 engelli ag) dongu her turda ~1 sn bloklaniyordu.
//     -> Basarisizlikta 5 dk bekleme, basarida 6 saatte bir senkron.
//  4) HTU21D tek hatali okumada kontrol aninda BME280'e geciyor, isitici/nem roleleri
//     ~1 sn'lik darbelerle cirpiniyordu. -> Art arda 5 hata olmadan sensor arizali sayilmaz,
//     arada son gecerli deger kullanilir; %100-110 nem 100'e kirpilir. Yedek sensorde
//     kanopi sicakligi son olculen T1-T2 gradyaniyla, bagil nem ayni buhar basinciyla
//     tahmin edilir. Mutlak isitici kesmesi (MUTLAK_SICAKLIK_KESME) eklendi.
//  5) E-postalar role yaziminden ONCE gonderiliyordu (nem alma fani mail suresi kadar gec
//     aciliyordu). -> Roleler once yazilir, tur basina en fazla 1 mail denenir. Gunluk rapor
//     basarisizsa rapor dakikasi boyunca her saniye denenip cihazi kilitliyordu -> 5 dk
//     arayla en fazla 3 deneme, rapor saatinden sonraki 60 dk icinde.
//  6) AP modunda SSID listesi kayitli agi ada gore degil BSSID'ye gore seciyordu; baska bir
//     ayar kaydedilirken SSID sessizce listedeki ilk (komsu) agla degisiyordu. Gizli ag icin
//     "--Gizli Ağ--" metni SSID olarak kaydediliyordu. -> Varsayilan secenek "Mevcut agi koru",
//     gizli aglar listelenmez. AP modunda ag secilmeden yapilan kayit apMode'u bozmaz.
//  7) Kaydet/sifirla/yanlis sifre sonrasi POST'a 200 donuluyordu (F5 formu yeniden gonderiyor,
//     sifirla onayini atliyordu). -> Post/Redirect/Get + sayfada durum mesaji.
//  8) CSRF: yetki yalnizca IP'ye bagliydi. -> Giriste rastgele oturum anahtari, her POST'ta denetim.
//  9) Iki sensor birden arizaliyken VPD/terleme indeksi 0 olarak ThingSpeak'e gidiyordu.
//     -> NAN; buluta gonderilmez, arayuzde "--".
// 10) Sera modunda lamba LDR'yi aydinlatinca 120 sn acik/120 sn kapali cevrim olusuyordu.
//     -> Lamba acilisinda olculen lamba katkisi kapatma kararindan dusulur.
// 11) Ters gradyan uyarisi lamba durumuna degil gunduz penceresine bagliydi. -> Lamba en az
//     10 dk acikken degerlendirilir, histerezisli.
// 12) Kucukler: buton 2-10 sn birakilinca mod degisiyordu (artik iptal); ldrEsik=95'te lamba
//     hic kapanmiyordu (ust sinir 90); liste disi kayitli degerler kayitta sessizce
//     degisiyordu; AP'ye bagli istemci varken 10 dk'da bir ag kesiliyordu; hata kaynakli AP
//     donusu EEPROM'a yaziliyordu; kanal adi cekilemezse her gonderimde tekrar deneniyordu;
//     </td><tr> HTML hatasi; WiFi.persistent(false).
// 13) Yama incelemesi sonrasi (ikinci tur): NTP'nin sifir zaman damgali (hiz siniri) yaniti 2036
//     olarak RTC'ye yaziliyordu -> ust sinir; internetsiz Wi-Fi'de NTP DNS beklemesi 7-11 sn
//     -> 2 sn on cozum; RTC sapma sayaci ardisik degildi; rapor penceresi icinde yeniden baslatma
//     kopya rapor gonderiyordu -> gonderilen gun Ayarlar yapisinin arkasindaki 1 baytta; pencere
//     gece yarisini asamiyordu; yedek sensor tahmini lamba anahtarlamasi sonrasi gecici farki
//     dondurabiliyordu; iki sensor birden arizaliyken uyari gitmiyordu -> SensorArizaMailiAt;
//     LDR doyumunda lamba gun boyu kapanmayabiliyordu -> katki ust siniri; hata kaynakli AP
//     "Kaydet" ile EEPROM'a yaziliyordu -> kaliciApMode; hata kaynakli AP'de bagli istemci varken
//     kayitli aga hic donulmuyordu; sifresiz ve gizli aga baglanilamiyordu; LCD'de yedek sensor "~".
//
// V4.2 (19.10.2026, mobil uygulama baglantisi) ------------------------------------------
// EEPROM Ayarlar yapisi DEGISMEDI.
//  1) Mobil uygulama (Capacitor APK) cihaza yerel agdan hic baglanamiyordu: ana sayfa CORS
//     basligi tasimadigi icin WebView yaniti okuyamiyordu; okuyabildigi durumda da ayni
//     algilayici etiketi nem/sicaklik/basinc bolumlerinde tekrar ettiginden sicaklik yerine nem
//     okunuyordu. -> GET /json: yetkisiz okunabilen olcumleri (sifre/anahtar icermez) JSON olarak,
//     Access-Control-Allow-Origin: * ile dondurur. Ayar degistirmez.
//  2) Telefon erisim noktasina bagli ogrenci telefonlari http://sera.local adresini acamiyordu,
//     IP ile aciliyordu. Asil neden cihaz degil istemci: Android tarayicilarinin cogu .local
//     (mDNS) adlarini cozmez; telefon erisim noktalari da istemciler arasi multicast'i cogu
//     zaman iletmez. Cihaz tarafindaki eksikler giderildi: (a) SDK kendiliginden yeniden
//     baglandiginda (yeni IP) mDNS yeniden baslatilmiyordu -> GotIP olayi; (b) DHCP adi
//     "ESP-XXXXXX" idi -> WiFi.hostname(mdnsAdi), yerel DNS sunan modemlerde http://sera/ calisir;
//     (c) yerel IP ThingSpeak durum alanina ve /json'a yazilir, mobil uygulama cihazi IP ile
//     otomatik bulur. Tarayicidan erisimde guvenilir yol LCD'deki IP adresidir.
//  4) ThingSpeak gonderimi art arda basarisiz olunca (aga baglanamama, zaman asimi, entry_id=0, WiFi kopmasi)
//     yalnizca seri porta yaziliyordu; LCD son BASARILI saati gosterdigi icin sorun fark edilmiyordu.
//     -> 3 art arda hatada LCD'de saat yerine "HATA!" yanip soner; /json bulutHata ve bulutSonBasariSn verir.
//  3) Uygulama ayarlari GET /kaydet?... ile gonderiyordu; cihazda bu adres yoktu (hep 404).
//     "Saati senkronla" cihaza hic istek atmiyordu. -> POST /api/giris (sifre -> oturum
//     anahtari), POST /api/ayar (yalnizca otomasyon alanlari; ag/sifre/anahtar/e-posta
//     degistirilemez), POST /api/saat (yerel epoch). Yazmalar web formuyla ayni oturum + anahtar
//     denetiminden ve ayni sinirlardan gecer; sifre denetimi (kaba kuvvet kilidi dahil) ve
//     sayisal alanlar ortak fonksiyonlara (GirisDene, SayisalAyarlariUygula) alindi.
//
// V4.3 (19.10.2026, ThingSpeak uzerinden imzali uzaktan ayar) -----------------------------
// EEPROM Ayarlar yapisi DEGISMEDI (fabrika sifirlama gerekmez). Yeni UzakErisim blogu rapor
// gunu baytinin ARKASINA eklendi; eski kayitlarda isaret tutmadigi icin "eslesmemis" baslar.
//  1) Ayri bir ThingSpeak "Komut" kanalinin field1'i 2 dk'da bir okunur (son 5 kayit). Komut
//     HMAC-SHA256 ile imzalidir; anahtar yalnizca yerel agda /api/uzak-eslestir ile (oturum +
//     anahtar denetimli) uretilir. Sira numarasi (kalici), son kullanma (UTC, <= 20 dk), cihaz
//     kimligi denetlenir; saat gecersizse komut reddedilir. Yalnizca otomasyon alanlari
//     degisir (SayisalAyarlariUygula sinirlari), ag/sifre/anahtar/e-posta degistirilemez.
//  2) Sonuc veri kanalinin status alanina "<ip>|ack:<sira>" veya "<ip>|red:<sira>:<sebep>" olarak
//     yazilir; /json da uzak erisim durumunu verir. Web arayuzunden komut kanali ayarlanir ve
//     "Uzaktan erisimi sifirla" ile kayip telefonun anahtari gecersiz kilinir.
//  3) SayisalAyarlariUygula artik bir ayar kaynagi (web formu/yerel API veya uzaktan komut) alir.
//
// V4.4 (20.10.2026, coklu telefon) ---------------------------------------------------------
//  1) Uzaktan ayar en fazla 5 telefonla eslesebilir. Eskiden tek gizli anahtar vardi; ikinci telefon
//     eslesince birincinin anahtari gecersiz oluyordu. -> Her telefonun kendi yuvasi (ad, anahtar,
//     sira numarasi) var; kaybolan telefon tek basina silinir. Komut bicimi v2: yuva numarasi icerir
//     (v2|cihazId|yuva|sira|sonKullanma|ayarlar|imza). V4.3'un tek eslesmesi 1. yuvaya tasinir.
//  2) Web sayfasinda herhangi bir kutuda Enter'a basmak, formdaki ILK gonder dugmesini tetikler;
//     V4.3'te bu "Uzaktan Erisimi Sifirla" dugmesiydi (yanlislikla tum eslesme silinebilirdi).
//     -> Silme dugmeleri gonder dugmesi degil; onayli JavaScript ile gizli alani doldurup gonderir.
//  3) /api/uzak-sil: uygulama kendi yuvasini yerel agdan (oturum + anahtar) silebilir.
//
// V4.5 (21.10.2026, 10 telefon + sureli eslesme) -------------------------------------------
//  1) Telefon yuvasi 5 -> 10. V4.4 (5 yuva) ve V4.3 kayitlari tasinir; tasinan eslesmeler suresizdir.
//  2) Sureli eslesme: eslestirmede "sureDk" verilirse yuva, CIHAZIN saatiyle hesaplanan bitis anina
//     kadar komut kabul eder (telefonun saati degistirilse de etkisizdir). Bitince komut "bitti"
//     sebebiyle reddedilir. Saat gecersizken sureli yuva komut kabul etmez. Suresi dolan yuvalar yeni
//     eslestirmede yeniden kullanilir (yuvalar dolup kalmaz). Web sayfasinda kalan sure, "+1 saat"
//     uzatma ve "Sureli eslesmeleri simdi bitir" (suresiz yonetici telefonlarina dokunmaz).
//
// V4.5.1 (21.10.2026, komut kanali korumasi) -------------------------------------------------
//  1) Eslestirme, baska telefonlar eslesmisken cihazin komut kanalini farkli bir numarayla EZEMEZ
//     (409 "kanal" + cihazdaki kanal). Yanlis kanal (or. veri kanali) girilen tek bir telefon tum
//     telefonlarin uzaktan ayarini sessizce bozuyordu. Kanal web sayfasindan degistirilir.
//  2) Firmware surumu web sayfasi basliginda gorunur (FIRMWARE_SURUM).
//
// V4.6 (21.10.2026, duyarli web arayuzu + denetim) -------------------------------------------
//  1) Web arayuzu (ayar sayfasi) telefon ekranina sigar: dar/dikey ekranda etiket ve deger alt
//     alta dizilir, yatay ekranda iki sutun kalir; dosya secici, uzun SSID/anahtar metinleri ve
//     dugmeler sayfayi saga tasirmaz.
//
// V4.7 (21.10.2026, denetim sonrasi) --------------------------------------------------------
// Ayarlar yapisi DEGISMEDI. Uzak erisim kaydi URK3 -> URK4 (yuva sahibi alani eklendi); V4.5/V4.6
// eslesmeleri acilista tasinir, telefonlarin yeniden eslesmesi GEREKMEZ. (V4.6'ya geri donulurse
// uzak erisim kaydi taninmaz ve tum eslesmeler silinir.)
//  1) ThingSpeak hic yapilandirilmamisken (fabrika Write Key'i "AAAAAAAAA") her dakika gonderim
//     deneniyor, ThingSpeak reddedince LCD'de surekli "HATA!" yanip sonuyor, dongu her dakika bosuna
//     bloklaniyordu. -> Write Key 16 karakter degilse gonderim yapilmaz ve hata sayilmaz.
//  2) ThingSpeak yaniti yalnizca o an tamponda olan baytlar kadar okunuyordu; govde (entry_id)
//     basliklardan ayri bir TCP parcasinda gelirse basarili gonderim "hata" sayiliyordu.
//     -> Yanit, sunucu baglantiyi kapatana kadar (en fazla 5 sn) okunur.
//  3) Uzaktan komut onayi: (a) durum alanina yalnizca SON komutun sonucu yaziliyordu; ayni 2 dk'lik
//     turda iki telefonun komutu islenince ilkinin onayi kayboluyordu. (b) Onay, siradaki olagan
//     ThingSpeak gonderimini (1-15 dk) bekliyordu; uygulama 8 dk bekledigi icin 10-15 dk aralikta
//     "yanit gelmedi" diyordu. (c) Son 5 komut okunuyordu; 15 sn yazma kuraliyla 2 dk'da 8 komut
//     gelebilir (sinifta 10 telefon). -> Turdaki tum sonuclar "|ack:..|red:.." olarak yazilir; yeni
//     sonuc varsa gonderim one alinir (onceki gonderimden en az 20 sn sonra); son 8 komut okunur.
//     Yanit akarken okunur ve kanal bilgisi atlanir (uzun kanal aciklamasi en yeni komutlari kesmez).
//  4) "tel" ile yeniden eslesme, yuva suresi dolup baska telefona verildikten sonra eski telefon
//     tarafindan kullanilinca yeni sahibinin anahtarini eziyordu. -> Her yuvada eslesen uygulamanin
//     Kurulum Kimligi saklanir; yuva yalnizca ayni kimlige (V4.6 eslesmelerinde ayni ada) yeniden
//     verilir. Web sayfasinda telefonun Kurulum Kimligi gorunur (verilen_kodlar.csv ile eslestirilir).
//  5) Yonetici sifresi fabrika degerindeyken (1234) web sayfasinda uyari. /api/giris CORS'a acik
//     oldugundan ayni agda acilan herhangi bir web sayfasi bu sifreyle ayar degistirebilir.
//  6) Derleyici uyarilari giderildi (char karsilastirmasi, snprintf tampon boyutlari).
//
// V4.7.1 (21.10.2026, komut kanali = veri kanali) ----------------------------------------------
// Ayarlar ve uzak erisim kaydi DEGISMEDI.
//  1) Web sayfasindaki "Komut Kanali ID" alanina ThingSpeak VERI kanalinin numarasi yazilabiliyordu.
//     Cihaz bu durumda komutlari sicaklik kayitlarinin (field1) arasinda ariyor, hicbirini bulamiyor ve
//     uzaktan ayar sessizce hic calismiyordu (sahada gorulen ariza: komut kanali = 712357 = veri kanali).
//     -> Komut kanali veri kanaliyla (Channel ID) ayni olamaz: web formu kaydetmez ve uyarir, eslestirme
//     409 "kanal_veri" ile reddeder. Bu durumdaki cihazda komut okunmaz, web sayfasi kirmizi uyari verir.
//  2) V4.5.1 korumasi (baska telefonlar eslesmisken telefon komut kanalini degistiremez) kesin yanlis
//     kanali da koruyordu; hatayi telefondan duzeltmek mumkun degildi. -> Mevcut kanal veri kanaliysa
//     eslestirme onu duzeltebilir.
//
// V4.8.0 (01.12.2026, sera gunes rejimi: gun dogumu/batimi + dogal isik egrisi) -----------------
// Ayarlar yapisi, uzak erisim kaydi ve komut bicimi DEGISMEDI; fabrika sifirlama ve yeniden eslesme
// GEREKMEZ. Yeni "GNS1" kaydi UzakErisim'in ARKASINA eklendi (isaret yoksa Kirsehir + dogal egri ile
// ilklendirilir). Bitki Odasi modunda ve saat gecersizken davranis V4.7.6 ile AYNIDIR.
//  1) Sorun: Sera modunda gunduz/gece manuel saatlerle (or. 05-20) belirleniyordu; Aralik'ta gunes
//     17:20'de batmisken 20:59'a kadar "gunduz" sayiliyor, karanlikta yetersiz isik uyarisi/takviye
//     uretiliyordu. -> Sera modunda (saat gecerliyken) gunduz rejimi enlem/boylam/gun-yilindan NOAA
//     yontemiyle hesaplanan gun dogumu-gun batimi penceresidir (UTC+3, +-2 dk). Aydinlatma ve
//     gunduz/gece sicaklik-nem hedefleri bu pencereyi izler; manuel saatler yalnizca saat gecersizse
//     (RTC/NTP/web yok) kullanilir. Konum web formundan: 81 il listesi veya elle enlem/boylam.
//  2) Sera aydinlatma takviyesi (web: "Sera Aydinlatma Takviyesi"):
//     - Dogal isigi izle (varsayilan): esik = ldrEsik x sin(gunes yuksekligi)/sin(o gunun ogle
//       yuksekligi). Ogle vaktinde ldrEsik, ufukta 0; sabah/aksam beklenen azalma takviye istemez,
//       yalnizca olculen isik BEKLENENDEN dusukse (bulut vb.) lamba acilir. Gun batiminda rejim biter.
//     - Sabit esik: gun dogumundan batimina ldrEsik; esigin altinda (sabah/aksam dahil) hemen takviye.
//  3) /json: gunesRejimi, gunDogumuDk, gunBatimiDk, gunesYukseklik, seraIsikModu, etkinLdrEsik, enlem,
//     boylam. LCD satir 3'te sera gunes rejiminde parantez icinde gun dogumu/batimi saati gorunur.
//     Konum/mod yalnizca cihazin kendi web formundan (yonetici oturumu) degisir; mobil API ve uzaktan
//     komut bu alanlari degistiremez. Bilgisayar testi: firmware/tests/gunes_test.sh
//
// V4.7.6 (09.11.2026, hizli gosterim modu + ag islemi korumalari) ----------------------------------
// Ayarlar yapisi (EEPROM), uzak erisim kaydi ve komut bicimi DEGISMEDI; fabrika sifirlama ve yeniden
// eslesme GEREKMEZ. Hizli mod KAPALIYKEN (varsayilan) zamanlama V4.7.5 ile aynidir.
//  1) HIZLI (GOSTERIM) MODU - istege bagli, web sayfasindan acilir: "Veri Gonderme Sikligi" listesine
//     "20 sn (hizli gosterim modu)" secenegi eklendi (tsVeriGondermeSikligi = 0; eskiden gecersiz olan
//     deger). Aciksa veri kanali 20 sn'de, komut kanali 15 sn'de bir islenir; uzaktan ayarin onayi
//     ~3 dk yerine en gec ~40 sn'de buluta cikar. Gerekce: stant gosteriminde 2 dk'lik komut okuma
//     araligi cok yavas kaliyordu. ThingSpeak ucretsiz hesap ayni kanala 15 sn'den sik YAZIMI reddeder
//     (20 sn pay birakir; 10 sn mumkun degil); OKUMA icin sure siniri ve mesaj kotasi yoktur.
//     Mod yalnizca cihazin kendi web formundan (yonetici oturumu) acilir; mobil uygulama API'si ve
//     uzaktan komut bu alani 0 yapamaz. V4.7.5'e geri donulurse 0 degeri 1 dk'ya duzeltilir.
//     BEDELI (bu yuzden varsayilan KAPALI, gosterim bitince 1 dk'ya alin):
//       - Mesaj: 20 sn = gunde ~4.200, yilda ~1,5 milyon (ucretsiz hesap ~3 milyon/yil, HESAP basina).
//       - Veri trafigi ~6 kat (ayda ~1 GB; ev internetinde onemsiz, telefon erisim noktasinda onemli).
//       - Ana dongu dakikada ~7 kez (toplam ~5-6 sn) ag icin bloklanir (olagan modda ~1,5 kez).
//       - Kayit sikligi 3 kat: sabit "kayit sayisi" ile cizilen grafikler 1/3 sure gosterir; ThingSpeak
//         tek istekte en cok 8000 kayit verir (20 sn'de ~44 saat).
//  2) Hata durumunda geri cekilme: hizli modda art arda 3 gonderim ya da 3 komut okuma hatasi olursa
//     (internet kesik, ThingSpeak yanitsiz) araliklar olagan degerlere (veri 1 dk, komut 2 dk) doner;
//     ilk basarili islemde hizli araliklara geri gelinir. Aksi halde internet kesikken dongunun
//     yaklasik yarisi DNS/baglanti zaman asiminda (her biri 4-5 sn) gecerdi (V4.7.5'te ~%12).
//  3) Ag islemleri art arda calisamaz (HER IKI MODDA): bir ThingSpeak gonderimi, komut okumasi veya NTP
//     senkronundan sonra en az bir SensorOku()+KararVer() turu tamamlanmadan yenisi baslamaz. Eskiden
//     zamanlayicilar islemin BASINDA kuruluyordu; islem kendi araligindan uzun surerse (yanit vermeyen
//     sunucu) biter bitmez yeniden baslayabiliyor ve her seferinde SensorOkumaZamani tazelendigi icin
//     roleler son durumlarinda kalarak kontrol turu hic calismayabiliyordu. 1-2 dk'lik araliklarda bu
//     pratikte olusmuyordu; 15-20 sn'lik araliklarda mumkundu.
//  4) Zamanlayicilar islemin BITISINDEN sayilir (HER IKI MODDA). Yavas bir gonderimin sunucuya varisi ile
//     bir sonrakinin varisi arasi 15 sn'nin altina dusup ThingSpeak'in kaydi reddetmesi (entry_id=0)
//     boylece onlenir (V4.7'deki "one alinan gonderim" icin de gecerliydi).
//  5) /json: "hizliMod", "tsGonderimSn", "komutOkumaSn" (o an gecerli araliklar), "komutHata" ve bellek
//     izleme alanlari "bosBellek", "enBuyukBlok" eklendi. "tsGonderimDk" hizli modda 0 doner.
//
// V4.7.5 (25.10.2026, LCD isik role isareti) ------------------------------------------------------
// Ayarlar, uzak erisim kaydi ve komut bicimi DEGISMEDI. Yalnizca karakter LCD satir 3:
//  1) Satir 3 basina aydinlatma rolesinin (role 4) anlik durumu eklendi: "+" = acik, "." = kapali
//     (Sck ve Nem satirlariyla ayni isaret mantigi). Ornek: "+Ayd:34(05-21) P:905".
//  2) En kotu durum (isik 100 + basinc 4 haneli) 21 sutuna tasar: bu durumda "P:" etiketindeki ":" atilir ("P1013").
//
// V4.7.4 (23.10.2026, LCD duzeni) ----------------------------------------------------------------
// Ayarlar, uzak erisim kaydi ve komut bicimi DEGISMEDI. Yalnizca karakter LCD duzeni:
//  1) Satir 0: IP -> "Ag:<ad>" -> mDNS (.local) -> (saat ayarsizsa) uyari, 5 sn'de bir, 20 sutunda ORTALANMIS.
//  2) Satir 3: "Ayd:34(05-21)" bitisik; basinc "P:905" sagda; aradaki bosluk hesaplanir.
//
// V4.7.3 (23.10.2026, ag adi) -------------------------------------------------------------------
// Ayarlar, uzak erisim kaydi ve komut bicimi DEGISMEDI.
//  1) Veri kanalinin durum alanina baglanilan Wi-Fi agi adi eklenir: "...|ay:...|ag:<ad>" ve /json
//     ciktisina "ag" alani eklenir. Mobil uygulama 4.9 Cihaz Ekrani'nda IP ve ag adini gosterir.
//
// V4.7.2 (23.10.2026, ayar ozeti) --------------------------------------------------------------
// Ayarlar, uzak erisim kaydi ve komut bicimi DEGISMEDI.
//  1) Veri kanalinin durum alanina cihazin gecerli ayarlarinin kisa ozeti eklenir:
//     "<ip>[|ack:..|red:..]|ay:<tg>,<tn>,<th>,<ng>,<nn>,<nh>,<gb>,<gc>" (sicaklik gunduz/gece/histerezis,
//     nem gunduz/gece/histerezis, gunduz ve gece baslangic saati). Mobil uygulama 4.9, Yetistirme
//     Rehberi'nin "cihaz su bitki icin ayarli" bilgisini bu ozetle dogrular: ayarlar cihazin dugmeleri
//     veya web sayfasindan elle degistirilirse bilgi tum telefonlarda gizlenir.
// =====================================================================================

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include <BME280I2C.h>
#include "SparkFunHTU21D.h"
#include <Wire.h>
#include <Arduino.h>
#include "I2C_LCD.h"
#include "RTClib.h"
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <ESP8266mDNS.h>      // http://<isim>.local sabit adresi (cekirdekte hazir)
#include <Crypto.h>           // V4.3: HMAC-SHA256 (cekirdekteki BearSSL)
#include <ESP_Mail_Client.h>  // E-Posta Gönderim Kütüphanesi

// --- DONANIM PİN TANIMLAMALARI ---
#define role_1_Pin D5  // nem+      (Nem Alma Cihazı / Fan Rölesi)
#define role_2_Pin D6  // nem-      (Nemlendirme Cihazı / Buhar Makinesi Rölesi)
#define role_3_Pin D8  // sıcaklık+ (Isıtıcı Rölesi)
#define role_4_Pin D7  // ışık+     (Aydınlatma / Bitki Gelişim Işığı Rölesi)

// --- RÖLE POLARİTESİ ---------------------------------------------------------
// DİKKAT: Aşağıdaki değerler kodun ÖNCEKİ davranışını korur (aktif-YÜKSEK kart).
// Kullandığınız röle kartı aktif-DÜŞÜK ise (piyasadaki opto-izoleli kartların
// çoğu böyledir) bu iki satırı yer değiştirin. Multimetre ile doğrulayın:
// röle boştayken pin gerilimi 0 V ise kart aktif-YÜKSEK, 3.3 V ise aktif-DÜŞÜK.
//
// NOT: role_3_Pin = D8 = GPIO15 bir boot-strapping pinidir ve açılış sırasında
// donanımsal olarak LOW'a çekilidir. Aktif-DÜŞÜK karta geçerseniz ısıtıcı her
// açılışta kısa süre çalışır; bu durumda ısıtıcıyı başka bir pine taşıyın.
#define ROLE_AKTIF HIGH
#define ROLE_PASIF LOW

inline void roleyiSur(uint8_t pin, bool acik) {
  digitalWrite(pin, acik ? ROLE_AKTIF : ROLE_PASIF);
}

inline void tumRoleleriKapat() {
  digitalWrite(role_1_Pin, ROLE_PASIF);
  digitalWrite(role_2_Pin, ROLE_PASIF);
  digitalWrite(role_3_Pin, ROLE_PASIF);
  digitalWrite(role_4_Pin, ROLE_PASIF);
}

// --- E-POSTA AYARLARI ---
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465


SMTPSession smtp;
unsigned long sonMailZamani = 0;
const unsigned long MAIL_BEKLEME_SURESI = 3600000;  // Aynı risk devam ediyorsa 1 saat bekle
// Gönderim başarısız olursa bu kadar sonra tekrar denenir (1 saat susmak yerine)
const unsigned long MAIL_YENIDEN_DENEME = 300000;  // 5 dakika

// --- GÜNLÜK RAPOR DEĞİŞKENLERİ ---
int sonRaporGunu = -1;  // Aynı gün içinde defalarca mail atmayı engeller


// --- KULLANILACAK NESNELERİN OLUŞTURULMASI ---
I2C_LCD lcd(39);
BME280I2C bme;
HTU21D HTU21d;
ESP8266WebServer server(80);
WiFiClient TSclient;
RTC_DS3231 rtc;
WiFiUDP ntpUDP;
// V4.1: Saat farki (UTC+3) kurucuda veriliyor. Eskiden setTimeOffset() setup'ta ModeUygula()'dan
// SONRA cagriliyordu ve acilistaki ilk NTP senkronu RTC'yi UTC'ye (3 saat geri) ayarliyordu.
#define SAAT_DILIMI_SN 10800  // V4.3: UTC+3; uzaktan komut son kullanma denetimi UTC ile yapilir
NTPClient timeClient(ntpUDP, "pool.ntp.org", SAAT_DILIMI_SN);

// --- KONTROL VE ZAMANLAMA DEĞİŞKENLERİ ---
bool ModeDegissinmi = false;
unsigned long VeriGonderimZamani;
unsigned long SensorOkumaZamani;
unsigned long EkranGosterimZamani;
unsigned long WapAdminBaglanmaZamani;
String webSayfasiBasligi = "İklim Kontrol Denetliği";  // Başlangıçtaki varsayılan başlık
bool baslikGuncellendi = false;                        // Başlığın sadece bir kez çekilmesini sağlayan bayrak

// --- SENSÖR VERİLERİNİ TUTAN DEĞİŞKENLER ---
float pres;
float tempBME;
float tempHTU;
float nemHTU;
float nemBME;
uint8_t isik;
float cigNoktasi = 0.0;
bool fungalRisk = false;

// --- EDGE (CIHAZ-USTU) HESAPLANAN FIZYOLOJIK DEGISKENLER ---
float vpd = 0.0;             // Vapor Pressure Deficit (kPa) - kanopi (T1/HTU21D) referansli
float mutlakNem = 0.0;       // Absolute humidity (g/m^3) - kanopi
float spesifikNem = 0.0;     // Specific humidity (g/kg) - kanopi, BME280 basinci ile
float terlemeIndeksi = 0.0;  // Goreli transpirasyon surukleyici indeks (0-100)

// --- T1-T2 TERMAL GRADYAN (CIFT SENSOR DENETIMI) ---
float termalGradyan = 0.0;       // dT = tempHTU(kanopi) - tempBME(golge)
bool termalGradyanRiski = false;  // dT ust esigi asti veya beklenmedik isaret
unsigned long sonGradyanMailZamani = 0;
bool sensorArizaRiski = false;   // NaN / aralik-disi sensor degeri
unsigned long isikSonDegisim = 0;// Aydınlatma rölesi anti-short-cycle sayacı
const unsigned long ISIK_MIN_BEKLEME = 120000UL;  // 2 dakika
bool mdnsAktif = false;          // mDNS yayını başlatılabildi mi
// V4.2: SDK'nin kendiliginden yeniden baglanmasi (or. telefon erisim noktasi kapanip acilinca)
// yeni bir IP getirebilir; mDNS eskiden yalnizca ClientModeBegin()'de baslatildigi icin bu
// durumda eski IP'yi duyurmaya devam ediyordu. IP alininca bayrak kalkar, loop() yeniden baslatir.
WiFiEventHandler ipAlindiOlayi;
volatile bool mdnsYenidenBaslat = false;

// --- V4.1: NTP ZAMANLAMASI ---
// Eskiden NTP basarisizsa loop her turda forceUpdate() ile ~1 sn bloklaniyordu.
const unsigned long NTP_SENKRON_ARALIGI = 21600000UL;  // basarili senkron sonrasi 6 saat
const unsigned long NTP_YENIDEN_DENEME = 300000UL;     // basarisiz deneme sonrasi 5 dakika
unsigned long sonNtpDeneme = 0;
bool sonNtpDenemesiBasarili = false;
// Kabul edilen saat araligi: 2024-01-01 .. 2036-01-01. NTPClient gelen paketi dogrulamaz; hiz
// sinirindaki sunucunun "KoD" yaniti veya kisa paket sifir zaman damgasi tasir ve bu
// 2036-02-07 olarak cozulur. Ust sinir bu yanitin RTC'ye yazilmasini engeller.
const unsigned long EPOCH_ALT_SINIR = 1704067200UL;
const unsigned long EPOCH_UST_SINIR = 2082758400UL;

// --- V4.1: SENSOR GECERLILIGI (TEK NOKTA) ---
// SensorOku() hesaplar, KararVer/ThingSpeak/arayuz ayni sonucu kullanir. Eskiden iki fonksiyon
// gecerliligi farkli tanimliyordu (basinc denetimi yalnizca SensorOku'da).
#define SENSOR_HATA_ESIGI 5  // art arda bu kadar gecersiz okuma olmadan sensor arizali sayilmaz
bool htuGecerli = false;
bool bmeGecerli = false;
bool basincGecerli = false;
float kontrolSicaklik = NAN;       // role kararlarinda kullanilan (kanopi veya tahmini kanopi)
float kontrolNem = NAN;
bool kontrolYedekSensorde = false; // true: HTU21D arizali, BME280'den kanopi tahmini
float sonGradyanLambaAcik = 0.0;   // yedek sensor tahmini icin son olculen T1-T2 farklari
float sonGradyanLambaKapali = 0.0;

// --- V4.1: MUTLAK EMNIYET ESIGI ---
// Bilincli olarak EEPROM'dan degil sabitten okunur: bozuk bir ayar kaydi bu son savunma
// hattini gecersiz kilamamali. Gecerli herhangi bir sensor bu degeri gorurse isitici kapanir.
#define MUTLAK_SICAKLIK_KESME 40.0

// --- V4.1: LAMBA DURUMU TAKIBI ---
unsigned long lambaAcilisZamani = 0;     // 0 = lamba kapali
uint8_t isikAcilisOncesi = 0;            // lamba acilmadan hemen onceki LDR (ortam isigi)
int lambaKatkisi = 0;                    // lambanin LDR'ye ekledigi olculen pay (%)
bool lambaKatkiOlculdu = false;
const unsigned long LAMBA_KATKI_OLCUM_GECIKMESI = 15000UL;  // LDR ortalamasi oturunca olc
const unsigned long LAMBA_KATKI_OLCUM_SURESI = 30000UL;     // 15-30 sn arasi en buyuk fark (uzun pencerede ortam isigi artisi katkiya karisiyordu)
const unsigned long GRADYAN_LAMBA_ISINMA = 600000UL;        // ters gradyan icin lamba 10 dk acik olmali

// --- RÖLE DURUM DEĞİŞKENLERİ ---
bool role1Acikmi;
bool role2Acikmi;
bool role3Acikmi;
bool role4Acikmi;

bool isitmaAktifmi;
bool nemlendirmeAktifmi;
bool nemalmaAktifmi;
bool isikAktifmi;

// --- GÜVENLİK VE SİSTEM YÖNETİM DEĞİŞKENLERİ ---
bool adminBaglandi = false;
IPAddress adminIP;
unsigned long adminSonIslem = 0;                    // Oturum zaman aşımı takibi
const unsigned long OTURUM_SURESI = 900000UL;       // 15 dakika hareketsizlik
uint8_t hataliDeneme = 0;                           // Kaba kuvvet sayacı
unsigned long girisKilitZamani = 0;                 // Kilit başlangıcı
const unsigned long GIRIS_KILIT_SURESI = 60000UL;   // 5 hatadan sonra 60 sn kilit
// V4.1: CSRF korumasi. Giriste uretilir, formda gizli alan olarak basilir, her yetkili POST'ta
// denetlenir. Eskiden yetki yalnizca IP'ye bagliydi; oturum acikken ziyaret edilen herhangi
// bir site cihaza form POST'layip ayarlari degistirebiliyordu.
char oturumAnahtari[17] = "";

char tsSonGonderimZamani[6];
// V4.2: Bulut (ThingSpeak) gonderim sagligi. Eskiden basarisiz gonderimler yalnizca seri porta yaziliyordu;
// LCD en son BASARILI saati gosterdigi icin kopan baglanti fark edilmiyordu.
uint8_t tsArtArdaHata = 0;          // art arda basarisiz gonderim sayisi (basariyla sifirlanir)
unsigned long tsSonBasariMs = 0;    // son basarili gonderimin millis() degeri (0 = henuz yok)
#define TS_HATA_UYARI_ESIGI 3       // bu kadar art arda hatadan sonra LCD ve /json uyarir
static void TsSonucKaydet(bool basarili) {
  if (basarili) {
    tsArtArdaHata = 0;
    tsSonBasariMs = millis();
    if (tsSonBasariMs == 0) tsSonBasariMs = 1;
  } else if (tsArtArdaHata < 255) {
    tsArtArdaHata++;
  }
}
bool cihazYenidenBaslat = false;
bool resetOnayBekleniyor = false;
unsigned long resetTalepZamani = 0;
unsigned long sonBaslikDenemesi = 0;                    // V4.1: kanal adi cekme denemesi
const unsigned long BASLIK_YENIDEN_DENEME = 3600000UL;  // basarisizsa 1 saat sonra tekrar

// --- V4.1: GUNLUK RAPOR DENEMELERI ---
unsigned long sonRaporDenemesi = 0;
uint8_t raporDenemeSayisi = 0;
const uint8_t RAPOR_MAKS_DENEME = 3;
const int RAPOR_GECIKME_PENCERESI_DK = 60;  // rapor saatinden sonra en fazla 60 dk icinde gonder

// --- BUTON SÜRESİ ÖLÇÜM DEĞİŞKENLERİ ---
unsigned long butonBasmaZamani = 0;
bool butonBasiliDurumu = false;
bool uzunBasimTetiklendi = false;
// V4.1: Kisa basis ust siniri. LCD 2. saniyeden itibaren "HARD RESET" geri sayimi gosteriyor;
// eskiden 2-10 sn arasi birakmak iptal gibi gorunurken Wi-Fi modunu degistiriyordu.
const unsigned long KISA_BASIS_UST_MS = 2000UL;
bool modDegisimiButondan = false;  // V4.1: yalnizca kullanici istegi / basarili baglanti EEPROM'a yazilir

// --- KALICI HAFIZA (EEPROM) VERİ YAPISI ---
struct Ayarlar {
  char ssid[33];
  char password[65];
  char tsApiKeyWrite[17];
  char tsApiKeyRead[17];
  uint32_t tsChannelid;
  uint8_t tsVeriGondermeSikligi;
  uint8_t nemHedefGunduz;
  uint8_t nemHedefGece;
  uint8_t nemHisterezis;
  uint8_t sicaklikHedefGunduz;
  uint8_t sicaklikHedefGece;
  uint8_t sicaklikHisterezis;
  uint8_t gunduzBaslamaSaati;
  uint8_t geceBaslamaSaati;
  uint8_t ldrEsik;
  uint8_t ldrHisterezis;
  bool seraModu;
  bool apMode;
  char adminPassword[17];  // 16 karakter + sonlandırıcı (eskiden 5 idi)
  uint16_t fabrikaAyarlari;
  char gondericiMail[50];    // E-postayı gönderecek hesap
  char uygulamaSifresi[17];  // 16 haneli Google uygulama şifresi
  char aliciMail[50];        // Uyarının kime gideceği
  uint8_t raporSaati;        // Günlük rapor saati
  uint8_t raporDakikasi;     // Günlük rapor dakikası
  uint8_t termalGradyanEsik; // T1-T2 fark ust esigi (°C) - asilirsa uyari
  // --- SÜRÜM 2027 SONRASI EKLENEN ALANLAR ---
  // YENİ ALANLAR HER ZAMAN SONA EKLENMELİDİR. Böylece önceki alanların EEPROM
  // konumları değişmez, eski kayıt doğru okunur ve fabrika ayarlarına dönmek
  // gerekmez; yalnızca yeni alan boş/0xFF gelir ve setup() içinde ilklendirilir.
  char mdnsAdi[24];          // http://<mdnsAdi>.local
};
Ayarlar ayar;

// V4.1: Son gunluk raporun gonderildigi ayin gunu, Ayarlar yapisinin HEMEN ARKASINDAKI tek baytta
// tutulur (yapi ve alan konumlari degismez). Eskiden yalnizca RAM'deydi; rapor penceresi icinde
// yeniden baslatilan cihaz ayni gunun raporunu tekrar gonderiyordu. Gunde en fazla 1 flash yazimi.
const size_t RAPOR_GUNU_ADRESI = sizeof(Ayarlar);

// V4.3: Uzaktan erisim kaydi, rapor gunu baytinin hemen arkasinda. Ayarlar yapisi degismedigi icin
// eski kayitlar korunur; isaret tutmazsa (ilk acilis) kayit sifirlanir ve cihaz eslesmemis baslar.
// V4.4: en fazla UZAK_TELEFON_MAKS telefon; her birinin kendi anahtari ve sira numarasi var.
#define UZAK_ISARET_V1 0x55524B31UL  // "URK1" (V4.3, tek telefon) - yalnizca tasima icin okunur
#define UZAK_ISARET_V2 0x55524B32UL  // "URK2" (V4.4, 5 telefon) - yalnizca tasima icin okunur
#define UZAK_ISARET_V3 0x55524B33UL  // "URK3" (V4.5-V4.6, 10 telefon + sureli eslesme) - yalnizca tasima icin okunur
#define FIRMWARE_SURUM "4.8.0" // web sayfasi basliginda ve /json'da gorunur
#define UZAK_ISARET    0x55524B34UL  // "URK4" (V4.7, yuva sahibi kimligi)
#define UZAK_TELEFON_MAKS 10
#define UZAK_SURE_MAKS_DK 43200UL      // sureli eslesme en fazla 30 gun
#define UZAK_SAHIP_UZUNLUK 16          // V4.7: uygulamanin Kurulum Kimligi (16 karakter)
struct UzakTelefon {
  uint8_t dolu;                   // 1 = bu yuva bir telefona ait
  char ad[17];                    // uygulamada verilen ad (UTF-8, en fazla 16 bayt)
  uint8_t gizli[32];              // bu telefonun HMAC anahtari (yalnizca yerel eslestirmede verilir)
  uint32_t sonSira;               // bu telefonun son UYGULANAN komut sirasi (tekrar gondermeye karsi)
  uint32_t bitisUtc;              // V4.5: komut kabul bitisi (UTC epoch); 0 = suresiz
  char sahip[UZAK_SAHIP_UZUNLUK]; // V4.7: eslesen uygulamanin Kurulum Kimligi (sonlandiricisiz; tumu 0 = bilinmiyor)
};
struct UzakTelefonV3 {            // V4.5-V4.6 yuva duzeni (tasima icin)
  uint8_t dolu;
  char ad[17];
  uint8_t gizli[32];
  uint32_t sonSira;
  uint32_t bitisUtc;
};
struct UzakErisimV3 {             // V4.5-V4.6 kayit duzeni (tasima icin)
  uint32_t isaret;
  uint32_t komutKanali;
  char komutOkumaAnahtari[17];
  UzakTelefonV3 tel[UZAK_TELEFON_MAKS];
};
struct UzakTelefonV2 {            // V4.4 yuva duzeni (tasima icin)
  uint8_t dolu;
  char ad[17];
  uint8_t gizli[32];
  uint32_t sonSira;
};
struct UzakErisimV2 {             // V4.4 kayit duzeni (tasima icin)
  uint32_t isaret;
  uint32_t komutKanali;
  char komutOkumaAnahtari[17];
  UzakTelefonV2 tel[5];
};
struct UzakErisim {
  uint32_t isaret;
  uint32_t komutKanali;           // ThingSpeak Komut kanali no (0 = kapali)
  char komutOkumaAnahtari[17];    // Komut kanali Read API Key (kanal herkese aciksa bos olabilir)
  UzakTelefon tel[UZAK_TELEFON_MAKS];
};
struct UzakErisimV1 {             // V4.3 kayit duzeni (tasima icin)
  uint32_t isaret;
  uint32_t komutKanali;
  char komutOkumaAnahtari[17];
  uint8_t eslesik;
  uint8_t gizli[32];
  uint32_t sonSira;
};
UzakErisim uzak;
const size_t UZAK_ADRESI = RAPOR_GUNU_ADRESI + 1;

// ==============================================================
// V4.8.0: SERA GUNES REJIMI (gun dogumu/batimi + dogal isik egrisi)
// ==============================================================
// GunesSonuc/GunesHesapla/GunesIsikKatsayisi: gunes.h (ayri dosya; bilgisayar testi firmware/tests/)
#include "gunes.h"

// Kalici gunes/konum ayari. Ayarlar yapisina DOKUNMAZ: UzakErisim kaydinin ARKASINDA, kendi isaretiyle.
// Isaret tutmuyorsa (V4.7.x'ten yukseltme) varsayilanlarla ilklendirilir; fabrika sifirlama ve
// telefon yeniden eslestirme GEREKMEZ.
#define GUNES_ISARET 0x474E5331UL   // "GNS1"
struct GunesAyar {
  uint32_t isaret;
  int16_t enlemX100;    // derece x100 (Kirsehir 39.14 -> 3914)
  int16_t boylamX100;   // derece x100 (dogu +)
  uint8_t isikModu;     // 0 = dogal isik egrisi (yalnizca beklenenden karanliksa takviye), 1 = sabit esik
};
GunesAyar gunes;
const size_t GUNES_ADRESI = UZAK_ADRESI + sizeof(UzakErisim);
#define GUNES_VARSAYILAN_ENLEM_X100  3914   // Kirsehir
#define GUNES_VARSAYILAN_BOYLAM_X100 3417

GunesSonuc gunesSonuc = { 0, 0, 0.0f, 0.0f, false, false };
bool gunesRejimiAktif = false;   // sera modu + gecerli saat: gunduz/gece gunes saatlerinden gelir
int etkinLdrEsik = 40;           // o an uygulanan aydinlatma alt esigi (%)

// Hazir sehirler (alfabetik, 81 il merkezi, enlem/boylam x100). PROGMEM: RAM kullanmaz.
struct SehirKaydi { char ad[16]; int16_t enlem; int16_t boylam; };
static const SehirKaydi SEHIRLER[] PROGMEM = {
  {"Adana",3700,3532},{"Adıyaman",3776,3828},{"Afyonkarahisar",3876,3054},{"Ağrı",3972,4305},
  {"Aksaray",3837,3403},{"Amasya",4065,3583},{"Ankara",3993,3286},{"Antalya",3690,3070},
  {"Ardahan",4111,4270},{"Artvin",4118,4182},{"Aydın",3785,2784},{"Balıkesir",3965,2789},
  {"Bartın",4164,3234},{"Batman",3789,4113},{"Bayburt",4026,4023},{"Bilecik",4014,2998},
  {"Bingöl",3888,4050},{"Bitlis",3840,4211},{"Bolu",4074,3161},{"Burdur",3772,3029},
  {"Bursa",4019,2906},{"Çanakkale",4015,2641},{"Çankırı",4060,3362},{"Çorum",4055,3495},
  {"Denizli",3778,2909},{"Diyarbakır",3791,4024},{"Düzce",4084,3116},{"Edirne",4168,2656},
  {"Elazığ",3867,3922},{"Erzincan",3975,3949},{"Erzurum",3990,4127},{"Eskişehir",3978,3052},
  {"Gaziantep",3707,3738},{"Giresun",4091,3839},{"Gümüşhane",4046,3948},{"Hakkari",3758,4374},
  {"Hatay",3640,3635},{"Iğdır",3992,4404},{"Isparta",3776,3055},{"İstanbul",4101,2898},
  {"İzmir",3842,2714},{"Kahramanmaraş",3758,3694},{"Karabük",4120,3263},{"Karaman",3718,3323},
  {"Kars",4060,4310},{"Kastamonu",4138,3378},{"Kayseri",3873,3549},{"Kilis",3672,3712},
  {"Kırıkkale",3985,3352},{"Kırklareli",4174,2723},{"Kırşehir",3914,3417},{"Kocaeli",4077,2992},
  {"Konya",3787,3248},{"Kütahya",3942,2998},{"Malatya",3835,3831},{"Manisa",3861,2743},
  {"Mardin",3731,4074},{"Mersin",3680,3464},{"Muğla",3722,2836},{"Muş",3874,4149},
  {"Nevşehir",3862,3471},{"Niğde",3797,3468},{"Ordu",4098,3788},{"Osmaniye",3707,3625},
  {"Rize",4102,4052},{"Sakarya",4069,3044},{"Samsun",4129,3633},{"Şanlıurfa",3716,3880},
  {"Siirt",3793,4194},{"Sinop",4203,3515},{"Sivas",3975,3702},{"Şırnak",3752,4246},
  {"Tekirdağ",4098,2751},{"Tokat",4031,3655},{"Trabzon",4100,3972},{"Tunceli",3911,3955},
  {"Uşak",3868,2941},{"Van",3849,4338},{"Yalova",4065,2927},{"Yozgat",3982,3481},
  {"Zonguldak",4146,3180}
};
#define SEHIR_SAYISI (sizeof(SEHIRLER) / sizeof(SEHIRLER[0]))
#define KOMUT_KONTROL_ARALIGI 120000UL   // 2 dk (olagan mod ve hizli modda geri cekilme)
// V4.7.6: HIZLI (GOSTERIM) MODU zamanlamasi. Mod, ayar.tsVeriGondermeSikligi == 0 iken aciktir (web formu).
// Veri araligi 20 sn'nin altina INDIRILEMEZ: ThingSpeak ucretsiz hesap ayni kanala 15 sn'den sik yazimi
// reddeder (entry_id=0). Komut kanali yalnizca OKUNUR; okumada sure siniri ve mesaj kotasi yoktur.
#define HIZLI_VERI_ARALIGI_MS  20000UL   // hizli modda veri gonderimi
#define HIZLI_KOMUT_ARALIGI_MS 15000UL   // hizli modda komut kanali okuma
#define HIZLI_GERI_CEKILME_MS  60000UL   // hizli modda bulut sorunluyken veri gonderimi (olagan 1 dk)
#if HIZLI_VERI_ARALIGI_MS < 20000UL
#error "HIZLI_VERI_ARALIGI_MS en az 20000 olmali: ThingSpeak ucretsiz hesap 15 sn'den sik yazimi reddeder."
#endif
uint8_t komutArtArdaHata = 0;      // V4.7.6: art arda basarisiz komut kanali okumasi (basariyla sifirlanir)
// V4.7.6: Bir ag isleminden (ThingSpeak gonderimi, komut okuma, NTP) sonra en az bir SensorOku()+KararVer()
// turu tamamlanana kadar true kalir; bu surede yeni ag islemi baslatilmaz (kontrol turu ac kalmasin).
bool agIsiSonrasiKontrolBekleniyor = false;
static inline bool HizliModAktifMi() {
  return ayar.tsVeriGondermeSikligi == 0;
}
// Hizli modda bulut erisimi sorunluysa (art arda TS_HATA_UYARI_ESIGI hata) olagan araliklara donulur
static inline bool BulutSorunluMu() {
  return tsArtArdaHata >= TS_HATA_UYARI_ESIGI || komutArtArdaHata >= TS_HATA_UYARI_ESIGI;
}
// O an gecerli araliklar (loop ve /json ayni hesabi kullanir)
static inline uint32_t VeriGonderimAraligiMs() {
  if (HizliModAktifMi()) return BulutSorunluMu() ? HIZLI_GERI_CEKILME_MS : HIZLI_VERI_ARALIGI_MS;
  return (uint32_t)ayar.tsVeriGondermeSikligi * 60000UL;
}
static inline uint32_t KomutOkumaAraligiMs() {
  return (HizliModAktifMi() && !BulutSorunluMu()) ? HIZLI_KOMUT_ARALIGI_MS : KOMUT_KONTROL_ARALIGI;
}
#define KOMUT_MAKS_ILERI_SN   1200UL     // son kullanma en fazla 20 dk ileride olabilir
#define KOMUT_MAKS_ALAN       12
// V4.7: 5 -> 8. ThingSpeak ucretsiz hesapta kanala 15 sn'de bir yazilabilir: 2 dk'da en fazla 8 komut.
#define KOMUT_OKUMA_SAYISI    8

unsigned long sonKomutKontrol = 0;
uint8_t sonKomutTel = 0;          // V4.4: en son degerlendirilen komutun telefon yuvasi (1..10)
uint32_t sonKomutSira = 0;        // en son DEGERLENDIRILEN komutun sirasi (rapor icin)
const char* sonKomutSonuc = "";   // "ack" veya red sebebi ("imza", "saat", "sure", "alan", "bicim")
// V4.7: Son komut turunda degerlendirilen TUM komutlarin sonucu, ThingSpeak durum alanina IP'den sonra
// yazilir: "|ack:1-5|red:2-3:imza". Eskiden yalnizca son komutun sonucu yaziliyordu; ayni turda iki
// telefonun komutu islenince ilkinin onayi kayboluyordu.
String uzakSonucMetni;
bool uzakSonucGonderilecek = false;  // yeni sonuc var: siradaki ThingSpeak gonderimi one alinir
// ThingSpeak ucretsiz hesap iki yazim arasinda en az 15 sn ister; one alinan gonderim icin pay birakilir.
#define TS_MIN_ARALIK_MS 20000UL
// V4.7.1: web formunda girilen komut kanali veri kanaliyla ayni oldugu icin kaydedilmedi (yonlendirmede uyari)
bool komutKanaliReddedildi = false;

// V4.1: Kullanicinin sectigi (EEPROM'a yazilacak) Wi-Fi modu. Baglanti hatasi yuzunden acilan
// gecici AP modu buraya girmez; boylece elektrik kesintisinden sonra cihaz kayitli agi hemen dener.
bool kaliciApMode = true;

uint8_t hedefSicaklik;
uint8_t hedefNem;
DateTime now;  // rtc.begin() setup icinde cagrildiktan SONRA SensorOku/KararVer ile doldurulur

bool rtcVar = false;  // RTC bulunamazsa sistem bozulmuş (degraded) modda çalışır

// --- V4.1: YAZILIM SAATI ---
// Eskiden RTC yokken `now` hic ilerlemiyordu (saat kalici 00:00 -> aydinlatma hic yanmiyordu).
// Saat kaynagi onceligi: gecerli RTC okumasi > NTP/tarayici ile kurulmus yazilim saati > tahmini saat.
DateTime yazilimSaatiTemel;
unsigned long yazilimSaatiMillis = 0;
bool saatGecerli = false;   // NTP, guvenilir RTC veya tarayicidan ayar ile kuruldu
bool saatTahmini = false;   // gecerli kaynak yok: fotoperiyot suresi korunarak gunduz basindan sayiliyor
bool rtcGucKaybi = false;   // DS3231 OSF bayragi: pil bitmis, RTC saati guvenilmez
uint8_t rtcSapmaSayaci = 0;  // yazilim saatinden sapan ardisik RTC okumasi

// EEPROM düzeni sürüm damgası. Ayarlar struct'ında ALAN EKLER/ÇIKARIRSANIZ bu
// sayıyı artırın; cihaz eski kaydı tanımaz ve fabrika ayarlarına döner.
// 2026 -> 2027: adminPassword[5] alanı [17] olarak genişletildi.
#define EEPROM_SURUM 2027

// V4.7: fabrika yönetici şifresi tek noktada (web sayfası bu değer değiştirilmemişse uyarır)
#define FABRIKA_ADMIN_SIFRESI "1234"

// --- KÜÇÜK YARDIMCILAR -------------------------------------------------------

// HTML'e basılan her kullanıcı/ağ kaynaklı metin bundan geçmelidir (XSS koruması)
String htmlEsc(const String& s) {
  String o;
  o.reserve(s.length() + 16);
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += F("&amp;");
    else if (c == '<') o += F("&lt;");
    else if (c == '>') o += F("&gt;");
    else if (c == '"') o += F("&quot;");
    else if (c == '\'') o += F("&#39;");
    else o += c;
  }
  return o;
}

// V4.3: Bos String ile sendContent(), chunked (parcali) yanitta 0 uzunluklu parca = YANIT SONU demektir;
// sayfa orada kesilir (Kaydet dugmesi gelmez). Bos olabilen degerler (API anahtari, SSID...) bu
// sarmalayici ile gonderilir: bos ise hic gonderilmez.
void icerikGonder(const String& s) {
  if (s.length() > 0) server.sendContent(s);
}

// V4.7.3: form gövdesine (ThingSpeak status) konacak metin; '|' ayraç olduğu için '_' olur
String formKodla(const String& s) {
  String o;
  o.reserve(s.length() * 3);
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '|') c = '_';
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') {
      o += c;
    } else {
      char h[4];
      snprintf(h, sizeof(h), "%%%02X", (unsigned char)c);
      o += h;
    }
  }
  return o;
}

// JSON değeri içine gömülecek metinler için kaçış
String jsonEsc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') o += F("\\\"");
    else if (c == '\\') o += F("\\\\");
    else if (c == '\n') o += F("\\n");
    else if (c == '\r') o += F("\\r");
    else if ((uint8_t)c < 0x20) continue;
    else o += c;
  }
  return o;
}

// Aralık dışı veya eksik form değerlerini güvenli varsayılana çeker
uint8_t sinirla(long deger, long alt, long ust, uint8_t varsayilan) {
  if (deger < alt || deger > ust) return varsayilan;
  return (uint8_t)deger;
}

// mDNS ana bilgisayar adı yalnızca a-z, 0-9 ve tire içerebilir; tire ile
// başlayamaz/bitemez. Geçersiz karakterler atılır, boş kalırsa "sera" olur.
void MdnsAdiniDuzelt() {
  char temiz[sizeof(((Ayarlar*)0)->mdnsAdi)];
  uint8_t j = 0;
  for (uint8_t i = 0; i < sizeof(temiz) - 1 && ayar.mdnsAdi[i] != '\0'; i++) {
    char c = ayar.mdnsAdi[i];
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    bool harfRakam = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    if (harfRakam || (c == '-' && j > 0)) temiz[j++] = c;
  }
  while (j > 0 && temiz[j - 1] == '-') j--;  // sonda tire kalmasın
  temiz[j] = '\0';
  if (j == 0) strcpy(temiz, "sera");
  strcpy(ayar.mdnsAdi, temiz);
}

// WiFi bağlandıktan/AP açıldıktan sonra çağrılır
void MdnsBaslat() {
  MDNS.end();
  mdnsAktif = MDNS.begin(ayar.mdnsAdi);
  if (mdnsAktif) {
    MDNS.addService("http", "tcp", 80);
    Serial.print(F("mDNS yayinda -> http://"));
    Serial.print(ayar.mdnsAdi);
    Serial.println(F(".local"));
  } else {
    Serial.println(F("UYARI: mDNS baslatilamadi, IP adresini kullanin."));
  }
}

// V4.1: Arayuz ve e-posta metni icin: NaN degerler "nan" yerine "--" basilir
String Sayi(float v, unsigned char basamak = 2) {
  if (isnan(v)) return String(F("--"));
  return String(v, basamak);
}

// --- V4.1: CSRF OTURUM ANAHTARI -----------------------------------------------
void OturumAnahtariUret() {
  static const char hex[] = "0123456789abcdef";
  for (uint8_t i = 0; i < 16; i++) oturumAnahtari[i] = hex[ESP.random() & 0x0F];  // donanim RNG
  oturumAnahtari[16] = '\0';
}

bool CsrfGecerliMi() {
  if (oturumAnahtari[0] == '\0') return false;
  String gelen = server.arg("csrf");
  if (gelen.length() != 16) return false;
  uint8_t fark = 0;
  for (uint8_t i = 0; i < 16; i++) fark |= (uint8_t)(gelen[i] ^ oturumAnahtari[i]);
  return fark == 0;
}

// --- V4.1: SAAT KAYNAGI -------------------------------------------------------
// RTClib now() I2C hatasini bildirmez; hatali okumada yigin artigi saat doner. Bu nedenle
// okuma aralik denetiminden gecer; 2024 oncesi (pil bitmis RTC 2000'den sayar) reddedilir.
static bool RtcOkumasiMakul(const DateTime& t) {
  return t.isValid() && t.year() >= 2024 && t.year() <= 2099;
}

void YazilimSaatiniKur(const DateTime& t) {
  yazilimSaatiTemel = t;
  yazilimSaatiMillis = millis();
  saatGecerli = true;
  saatTahmini = false;
  rtcSapmaSayaci = 0;
}

DateTime YazilimSaati() {
  return yazilimSaatiTemel + TimeSpan((int32_t)((millis() - yazilimSaatiMillis) / 1000UL));
}

// SensorOku() icinden saniyede bir cagrilir ve global `now`u gunceller
void SaatiOku() {
  // millis() 49 gunde tasar: temel saatte bir ileri alinir (saniye alti kalan korunur)
  if (saatGecerli || saatTahmini) {
    unsigned long gecenSn = (millis() - yazilimSaatiMillis) / 1000UL;
    if (gecenSn >= 3600UL) {
      yazilimSaatiTemel = yazilimSaatiTemel + TimeSpan((int32_t)gecenSn);
      yazilimSaatiMillis += gecenSn * 1000UL;
    }
  }

  if (rtcVar && !rtcGucKaybi) {
    DateTime r = rtc.now();
    if (!RtcOkumasiMakul(r)) {
      rtcSapmaSayaci = 0;  // ardisiklik bozuldu (I2C hatasi / cop okuma)
    } else {
      if (!saatGecerli) {
        YazilimSaatiniKur(r);
        now = r;
        return;
      }
      long fark = (long)r.unixtime() - (long)YazilimSaati().unixtime();
      if (fark < 0) fark = -fark;
      // Tutarli okuma: yazilim saatini RTC'ye esitle (ESP kristal kaymasi birikmesin).
      if (fark <= 5) {
        YazilimSaatiniKur(r);
        now = r;
        return;
      }
      // Sapan okuma. RTC gercekten farkli bir saate kurulmussa okumalar gercek bir saat gibi
      // ilerler; 10 ardisik ve kendi icinde tutarli (gecen sureyle uyusan) okumadan sonra kabul
      // edilir. Donmus veya rastgele (I2C hatasinda yigin artigi) degerler sayaci yeniden baslatir.
      static uint32_t sonSapanRtc = 0;
      static unsigned long sonSapanMillis = 0;
      long adim = (long)r.unixtime() - (long)sonSapanRtc;
      long beklenen = (long)((millis() - sonSapanMillis) / 1000UL);
      if (rtcSapmaSayaci > 0 && adim >= beklenen - 2 && adim <= beklenen + 2) {
        rtcSapmaSayaci++;
      } else {
        rtcSapmaSayaci = 1;
      }
      sonSapanRtc = r.unixtime();
      sonSapanMillis = millis();
      if (rtcSapmaSayaci >= 10) {
        YazilimSaatiniKur(r);
        now = r;
        return;
      }
    }
  }

  if (saatGecerli || saatTahmini) now = YazilimSaati();
}

// Tek NTP noktasi. Basarida RTC ve yazilim saati tam epoch ile kurulur (tarih dahil).
bool NtpSenkronEt() {
  if (WiFi.status() != WL_CONNECTED) return false;
  sonNtpDeneme = millis();
  if (sonNtpDeneme == 0) sonNtpDeneme = 1;
  sonNtpDenemesiBasarili = false;
  // Kisa zaman asimiyla on DNS cozumu. Internetsiz Wi-Fi'de forceUpdate() icindeki ad cozumu
  // 7-11 sn bekliyordu; basariliysa sonuc lwIP onbellegine girer ve forceUpdate beklemez.
  IPAddress ntpIp;
  if (!WiFi.hostByName("pool.ntp.org", ntpIp, 2000)) {
    Serial.println(F("NTP: DNS cozulemedi; 5 dk sonra tekrar denenecek."));
    return false;
  }
  if (!timeClient.forceUpdate()) {
    Serial.println(F("NTP senkronu basarisiz; 5 dk sonra tekrar denenecek."));
    return false;
  }
  unsigned long epoch = timeClient.getEpochTime();  // yerel saat (UTC+3 dahil)
  if (epoch < EPOCH_ALT_SINIR || epoch >= EPOCH_UST_SINIR) {  // sifir zaman damgasi -> 2036
    Serial.println(F("NTP yaniti gecersiz, yok sayildi."));
    return false;
  }
  DateTime t(epoch);
  if (rtcVar) {
    rtc.adjust(t);  // DS3231 OSF (guc kaybi) bayragini da temizler
    rtcGucKaybi = false;
  }
  YazilimSaatiniKur(t);
  now = t;
  sonNtpDenemesiBasarili = true;
  Serial.println(F("Saat NTP ile senkronize edildi."));
  return true;
}

// --- WEB ARAYÜZÜ HTML & CSS KODLARI ---
const char page_front_1[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta http-equiv="content-type" content="text/html;charset=utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>)=====";

const char page_front_2[] PROGMEM = R"=====(</title>
<style>
  :root {
    --primary: #2e7d32;
    --primary-hover: #1b5e20;
    --bg-color: #f1f8e9;
    --card-bg: #ffffff;
    --text-main: #333333;
    --border-color: #e0e0e0;
  }
  *, *::before, *::after { box-sizing: border-box; }
  html { -webkit-text-size-adjust: 100%; text-size-adjust: 100%; }
  body {
    background-color: var(--bg-color);
    color: var(--text-main);
    font-family: 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
    margin: 0;
    padding: 20px 10px;
    display: flex;
    justify-content: center;
  }
  .container {
    width: 100%;
    min-width: 0;
    max-width: 640px;
    background: var(--card-bg);
    border-radius: 12px;
    box-shadow: 0 8px 24px rgba(0,0,0,0.1);
    padding: 25px;
    overflow-wrap: anywhere;
  }
  /* V4.6: sabit tablo düzeni - içerik (dosya seçici, uzun SSID/anahtar) tabloyu ekran dışına itemez */
  table { width: 100%; border-collapse: collapse; table-layout: fixed; }
  col.e { width: 48%; }
  col.a { width: 18px; }
  th {
    background-color: var(--primary); color: white; text-align: center;
    padding: 14px 10px; font-size: 16px; letter-spacing: 0.5px; border-top: 6px solid var(--card-bg);
  }
  tr:first-child th { border-top: none; border-radius: 8px 8px 0 0; }
  td { padding: 12px 8px; border-bottom: 1px solid var(--border-color); font-size: 15px; vertical-align: middle; }
  td:first-child { font-weight: 600; color: #444; }
  td:nth-child(2):nth-last-child(2) { padding-left: 0; padding-right: 0; text-align: center; }
  input[type="text"], input[type="password"], select {
    width: 100%; max-width: 100%; min-width: 0; padding: 10px; margin: 4px 0; border: 1px solid #ccc; border-radius: 6px; font-family: inherit; font-size: 14px; transition: border-color 0.3s, box-shadow 0.3s;
  }
  select { text-overflow: ellipsis; }
  input[type="file"] { width: 100%; max-width: 100%; font-size: 13px; }
  button { max-width: 100%; white-space: normal; font-family: inherit; font-size: 13px; padding: 6px 10px; margin: 2px 2px 2px 0; border: 1px solid #bdbdbd; border-radius: 6px; background: #f5f5f5; color: #333; cursor: pointer; }
  input[type="text"]:focus, input[type="password"]:focus, select:focus { outline: none; border-color: var(--primary); box-shadow: 0 0 5px rgba(46, 125, 50, 0.3); }
  input[type="submit"] { background-color: var(--primary); color: white; padding: 12px; margin: 10px 0 5px 0; border: none; border-radius: 6px; cursor: pointer; font-weight: bold; transition: background-color 0.3s, transform 0.1s; width: 100%; display: inline-block; white-space: normal; }
  input[type="submit"]:hover { background-color: var(--primary-hover); }
  input[type="submit"]:active { transform: scale(0.98); }
  input[value="GİRİŞ"], input[name="fabrikaSifirla"] { width: 100%; margin-left: 0; }
  input[name="fabrikaSifirla"] { background-color: #d32f2f; margin-top: 15px; }
  input[name="fabrikaSifirla"]:hover { background-color: #b71c1c; }
  th a { color: white; text-decoration: none; }
  th a:hover { text-decoration: underline; }
  td a { color: var(--primary); text-decoration: none; font-weight: bold; }
  td a:hover { color: var(--primary-hover); text-decoration: underline; }
  th br, td br { display: none; }
  /* V4.6: dar / dikey ekran - etiket üstte, değer altta (":" sütunu gizlenir) */
  @media (max-width: 560px) {
    body { padding: 8px 6px; }
    .container { padding: 12px 10px; border-radius: 10px; }
    table, tbody, tr, th, td { display: block; width: 100%; }
    colgroup { display: none; }
    tr { border-bottom: 1px solid var(--border-color); }
    th { padding: 12px 8px; font-size: 15px; }
    td { border-bottom: none; padding: 4px 4px; }
    td:first-child { padding-top: 10px; font-size: 14px; }
    td:last-child { padding-bottom: 10px; }
    td:nth-child(2):nth-last-child(2) { display: none; }
    input[type="text"], input[type="password"], select { font-size: 16px; }
  }
  /* V4.6: yatay telefon / geniş ekran - iki sütun, kullanılabilir genişliğin tamamı */
  @media (orientation: landscape) and (max-height: 600px) {
    body { padding: 8px; }
    .container { max-width: 100%; padding: 14px 16px; }
  }
</style>
</head>
<body>
<div class="container">
)=====";

const char page_end[] PROGMEM = R"=====(
</div>
</body>
</html>
)=====";

const char page_script[] PROGMEM = R"=====(
<script>
function ayarlariYukle(){
var d=document.getElementById('ayarDosyasi').files[0];
if(!d){alert('Lutfen once bir JSON dosyasi secin!');return;}
var r=new FileReader();
r.onload=function(e){
try{
var a=JSON.parse(e.target.result);
for(var k in a){
var el=document.querySelector('[name="'+k+'"]');
if(el){
if(el.tagName==='SELECT'){
for(var i=0;i<el.options.length;i++){if(el.options[i].value==a[k]){el.selectedIndex=i;break;}}
}else{el.value=a[k];}
}
}
alert('Ayarlar forma dolduruldu! Kaydet butonuna basin.');
}catch(err){alert('Dosya okunamadi: '+err.message);}
};
r.readAsText(d);
}
</script>
)=====";

// --- FONKSİYON PROTOTİPLERİ ---
void ModeUygula();
void WapModeBegin();
void ClientModeBegin();
void EkranaYaz();
void SensorOku();
void KararVer();
void EepromOku();
void EepromYaz();
void FabrikaAyarlarinaDon();
void HandleRoot();
void HandleJson();
void HandleApiOptions();
void HandleApiGiris();
void HandleApiAyar();
void HandleApiSaat();
bool UserHandleForm();  // true = yanıt zaten gönderildi, çağıran hemen çıkmalı
void AdminHandleForm();
void ThingSpeakGonder();
bool ThingSpeakKanalAdiGuncelle();
bool UyariMailiAt(float sicaklik, float cigNoktasi, float nem);
bool GradyanUyariMailiAt(float t1, float t2, float fark);
bool GunlukRaporMailiAt(float sicaklik, float nem, float basinc, int isikYuzdesi);
String IpAddress2String(const IPAddress& ipAddress);
void AyarlariDogrula();
bool yetkiliMiKontrol();
// V4.2: ortak giris denetimi ve sayisal ayar uygulama (web formu + mobil uygulama API'si)
#define GIRIS_TAMAM   0
#define GIRIS_HATALI  1
#define GIRIS_KILITLI 2
#define GIRIS_BOS     3
static uint8_t GirisDene(String girilenSifre, IPAddress istemciIP);
static void SayisalAyarlariUygula(bool (*kaynak)(const char* ad, long& deger));
static bool SunucuArgKaynagi(const char* ad, long& deger);
void UzakOku();
void UzakYaz();
void GunesVarsayilan();           // V4.8.0
void GunesOku();
void GunesYaz();
void GunesFormUygula();
void GunesWebSatirlari(bool yetkiliMi);
void UzakKomutlariKontrolEt();
static bool UzakSonucYeniMi(const String& yeni, const String& eski);  // V4.7
static void UzakSonucTemizle(uint8_t telNo);                          // V4.7
static bool SahipKimligiAyristir(const String& s, char* hedef);       // V4.7
static bool UzakYuvaSahibiMi(const UzakTelefon& t, const char* sahip, const String& ad);  // V4.7
static bool KomutKanaliVeriKanaliMi(uint32_t kanal);                  // V4.7.1
void HandleApiUzakEslestir();
void UzakErisimiSifirla();
void UzakTelefonSil(uint8_t yuva);
void Utf8Kopyala(char* hedef, size_t boyut, const String& kaynak);
uint8_t UzakTelefonSayisi();
uint32_t UzakSimdiUtc();
bool UzakSuresiDoldu(const UzakTelefon& t);
String UzakBitisMetni(uint32_t bitisUtc);
void HandleApiUzakSil();
String CihazKimligi();
bool mailAyarlariTamMi();
bool mailGonderilebilirMi(const __FlashStringHelper* baglam);

// ==============================================================
//                  SETUP (İLK KURULUM)
// ==============================================================
void setup(void) {
  pinMode(0, INPUT_PULLUP);

  // Röleleri pinMode'dan ÖNCE ve SONRA pasif duruma yaz: açılışta hiçbir
  // eyleyicinin tanımsız/istenmeden enerjilenmesine izin verme.
  tumRoleleriKapat();
  pinMode(role_1_Pin, OUTPUT);
  pinMode(role_2_Pin, OUTPUT);
  pinMode(role_3_Pin, OUTPUT);
  pinMode(role_4_Pin, OUTPUT);
  tumRoleleriKapat();

  Serial.begin(115200);
  EEPROM.begin(sizeof(Ayarlar) + 1 + sizeof(UzakErisim) + sizeof(GunesAyar));  // V4.1: +1 rapor gunu; V4.3: + uzak erisim; V4.8.0: + gunes/konum

  // V4.1: SDK Wi-Fi ayarlarini her mod degisiminde flash'a yazmasin (ssid/sifre zaten
  // EEPROM'da tutuluyor ve her baglantida WiFi.begin ile veriliyor)
  WiFi.persistent(false);
  // V4.2: olay geri cagrisinda yalnizca bayrak kaldirilir; mDNS yeniden baslatma loop()'ta yapilir
  ipAlindiOlayi = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP&) {
    mdnsYenidenBaslat = true;
  });

  // --- I2C HATTI VE RTC BASLATMA ---
  Wire.begin(D2, D1);
  // RTC yoksa cihazı kilitleme; bozulmuş modda çalışmaya devam et. Eski kodda
  // burada while(1) vardı ve donanım watchdog'u sonsuz açılış döngüsü üretiyordu.
  rtcVar = rtc.begin();
  if (!rtcVar) {
    Serial.println(F("UYARI: RTC bulunamadi. Saat NTP'den alinmaya calisilacak."));
  } else {
    // V4.1: Pil bitmis DS3231 kesintiden sonra 2000-01-01'den sayar ve eskiden bu saat
    // gecerli kabul ediliyordu. OSF bayragi varsa RTC, NTP/tarayici ayarina kadar yok sayilir.
    rtcGucKaybi = rtc.lostPower();
    if (rtcGucKaybi) {
      Serial.println(F("UYARI: RTC guc kaybi (pil?) - RTC saati NTP ile duzeltilene kadar kullanilmayacak."));
    } else {
      DateTime r = rtc.now();
      if (RtcOkumasiMakul(r)) {
        YazilimSaatiniKur(r);
        now = r;
      } else {
        Serial.println(F("UYARI: RTC okumasi gecersiz."));
      }
    }
  }

  HTU21d.begin();
  bme.begin();
  lcd.begin(20, 4);

  lcd.display();

  EepromOku();

  // --- GÜVENLİK YAMASI: Eski hafızadan gelen tanımsız karakterleri (0xFF) temizleme ---
  // V4.7: ESP8266'da char işaretsizdir; eski "== -1" karşılaştırması hiç doğru olamıyordu (derleyici uyarısı)
  if ((uint8_t)ayar.gondericiMail[0] == 0xFF) {
    strcpy(ayar.gondericiMail, "");
    strcpy(ayar.uygulamaSifresi, "");
    strcpy(ayar.aliciMail, "");
    ayar.raporSaati = 8;
    ayar.raporDakikasi = 0;
    ayar.termalGradyanEsik = 8;
  }

  // Olası çökmeleri engellemek için TÜM char dizilerinin sonunu zorla null ile
  // kapatıyoruz. Aksi hâlde bozuk EEPROM'da String(ayar.ssid) bitişik alanlara taşar.
  ayar.ssid[sizeof(ayar.ssid) - 1] = '\0';
  ayar.password[sizeof(ayar.password) - 1] = '\0';
  ayar.tsApiKeyWrite[sizeof(ayar.tsApiKeyWrite) - 1] = '\0';
  ayar.tsApiKeyRead[sizeof(ayar.tsApiKeyRead) - 1] = '\0';
  ayar.adminPassword[sizeof(ayar.adminPassword) - 1] = '\0';
  ayar.gondericiMail[sizeof(ayar.gondericiMail) - 1] = '\0';
  ayar.uygulamaSifresi[sizeof(ayar.uygulamaSifresi) - 1] = '\0';
  ayar.aliciMail[sizeof(ayar.aliciMail) - 1] = '\0';

  // mdnsAdi yapının SONUNA eklendiği için eski kayıtlarda bu bayt aralığı hiç
  // yazılmamıştır ve silinmiş flash'tan 0xFF olarak okunur. Fabrika ayarlarına
  // dönmeye gerek kalmadan burada ilklendiriyoruz.
  ayar.mdnsAdi[sizeof(ayar.mdnsAdi) - 1] = '\0';
  if ((uint8_t)ayar.mdnsAdi[0] == 0xFF || ayar.mdnsAdi[0] == '\0') {
    strcpy(ayar.mdnsAdi, "sera");
    Serial.println(F("mDNS adi ilklendirildi: sera"));
  }

  if (ayar.fabrikaAyarlari != EEPROM_SURUM) {
    if (ayar.fabrikaAyarlari == 1923) {
      Serial.println(F("Kullanıcı Web Arayüzünden Sıfırlama İstedi (1923)."));
    } else {
      Serial.println(F("İlk Kurulum veya Bozuk Hafıza. Varsayılanlara dönülüyor."));
    }
    FabrikaAyarlarinaDon();
    Serial.println(F("Fabrika Ayarlarına Dönüldü."));
  } else {
    Serial.println(F("Daha Önce kurulum yapılmış, eski ayarlardan devam edilecek."));
  }

  // EEPROM'dan gelen değerler bozuk olabilir; röle mantığına girmeden önce doğrula
  AyarlariDogrula();

  // V4.1: kullanıcının seçtiği mod ve son rapor günü (ModeUygula hata nedeniyle AP'ye düşebilir)
  kaliciApMode = ayar.apMode;
  {
    uint8_t g = EEPROM.read(RAPOR_GUNU_ADRESI);
    sonRaporGunu = (g >= 1 && g <= 31) ? g : -1;
  }
  UzakOku();  // V4.3
  GunesOku();  // V4.8.0

  if (mailAyarlariTamMi()) {
    Serial.print(F("E-posta bildirimleri AKTIF. Alici: "));
    Serial.println(ayar.aliciMail);
    Serial.print(F("Gunluk rapor saati: "));
    Serial.printf("%02u:%02u\n", (unsigned)ayar.raporSaati, (unsigned)ayar.raporDakikasi);
  } else {
    Serial.println(F("UYARI: E-posta bildirimleri YAPILANDIRILMADI - hicbir uyari maili gonderilmeyecek."));
  }

  // V4.1: NTP istemcisi ModeUygula()'dan ONCE baslatilir; istemci modunda baglanti kurulunca
  // ClientModeBegin() icinden NtpSenkronEt() cagrilir. Eskiden burada ikinci bir update()
  // vardi ve NTPClient'in 60 sn kurali yuzunden normal acilista hic calismiyordu.
  timeClient.begin();

  ModeUygula();

  // V4.1: Hicbir gecerli saat kaynagi yoksa (RTC yok/pil bitmis ve NTP yok) saat
  // gunduz baslangicindan sayilir: gun icindeki faz kayar ama isik/karanlik SURESI korunur.
  // Eskiden saat 00:00'da donuyor ve varsayilan 05-20 ayarinda lamba hic yanmiyordu.
  if (!saatGecerli) {
    yazilimSaatiTemel = DateTime(2000, 1, 1, ayar.gunduzBaslamaSaati, 0, 0);
    yazilimSaatiMillis = millis();
    saatTahmini = true;
    now = yazilimSaatiTemel;
    Serial.println(F("UYARI: Gecerli saat yok. Tahmini saat gunduz baslangicindan basladi; web'den saati ayarlayin."));
  }

  server.on("/", HandleRoot);
  server.on("/backup_json", HandleBackup);
  server.on("/json", HTTP_GET, HandleJson);  // V4.2: mobil uygulama canli durum (CORS'lu, salt okunur)
  // V4.2: mobil uygulama yazma API'si (yalnizca POST + oturum anahtari)
  server.on("/api/giris", HTTP_POST, HandleApiGiris);
  server.on("/api/ayar", HTTP_POST, HandleApiAyar);
  server.on("/api/saat", HTTP_POST, HandleApiSaat);
  server.on("/api/giris", HTTP_OPTIONS, HandleApiOptions);
  server.on("/api/ayar", HTTP_OPTIONS, HandleApiOptions);
  server.on("/api/saat", HTTP_OPTIONS, HandleApiOptions);
  server.on("/api/uzak-eslestir", HTTP_POST, HandleApiUzakEslestir);    // V4.3
  server.on("/api/uzak-eslestir", HTTP_OPTIONS, HandleApiOptions);
  server.on("/api/uzak-sil", HTTP_POST, HandleApiUzakSil);              // V4.4
  server.on("/api/uzak-sil", HTTP_OPTIONS, HandleApiOptions);
  server.begin();
  Serial.println(F("HTTP server started"));

  EkranGosterimZamani = millis();
  SensorOkumaZamani = millis();
  VeriGonderimZamani = millis();
  // İlk sensör okuması yapılmadan KararVer() çalışmasın diye ilk turu bekliyoruz
  SensorOku();
}

// ==============================================================
//        EEPROM'DAN GELEN AYARLARIN AKIL SAĞLIĞI DENETİMİ
// ==============================================================
void AyarlariDogrula() {
  // V4.7.6: 0 artik gecerli bir deger: hizli (gosterim) modu = 20 sn. Eskiden 0 -> 1 dk'ya duzeltiliyordu.
  ayar.tsVeriGondermeSikligi = sinirla(ayar.tsVeriGondermeSikligi, 0, 60, 1);
  ayar.nemHedefGunduz = sinirla(ayar.nemHedefGunduz, 20, 95, 60);
  ayar.nemHedefGece = sinirla(ayar.nemHedefGece, 20, 95, 55);
  ayar.nemHisterezis = sinirla(ayar.nemHisterezis, 2, 20, 5);
  ayar.sicaklikHedefGunduz = sinirla(ayar.sicaklikHedefGunduz, 10, 40, 24);
  ayar.sicaklikHedefGece = sinirla(ayar.sicaklikHedefGece, 10, 40, 19);
  ayar.sicaklikHisterezis = sinirla(ayar.sicaklikHisterezis, 1, 10, 2);
  // V4.1: ust sinir 95 -> 90. ldrEsik=95'te esik+histerezis 100 oluyor ve isik (en fazla 100)
  // kapatma esigini hic gecemedigi icin sera modunda lamba hic kapanmiyordu.
  if (ayar.ldrEsik > 90 && ayar.ldrEsik <= 95) ayar.ldrEsik = 90;
  ayar.ldrEsik = sinirla(ayar.ldrEsik, 5, 90, 40);
  ayar.ldrHisterezis = sinirla(ayar.ldrHisterezis, 5, 30, 10);
  ayar.termalGradyanEsik = sinirla(ayar.termalGradyanEsik, 2, 20, 8);
  ayar.raporSaati = sinirla(ayar.raporSaati, 0, 23, 8);
  ayar.raporDakikasi = sinirla(ayar.raporDakikasi, 0, 59, 0);

  MdnsAdiniDuzelt();

  ayar.gunduzBaslamaSaati %= 24;
  ayar.geceBaslamaSaati %= 24;
  // İki saat eşitse gündüz/gece koşulu totolojik olarak doğru olur ve gece
  // rejimi hiç uygulanmaz; 12 saat aralıkla ayır.
  if (ayar.gunduzBaslamaSaati == ayar.geceBaslamaSaati) {
    ayar.geceBaslamaSaati = (ayar.gunduzBaslamaSaati + 12) % 24;
  }
  // Eşik + histerezis 100'e yaklaşırsa aydınlatma sera modunda pratikte hiç kapanmaz.
  // V4.1: toplam en fazla 95 ve histerezis 5'in katı (arayüz listesinde bulunsun; eskiden 9 gibi
  // liste dışı bir değer kalıyor, sonraki kayıtta sessizce 5'e iniyordu).
  if ((int)ayar.ldrEsik + (int)ayar.ldrHisterezis > 95) {
    int h = ((95 - (int)ayar.ldrEsik) / 5) * 5;
    if (h < 5) h = 5;
    ayar.ldrHisterezis = (uint8_t)h;
  }
}

// ==============================================================
//                    LOOP (ANA DÖNGÜ)
// ==============================================================
void loop(void) {
  server.handleClient();
  if (mdnsYenidenBaslat) {
    mdnsYenidenBaslat = false;
    if (!ayar.apMode) MdnsBaslat();  // V4.2: yeniden baglanti sonrasi yeni IP duyurulsun
  }
  if (mdnsAktif) MDNS.update();

  if (cihazYenidenBaslat) {
    tumRoleleriKapat();  // Yeniden başlatma boyunca eyleyiciler enerjili kalmasın
    delay(2000);
    ESP.restart();
  }

  if (ModeDegissinmi == 1) {
    bool butonIstegi = modDegisimiButondan;
    modDegisimiButondan = false;
    ayar.apMode = !ayar.apMode;
    ModeDegissinmi = 0;
    ModeUygula();
    // Mod değişikliği kalıcı olsun; eskiden sadece RAM'de kalıyordu.
    // V4.1: Yalnızca kullanıcı isteği (buton) veya başarılı istemci bağlantısı kalıcı mod olur.
    // Eskiden bağlanamayıp AP'ye düşüş de yazılıyordu; elektrik kesintisinden sonra cihaz AP
    // modunda açılıp kayıtlı ağı denemek için 10 dk bekliyordu.
    if (butonIstegi || !ayar.apMode) {
      kaliciApMode = ayar.apMode;
      EepromYaz();
    }
  }

  if (resetOnayBekleniyor) {
    if (millis() - resetTalepZamani > 30000) {
      resetOnayBekleniyor = false;
      Serial.println(F("Sifirlama talebi zaman asimina ugradi (30 sn gecti). Iptal edildi."));
    }
  }

  if (digitalRead(0) == LOW) {
    if (!butonBasiliDurumu) {
      butonBasiliDurumu = true;
      butonBasmaZamani = millis();
      uzunBasimTetiklendi = false;
    } else {
      unsigned long basiliKalinanSure = millis() - butonBasmaZamani;
      if (basiliKalinanSure > 10000 && !uzunBasimTetiklendi) {
        uzunBasimTetiklendi = true;
        Serial.println(F("Butona 10 saniye basili tutuldu! ZORUNLU SIFIRLAMA yapiliyor..."));
        ayar.fabrikaAyarlari = 1923;
        EepromYaz();
        tumRoleleriKapat();
        lcd.clear();
        lcd.setCursor(2, 1);
        lcd.print("SISTEM SIFIRLANDI!");
        delay(2000);
        ESP.restart();
      }
    }
  } else {
    if (butonBasiliDurumu) {
      unsigned long basiliKalinanSure = millis() - butonBasmaZamani;
      butonBasiliDurumu = false;

      if (!uzunBasimTetiklendi && basiliKalinanSure > 50) {
        if (resetOnayBekleniyor) {
          Serial.println(F("Web talebi onaylandi! Fabrika ayarlarina donuluyor..."));
          ayar.fabrikaAyarlari = 1923;
          EepromYaz();
          tumRoleleriKapat();
          delay(500);
          ESP.restart();
        } else if (basiliKalinanSure < KISA_BASIS_UST_MS) {
          if (ModeDegissinmi == 0) {
            Serial.println(F("Flash Dugmesine basildi. Wi-Fi modu degisecek."));
            ModeDegissinmi = 1;
            modDegisimiButondan = true;
          }
        } else {
          // V4.1: LCD'de HARD RESET geri sayimi gorunurken birakmak = iptal (mod degismez)
          Serial.println(F("Buton 10 sn dolmadan birakildi: zorunlu sifirlama iptal edildi."));
        }
      }
    }
  }

  if ((millis() - EkranGosterimZamani) > 1000) {
    EkranGosterimZamani = millis();
    EkranaYaz();
  }

  if (ayar.apMode == true && (millis() - WapAdminBaglanmaZamani) > 600000) {
    if (kaliciApMode && WiFi.softAPgetStationNum() > 0) {
      // V4.1: Kullanıcı AP modunu kendisi seçtiyse ve AP'ye bağlı telefon/bilgisayar varsa (ör. derste
      // arayüz gösterilirken) ağı kesme. Eskiden 10 dk'da bir AP ~11 sn kapanıyor, bağlı cihazlar
      // düşüyordu. Bağlantı hatası yüzünden açılmış AP'de kayıtlı ağ yine 10 dk'da bir denenir.
      WapAdminBaglanmaZamani = millis();
      Serial.println(F("AP'ye bagli istemci var; istemci moduna donus 10 dk ertelendi."));
    } else {
      ModeDegissinmi = true;
      Serial.println(F("WAP modunda belirlenen zamanda admin baglanmadi, Client Mod a donuluyor"));
    }
  }

  if ((millis() - SensorOkumaZamani) > 1000) {
    SensorOkumaZamani = millis();
    SensorOku();
    KararVer();
    agIsiSonrasiKontrolBekleniyor = false;  // V4.7.6: kontrol turu tamamlandi, siradaki ag islemi baslayabilir
  }

  // V4.7.6: Komut kanali kullanilmiyorsa (eslesmis telefon yok / kanal tanimsiz) okuma yapilmaz; eski hata
  // sayaci hizli modu sonsuza kadar geri cekilmede tutmasin.
  if (UzakTelefonSayisi() == 0 || uzak.komutKanali == 0) komutArtArdaHata = 0;

  // V4.7.6: Gonderim araligi tek noktadan hesaplanir (VeriGonderimAraligiMs): olagan modda web formundaki
  // dakika, hizli modda (tsVeriGondermeSikligi == 0) 20 sn, hizli modda bulut sorunluyken 1 dk.
  // Sıklık 0 eskiden "her turda gönder" (ThingSpeak seli) anlamına gelebiliyordu; artık 0 = hızlı mod
  // ve aralık hiçbir durumda 20 sn'nin altına inmez.
  uint32_t gonderimAraligi = VeriGonderimAraligiMs();
  // V4.7: yeni uzaktan komut sonucu varsa gonderim one alinir. Eskiden onay olagan araligi (1-15 dk)
  // bekliyordu; uygulama 8 dk bekledigi icin 10-15 dk aralikta "cihazdan yanit gelmedi" diyordu.
  bool erkenGonderim = uzakSonucGonderilecek && (millis() - VeriGonderimZamani) > TS_MIN_ARALIK_MS;
  // V4.7.6: agIsiSonrasiKontrolBekleniyor - onceki ag isleminden sonra kontrol turu calismadan yenisi baslamaz
  if (!agIsiSonrasiKontrolBekleniyor && ((millis() - VeriGonderimZamani) > gonderimAraligi || erkenGonderim)) {
    VeriGonderimZamani = millis();
    uzakSonucGonderilecek = false;
    ThingSpeakGonder();
    // V4.7.6: Aralik islemin BITISINDEN sayilir. Eskiden yalnizca basinda kuruluyordu: yavas bir gonderimin
    // sunucuya varisi ile bir sonrakinin varisi arasi 15 sn'nin altina dusebiliyor (ThingSpeak reddeder),
    // islem araliktan uzun surerse de biter bitmez yeniden basliyordu.
    VeriGonderimZamani = millis();
    // Bloklayan ağ işleminden sonra zamanlayıcıları tazele ki sensör/röle
    // döngüsü bir tur atlamasın
    SensorOkumaZamani = millis();
    EkranGosterimZamani = millis();
    agIsiSonrasiKontrolBekleniyor = true;
  }

  // V4.3: imzali uzaktan ayar komutlari (eslesmis ve komut kanali tanimliysa)
  // V4.7.6: aralik KomutOkumaAraligiMs() (olagan 2 dk; hizli modda 15 sn, bulut sorunluyken yine 2 dk)
  if (!agIsiSonrasiKontrolBekleniyor
      && UzakTelefonSayisi() > 0 && uzak.komutKanali != 0 && !ayar.apMode && WiFi.status() == WL_CONNECTED
      && (sonKomutKontrol == 0 || (millis() - sonKomutKontrol) > KomutOkumaAraligiMs())) {
    UzakKomutlariKontrolEt();
    sonKomutKontrol = millis();  // V4.7.6: islemin bitisinden sayilir (eskiden basinda kuruluyordu)
    if (sonKomutKontrol == 0) sonKomutKontrol = 1;
    SensorOkumaZamani = millis();
    EkranGosterimZamani = millis();
    agIsiSonrasiKontrolBekleniyor = true;
  }

  // NTP'yi periyodik olarak yeniden senkronize et (eski kodda sadece setup'ta vardı)
  // V4.1: Başarısız denemeden sonra 5 dk beklenir. Eskiden NTP erişilemezse (UDP 123 engelli
  // ağ) her döngü turunda forceUpdate() ~1 sn bloklanıyordu.
  // V4.7.6: NTP de bir ag islemidir; diger ag islemleriyle art arda calismaz.
  if (!agIsiSonrasiKontrolBekleniyor && !ayar.apMode && WiFi.status() == WL_CONNECTED) {
    unsigned long ntpAralik = sonNtpDenemesiBasarili ? NTP_SENKRON_ARALIGI : NTP_YENIDEN_DENEME;
    if (sonNtpDeneme == 0 || (millis() - sonNtpDeneme) > ntpAralik) {
      NtpSenkronEt();
      agIsiSonrasiKontrolBekleniyor = true;
    }
  }
}

// ==============================================================
//                  SİSTEM YARDIMCI FONKSİYONLARI
// ==============================================================
void FabrikaAyarlarinaDon() {
  // Yapının tamamını sıfırla: strcpy(dst, "") yalnızca tek bayt (null) yazar ve
  // eski şifre/anahtar baytları EEPROM'da okunabilir hâlde kalırdı.
  memset(&ayar, 0, sizeof(ayar));

  strcpy(ayar.adminPassword, FABRIKA_ADMIN_SIFRESI);
  strcpy(ayar.ssid, "kablosuz");
  strcpy(ayar.password, "12345678");
  strcpy(ayar.tsApiKeyWrite, "AAAAAAAAA");
  strcpy(ayar.tsApiKeyRead, "BBBBBBBBB");
  ayar.tsChannelid = 0;
  ayar.tsVeriGondermeSikligi = 1;
  ayar.nemHedefGunduz = 60;
  ayar.nemHedefGece = 55;
  ayar.nemHisterezis = 5;
  ayar.sicaklikHedefGunduz = 24;
  ayar.sicaklikHedefGece = 19;
  ayar.sicaklikHisterezis = 2;
  ayar.gunduzBaslamaSaati = 5;
  ayar.geceBaslamaSaati = 20;
  ayar.ldrEsik = 40;
  ayar.ldrHisterezis = 10;
  ayar.seraModu = false;
  ayar.fabrikaAyarlari = EEPROM_SURUM;
  ayar.apMode = 1;
  strcpy(ayar.gondericiMail, "");
  strcpy(ayar.uygulamaSifresi, "");
  strcpy(ayar.aliciMail, "");
  ayar.raporSaati = 8;
  ayar.raporDakikasi = 0;
  ayar.termalGradyanEsik = 8;  // varsayilan: 8°C T1-T2 farki ust siniri
  strcpy(ayar.mdnsAdi, "sera");
  EEPROM.put(0, ayar);
  // V4.3: uzaktan erisim anahtari ve komut kanali da silinir
  memset(&uzak, 0, sizeof(uzak));
  uzak.isaret = UZAK_ISARET;
  EEPROM.put(UZAK_ADRESI, uzak);
  GunesVarsayilan();  // V4.8.0: konum Kirsehir, dogal isik egrisi
  EEPROM.put(GUNES_ADRESI, gunes);
  EEPROM.commit();
  ModeDegissinmi = 0;
}

// ==============================================================
//                    SENSÖRLERİ OKU
// ==============================================================
// HTU21D kutuphanesi I2C hatasinda NaN degil 998 (zaman asimi) / 999 (CRC)
// dondurur. Bu sayisal degerler karara sizarsa role mantigi bozulur.
static inline bool htuHataKodu(float v) {
  return (v > 900.0);
}

void SensorOku(void) {
  SaatiOku();  // V4.1: RTC okumasi dogrulanir, RTC yoksa yazilim saati ilerler

  BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
  BME280::PresUnit presUnit(BME280::PresUnit_Pa);
  float hamPres, hamTempBME, hamNemBME;
  bme.read(hamPres, hamTempBME, hamNemBME, tempUnit, presUnit);
  hamPres = hamPres / 100;

  float hamNemHTU = HTU21d.readHumidity();
  float hamTempHTU = HTU21d.readTemperature();

  // LDR Hareketli Ortalama (Moving Average)
  static uint16_t ldrOkumaGecmisi[10] = {0};
  static uint8_t ldrOkumaIndeks = 0;
  static bool ldrIlkOkuma = true;

  uint16_t anlikLdr = map(analogRead(A0), 0, 1023, 0, 100);
  if (anlikLdr > 100) anlikLdr = 100;
  
  if (ldrIlkOkuma) {
    for (int i = 0; i < 10; i++) ldrOkumaGecmisi[i] = anlikLdr;
    ldrIlkOkuma = false;
  } else {
    ldrOkumaGecmisi[ldrOkumaIndeks] = anlikLdr;
    ldrOkumaIndeks = (ldrOkumaIndeks + 1) % 10;
  }
  
  uint16_t ldrToplam = 0;
  for (int i = 0; i < 10; i++) ldrToplam += ldrOkumaGecmisi[i];
  isik = ldrToplam / 10;

  // --- SENSOR ARIZA TESPITI (NaN / hata kodu / aralik-disi deger) ---
  // V4.1: SparkFun HTU21D formulu yogusmaya yakin ortamda %100'u biraz asabilir (-6..119).
  // Eskiden %100.5 gibi bir okuma sensoru "arizali" yapiyor ve kontrol tam da nemin en yuksek
  // oldugu anda golge sensorune geciyordu. Kucuk asimlar sinira kirpilir.
  if (!htuHataKodu(hamNemHTU)) {
    if (hamNemHTU > 100.0 && hamNemHTU <= 110.0) hamNemHTU = 100.0;
    if (hamNemHTU < 0.0 && hamNemHTU >= -10.0) hamNemHTU = 0.0;
  }
  if (hamNemBME > 100.0 && hamNemBME <= 110.0) hamNemBME = 100.0;

  bool htuHamGecerli = !isnan(hamTempHTU) && !isnan(hamNemHTU)
                       && !htuHataKodu(hamTempHTU) && !htuHataKodu(hamNemHTU)
                       && hamTempHTU >= -40 && hamTempHTU <= 125 && hamNemHTU >= 0 && hamNemHTU <= 100;
  // V4.1: basinc BME280'in sicaklik/nem gecerliligine dahil DEGIL; yalnizca spesifik nemi etkiler.
  bool bmeHamGecerli = !isnan(hamTempBME) && !isnan(hamNemBME)
                       && hamTempBME >= -40 && hamTempBME <= 85
                       && hamNemBME >= 0 && hamNemBME <= 100;
  basincGecerli = !isnan(hamPres) && hamPres >= 300 && hamPres <= 1100;
  pres = hamPres;

  // V4.1: Tek hatali okuma sensoru arizali yapmaz. Eskiden tek bir 998/999 okumasi kontrolu
  // aninda golge sensorune geciriyor, isitici/nem roleleri ~1 sn'lik darbelerle cirpiniyordu
  // (kanopi 25 C, golge 21 C, hedef 24+-2: tek hatada isitici acilip bir sonraki turda kapaniyordu).
  // Art arda SENSOR_HATA_ESIGI hataya kadar son gecerli deger kullanilir.
  static uint8_t htuHataSayac = 0, bmeHataSayac = 0;
  static float sonTempHTU = NAN, sonNemHTU = NAN, sonTempBME = NAN, sonNemBME = NAN;

  if (htuHamGecerli) {
    htuHataSayac = 0;
    sonTempHTU = hamTempHTU;
    sonNemHTU = hamNemHTU;
    tempHTU = hamTempHTU;
    nemHTU = hamNemHTU;
    htuGecerli = true;
  } else if (htuHataSayac < SENSOR_HATA_ESIGI && !isnan(sonTempHTU)) {
    htuHataSayac++;
    tempHTU = sonTempHTU;
    nemHTU = sonNemHTU;
    htuGecerli = true;
  } else {
    if (htuHataSayac < 255) htuHataSayac++;
    tempHTU = hamTempHTU;
    nemHTU = hamNemHTU;
    htuGecerli = false;
  }

  if (bmeHamGecerli) {
    bmeHataSayac = 0;
    sonTempBME = hamTempBME;
    sonNemBME = hamNemBME;
    tempBME = hamTempBME;
    nemBME = hamNemBME;
    bmeGecerli = true;
  } else if (bmeHataSayac < SENSOR_HATA_ESIGI && !isnan(sonTempBME)) {
    bmeHataSayac++;
    tempBME = sonTempBME;
    nemBME = sonNemBME;
    bmeGecerli = true;
  } else {
    if (bmeHataSayac < 255) bmeHataSayac++;
    tempBME = hamTempBME;
    nemBME = hamNemBME;
    bmeGecerli = false;
  }

  sensorArizaRiski = !htuGecerli || !bmeGecerli;

  // --- KONTROL DEGERI ---
  // Kanopi sensoru (T1/HTU21D) arizaliysa golge sensorune (T2/BME280) devredilir.
  // V4.1: Golge bolgesi kanopiden serin oldugu icin eskiden BME280 degeri dogrudan kullaniliyor,
  // isitici golge hedefe ulasana kadar calisip kanopiyi asiri isitiyordu. Artik kanopi sicakligi
  // ayni lamba durumunda son olculen T1-T2 farkiyla, bagil nem ayni buhar basinci varsayimiyla
  // tahmin edilir. Fark 0..termalGradyanEsik araligina kirpilir (negatif fark isitmayi artirmasin).
  kontrolYedekSensorde = false;
  if (htuGecerli) {
    kontrolSicaklik = tempHTU;
    kontrolNem = nemHTU;
  } else if (bmeGecerli) {
    float dT = role4Acikmi ? sonGradyanLambaAcik : sonGradyanLambaKapali;
    if (dT < 0) dT = 0;
    if (dT > (float)ayar.termalGradyanEsik) dT = (float)ayar.termalGradyanEsik;
    kontrolSicaklik = tempBME + dT;
    float esGolge = 0.6108 * exp((17.27 * tempBME) / (237.7 + tempBME));
    float esKanopi = 0.6108 * exp((17.27 * kontrolSicaklik) / (237.7 + kontrolSicaklik));
    kontrolNem = nemBME * esGolge / esKanopi;
    if (kontrolNem > 100) kontrolNem = 100;
    kontrolYedekSensorde = true;
  } else {
    // Her iki sensor de gecersizse hicbir fiziksel hesap yapma. NaN ve 998/999
    // degerleri tum kirpma kontrollerini sessizce gecer ve buluta/maile sizardi.
    // V4.1: 0 yerine NAN: eskiden VPD=0 ve terleme indeksi=0 ThingSpeak'e gercek olcum gibi gidiyordu.
    kontrolSicaklik = NAN;
    kontrolNem = NAN;
    cigNoktasi = NAN;
    vpd = NAN;
    mutlakNem = NAN;
    spesifikNem = NAN;
    terlemeIndeksi = NAN;
    termalGradyan = NAN;
    return;
  }

  // --- ÇİĞ NOKTASI HESAPLAMASI (Magnus-Tetens) ---
  float a = 17.27;
  float b = 237.7;
  if (kontrolNem > 0) {
    float alpha = ((a * kontrolSicaklik) / (b + kontrolSicaklik)) + log(kontrolNem / 100.0);
    cigNoktasi = (b * alpha) / (a - alpha);
  } else {
    cigNoktasi = NAN;  // V4.1: bayat deger fungal karara girmesin
  }

  // --- EDGE HESAPLAMALARI (kanopi/T1 referansli) ---
  // Doymus buhar basinci es (kPa) - Tetens denklemi
  float es = 0.6108 * exp((a * kontrolSicaklik) / (b + kontrolSicaklik));
  // Gercek buhar basinci ea (kPa)
  float ea = es * (kontrolNem / 100.0);

  // 1) VPD - Vapor Pressure Deficit (kPa)
  vpd = es - ea;
  if (vpd < 0) vpd = 0;

  // 2) Mutlak nem (g/m^3): AH = ea_Pa / (Rv * T) ; Rv = 461.5 J/(kg·K)
  float eaPa = ea * 1000.0;
  float tK = kontrolSicaklik + 273.15;
  mutlakNem = (eaPa / (461.5 * tK)) * 1000.0;  // kg/m^3 -> g/m^3

  // 3) Karisim orani (g/kg): w = 0.622 * ea / (P - ea)  (kPa)
  //    NOT: Bu spesifik nem degil KARISIM ORANIDIR. Spesifik nem icin
  //    q = 0.622*ea / (P - 0.378*ea) kullanilmalidir; fark ~%1-2.
  spesifikNem = NAN;  // V4.1: basinc gecersizken bayat deger gosterilmesin
  if (basincGecerli) {
    float pKpa = pres / 10.0;  // hPa -> kPa
    if (pKpa > ea) {
      spesifikNem = (0.622 * ea / (pKpa - ea)) * 1000.0;  // kg/kg -> g/kg
    }
  }

  // 4) Terleme indeksi (0-100): VPD'nin fizyolojik banda gore olceklenmesi
  float ti = (vpd / 1.6) * 100.0;
  if (ti > 100) ti = 100;
  if (ti < 0) ti = 0;
  terlemeIndeksi = ti;

  // --- T1-T2 TERMAL GRADYAN (CIFT SENSOR DENETIMI) ---
  // V4.1: yedek sensor tahmini icin lamba durumuna gore son gecerli fark saklanir. Yalnizca iki
  // sensor de TAZE okunmusken (tutma turunda degil) ve lamba durumu en az 10 dk degismemisken
  // kaydedilir; aksi halde lamba anahtarlamasindan hemen sonraki gecici fark donup kalabiliyordu.
  static bool gradyanLambaDurumu = false;
  static unsigned long gradyanDurumDegisim = 0;
  if (role4Acikmi != gradyanLambaDurumu) {
    gradyanLambaDurumu = role4Acikmi;
    gradyanDurumDegisim = millis();
  }
  if (!sensorArizaRiski) {
    termalGradyan = tempHTU - tempBME;  // kanopi - golge
    bool taze = (htuHataSayac == 0 && bmeHataSayac == 0);
    bool oturdu = (millis() - gradyanDurumDegisim) > GRADYAN_LAMBA_ISINMA;
    if (taze && oturdu) {
      if (role4Acikmi) sonGradyanLambaAcik = termalGradyan;
      else sonGradyanLambaKapali = termalGradyan;
    }
  } else {
    termalGradyan = NAN;  // Sensor arizasinda bayat deger gosterilmesin (V4.1: 0 yerine NAN)
  }
}

// ==============================================================
//                    KARAR VER (OTOMASYON MANTIĞI)
// ==============================================================
// V4.1: `now`, kontrolSicaklik/kontrolNem ve sensör geçerliliği SensorOku() içinde tek noktada
// hesaplanır (KararVer her zaman SensorOku'dan hemen sonra çağrılır). Eskiden iki fonksiyon
// geçerliliği farklı tanımlıyordu.
void KararVer(void) {

  // 1. ÖNCE AYDINLATMA VE ZAMAN DİLİMİ (Gündüz/Gece) BELİRLENİR
  // V4.8.0: Sera modunda (ve saat geçerliyken) gündüz rejimi, enlem/boylam/mevsimden hesaplanan
  // gün doğumu–gün batımı penceresidir; aydınlatma ve gündüz/gece sıcaklık-nem hedefleri buna uyar.
  // Saat geçersiz/tahminiyse veya Bitki Odası modunda eski (manuel saat) davranış aynen sürer.
  gunesRejimiAktif = ayar.seraModu && saatGecerli;
  etkinLdrEsik = ayar.ldrEsik;
  if (gunesRejimiAktif) {
    static int sonYilGunu = -1, sonDakika = -1;
    static int16_t sonEnlem = 0, sonBoylam = 0;
    int yilGunu = GunesYilGunu(now.year(), now.month(), now.day());
    int dakika = now.hour() * 60 + now.minute();
    if (yilGunu != sonYilGunu || dakika != sonDakika || gunes.enlemX100 != sonEnlem || gunes.boylamX100 != sonBoylam) {
      GunesHesapla(gunes.enlemX100 / 100.0f, gunes.boylamX100 / 100.0f, SAAT_DILIMI_SN / 60, yilGunu, dakika, gunesSonuc);
      sonYilGunu = yilGunu; sonDakika = dakika; sonEnlem = gunes.enlemX100; sonBoylam = gunes.boylamX100;
    }
    isikAktifmi = gunesSonuc.gunduz;
    if (gunes.isikModu == 0) {
      int e = (int)(ayar.ldrEsik * GunesIsikKatsayisi(gunesSonuc) + 0.5f);
      etkinLdrEsik = (e < 0) ? 0 : e;
    }
  } else if (ayar.gunduzBaslamaSaati < ayar.geceBaslamaSaati) {
    if ((now.hour() >= ayar.gunduzBaslamaSaati) && (now.hour() < ayar.geceBaslamaSaati)) {
      isikAktifmi = true;
    } else {
      isikAktifmi = false;
    }
  } else {
    if ((now.hour() >= ayar.gunduzBaslamaSaati) || (now.hour() < ayar.geceBaslamaSaati)) {
      isikAktifmi = true;
    } else {
      isikAktifmi = false;
    }
  }

  // V4.1: Lamba katkısı ölçümü. Lamba açıldıktan 15-30 sn sonra (LDR'nin 10 örneklik ortalaması
  // oturduktan sonra) LDR'nin açılış öncesine göre en büyük artışı lambanın payı kabul edilir.
  // Bloklayan bir işlem (mail/ThingSpeak) pencereyi kaçırtırsa ilk fırsatta bir kez ölçülür.
  bool oncekiLambaDurumu = role4Acikmi;
  if (role4Acikmi && lambaAcilisZamani != 0) {
    unsigned long acikSure = millis() - lambaAcilisZamani;
    if (acikSure > LAMBA_KATKI_OLCUM_GECIKMESI
        && (acikSure < LAMBA_KATKI_OLCUM_SURESI || !lambaKatkiOlculdu)) {
      int k = (int)isik - (int)isikAcilisOncesi;
      if (k > lambaKatkisi) lambaKatkisi = k;
      lambaKatkiOlculdu = true;
    }
  }

  // Aydınlatma Rölesi Kararı
  if (isikAktifmi) {
    if (ayar.seraModu) {
      // Lamba LDR'yi aydınlattığı için geri besleme döngüsü oluşur. Minimum
      // açık/kapalı süresi koymadan röle saniyede bir çırpınabilir.
      // V4.1: Bekleme süresi döngüyü yalnızca yavaşlatıyordu (LDR lambayı görüyorsa 120 sn açık /
      // 120 sn kapalı çevrim). Lamba açıkken kapatma kararı ölçülen lamba katkısı düşülmüş
      // tahmini ortam ışığıyla verilir.
      bool yeniIsikDurumu = role4Acikmi;
      int ortamIsigi = (int)isik;
      if (role4Acikmi && lambaKatkiOlculdu) {
        // isik 100'de kırpıldığı için katkı >= 100-(eşik+histerezis) olursa kapatma koşulu hiç
        // sağlanamaz ve lamba gün sonuna kadar yanardı. Katkı bu sınırın altında tutulur: LDR
        // doyuma ulaştığında (ortam + lamba >= 100) lamba kapatılıp ortam yeniden ölçülür
        // (lamba LDR'yi doyuruyorsa davranış V4.0'daki 2 dk'lık bekleme döngüsüne döner).
        int katkiUst = 100 - (etkinLdrEsik + (int)ayar.ldrHisterezis) - 1;
        int katki = lambaKatkisi;
        if (katki > katkiUst) katki = katkiUst;
        if (katki < 0) katki = 0;
        ortamIsigi -= katki;
      }
      // V4.8.0: etkinLdrEsik = sabit esik modunda ldrEsik; dogal isik egrisi modunda ldrEsik x (anlik
      // gunes yuksekligine bagli beklenen isik katsayisi). Takviye yalniz olculen isik BEKLENENDEN dusukse.
      if (!role4Acikmi && (int)isik < etkinLdrEsik) {
        yeniIsikDurumu = true;
      } else if (role4Acikmi && ortamIsigi > etkinLdrEsik + (int)ayar.ldrHisterezis) {
        yeniIsikDurumu = false;
      }
      if (yeniIsikDurumu != role4Acikmi) {
        if (isikSonDegisim == 0 || (millis() - isikSonDegisim) > ISIK_MIN_BEKLEME) {
          role4Acikmi = yeniIsikDurumu;
          isikSonDegisim = millis();
        }
      }
    } else {
      role4Acikmi = true;
    }
  } else {
    role4Acikmi = false;
  }

  // V4.1: Lamba açılış anı (katkı ölçümü ve ters gradyan denetimi için)
  if (role4Acikmi && !oncekiLambaDurumu) {
    lambaAcilisZamani = millis();
    if (lambaAcilisZamani == 0) lambaAcilisZamani = 1;
    isikAcilisOncesi = isik;
    lambaKatkisi = 0;
    lambaKatkiOlculdu = false;
  } else if (!role4Acikmi) {
    lambaAcilisZamani = 0;
  }

  // 2. HEDEFLERİN SEÇİLMESİ (Gündüz mü Gece mi?)
  if (isikAktifmi) {
    hedefSicaklik = ayar.sicaklikHedefGunduz;
    hedefNem = ayar.nemHedefGunduz;
  } else {
    hedefSicaklik = ayar.sicaklikHedefGece;
    hedefNem = ayar.nemHedefGece;
  }

  // 2b. GÜVENLİ MOD: her iki sensör de geçersizse hiçbir iklim eyleyicisini
  // sürme. Aksi hâlde 998/999 hata kodları karara girer ve nem alma fanı
  // (998 > hedefNem koşulu asla kapanmadığı için) kalıcı olarak çalışır.
  bool kontrolGecersiz = (!htuGecerli && !bmeGecerli)
                         || isnan(kontrolSicaklik) || isnan(kontrolNem);
  if (kontrolGecersiz) {
    isitmaAktifmi = false;
    nemlendirmeAktifmi = false;
    nemalmaAktifmi = false;
    role1Acikmi = false;
    role2Acikmi = false;
    role3Acikmi = false;
    roleyiSur(role_1_Pin, false);
    roleyiSur(role_2_Pin, false);
    roleyiSur(role_3_Pin, false);
    roleyiSur(role_4_Pin, role4Acikmi);  // Aydınlatma saate bağlı, sensöre değil
    // V4.1: Ölçülemeyen riskler bayat gösterilmesin ve yöneticiye haber verilsin. Eskiden ısıtıcı
    // ve nem cihazları süresiz ve sessizce kapalı kalıyor, hiçbir e-posta gitmiyordu.
    fungalRisk = false;
    termalGradyanRiski = false;
    static unsigned long sonArizaMaili = 0;
    if (sonArizaMaili == 0 || (millis() - sonArizaMaili) > MAIL_BEKLEME_SURESI) {
      if (SensorArizaMailiAt()) sonArizaMaili = millis();
      else sonArizaMaili = millis() - MAIL_BEKLEME_SURESI + MAIL_YENIDEN_DENEME;
      if (sonArizaMaili == 0) sonArizaMaili = 1;
    }
    return;
  }

  // 3. NEM KARARLARI (Yeni hedefNem değişkenine göre)
  // Nem Alma
  if (kontrolNem > (hedefNem + ayar.nemHisterezis)) {
    nemalmaAktifmi = true;
  } else if (kontrolNem <= hedefNem) {
    nemalmaAktifmi = false;
  }

  // Nemlendirme
  if (kontrolNem < (hedefNem - ayar.nemHisterezis)) {
    nemlendirmeAktifmi = true;
  } else if (kontrolNem >= hedefNem) {
    nemlendirmeAktifmi = false;
  }

  // 4. SICAKLIK KARARLARI
  if (kontrolSicaklik < (hedefSicaklik - ayar.sicaklikHisterezis)) {
    isitmaAktifmi = true;
  } else if (kontrolSicaklik >= hedefSicaklik) {
    isitmaAktifmi = false;
  }

  // 4b. V4.1: MUTLAK ISITICI KESMESİ — ayardan bağımsız son savunma hattı. Geçerli herhangi bir
  // sensör MUTLAK_SICAKLIK_KESME değerine ulaşırsa ısıtıcı kapanır (yedek sensör tahmini
  // yanılsa bile).
  float enYuksekSicaklik = kontrolSicaklik;
  if (htuGecerli && tempHTU > enYuksekSicaklik) enYuksekSicaklik = tempHTU;
  if (bmeGecerli && tempBME > enYuksekSicaklik) enYuksekSicaklik = tempBME;
  if (enYuksekSicaklik >= MUTLAK_SICAKLIK_KESME) {
    if (isitmaAktifmi) Serial.println(F("EMNIYET: Mutlak sicaklik kesmesi - isitici kapatildi."));
    isitmaAktifmi = false;
  }

  // 5. DONANIM TETİKLEME
  // V4.1: Röleler e-posta gönderiminden ÖNCE yazılır. Eskiden bu adım en sondaydı ve TLS mail
  // gönderimi (5-15 sn) boyunca yeni kararlar pinlere yazılmıyordu; fungal risk ile nem alma
  // kararı çoğunlukla aynı turda doğduğu için nem alma fanı tam mail süresi kadar geç açılıyordu.
  role1Acikmi = nemalmaAktifmi;
  roleyiSur(role_1_Pin, role1Acikmi);
  role2Acikmi = nemlendirmeAktifmi;
  roleyiSur(role_2_Pin, role2Acikmi);
  role3Acikmi = isitmaAktifmi;
  roleyiSur(role_3_Pin, role3Acikmi);
  roleyiSur(role_4_Pin, role4Acikmi);

  // V4.1: Her e-posta cihazı saniyelerce bloklar; bir turda en fazla bir gönderim denenir,
  // diğerleri sonraki turlara kalır.
  bool mailDenendi = false;

  // 6. RİSK VE MAİL KONTROLÜ
  // Risk bayrağına histerezis: eşik civarında sensör gürültüsü bayrağı saniyede
  // bir açıp kapatıyordu. Ayrıca sayaç risk temizlenince SIFIRLANMAZ; eskiden
  // sıfırlandığı için 1 saatlik kilit tamamen etkisizdi (her salınımda yeni mail).
  if (!isnan(cigNoktasi)) {  // V4.1: geçersiz çiğ noktasıyla karar verilmez
    float cigFarki = kontrolSicaklik - cigNoktasi;
    if (!fungalRisk && cigFarki <= 2.0) {
      fungalRisk = true;
    } else if (fungalRisk && cigFarki > 3.0) {
      fungalRisk = false;
    }
  }

  if (fungalRisk && !mailDenendi) {
    if (sonMailZamani == 0 || (millis() - sonMailZamani) > MAIL_BEKLEME_SURESI) {
      mailDenendi = true;
      // Gönderim başarısızsa (WiFi yok, SMTP hatası) sayacı tam süre kurma;
      // aksi hâlde gerçek bir uyarı 1 saat boyunca bastırılırdı.
      if (UyariMailiAt(kontrolSicaklik, cigNoktasi, kontrolNem)) {
        sonMailZamani = millis();
      } else {
        sonMailZamani = millis() - MAIL_BEKLEME_SURESI + MAIL_YENIDEN_DENEME;
      }
    }
  }

  // 6b. T1-T2 TERMAL GRADYAN DENETİMİ (CIFT SENSOR - SADECE UYARI)
  // Aydinlatma acikken kanopi (T1) golge bolgeden (T2) belirgin sicak olmasi beklenir.
  // (i)  Fark, ayarlanabilir ust esigi asarsa -> asiri LED termal yuku / yetersiz sirkulasyon
  // (ii) Aydinlatma acikken golge bolge kanopiden sicaksa (gradyan tersine donerse)
  //      -> olasi sensor/hava akisi anomalisi
  // Donanima mudahale edilmez; yalnizca bayrak + e-posta uyarisi uretilir.
  // Gradyan riskine de histerezis (aynı mail seli sorunu)
  // V4.1: Ters gradyan gunduz penceresine (isikAktifmi) degil lambanin gercekten en az 10 dk
  // acik olmasina bagli. Eskiden sera modunda gunes yeterli ve lamba kapaliyken yanlis
  // "Aydinlatma acikken..." uyarisi gidiyordu. Ters gradyana da histerezis: -2.0'da kurulur,
  // -1.0'in ustunde temizlenir.
  if (!sensorArizaRiski && !isnan(termalGradyan)) {
    bool lambaIsinmis = role4Acikmi && lambaAcilisZamani != 0
                        && (millis() - lambaAcilisZamani) > GRADYAN_LAMBA_ISINMA;
    bool gradyanUstAsim = (termalGradyan > (float)ayar.termalGradyanEsik);
    bool gradyanNormal = (termalGradyan < (float)ayar.termalGradyanEsik - 1.0);
    bool gradyanTersine = (lambaIsinmis && termalGradyan < -2.0);
    bool tersineSuruyor = (lambaIsinmis && termalGradyan < -1.0);
    if (!termalGradyanRiski && (gradyanUstAsim || gradyanTersine)) {
      termalGradyanRiski = true;
    } else if (termalGradyanRiski && gradyanNormal && !tersineSuruyor) {
      termalGradyanRiski = false;
    }
  } else {
    termalGradyanRiski = false;
  }

  if (termalGradyanRiski && !mailDenendi) {
    if (sonGradyanMailZamani == 0 || (millis() - sonGradyanMailZamani) > MAIL_BEKLEME_SURESI) {
      mailDenendi = true;
      if (GradyanUyariMailiAt(tempHTU, tempBME, termalGradyan)) {
        sonGradyanMailZamani = millis();
      } else {
        sonGradyanMailZamani = millis() - MAIL_BEKLEME_SURESI + MAIL_YENIDEN_DENEME;
      }
    }
  }

  // 7. GÜNLÜK RAPOR KONTROLÜ
  // Rapor, ham tempHTU/nemHTU yerine yedeklemeli kontrol değerlerini kullanır;
  // aksi hâlde HTU21D arızalıyken mail "nan °C" veya "998 °C" yazardı.
  // V4.1: Eskiden yalnızca tam rapor dakikasında deneniyordu; başarısızsa o dakika boyunca her
  // saniye yeniden denenip cihaz dakikanın ~%90'ında bloklu kalıyor, dakika bitince rapor
  // kayboluyordu. Artık rapor saatinden sonraki 60 dk içinde 5 dk arayla en fazla 3 deneme.
  // Geçerli saat (RTC/NTP/tarayıcı) yoksa rapor gönderilmez. Pencere gece yarısını aşabilir; o
  // durumda rapor, rapor saatinin olduğu (önceki) güne aittir. Deneme hakkı her rapor gününde yenilenir.
  if (saatGecerli && !mailDenendi) {
    int simdiDk = now.hour() * 60 + now.minute();
    int raporDk = ayar.raporSaati * 60 + ayar.raporDakikasi;
    int gecenDk = (simdiDk - raporDk + 1440) % 1440;  // rapor saatinden bu yana geçen dakika
    bool pencerede = gecenDk < RAPOR_GECIKME_PENCERESI_DK;
    int raporGunu = (simdiDk < raporDk) ? (now - TimeSpan(1, 0, 0, 0)).day() : now.day();
    static int raporSayacGunu = -1;
    if (raporGunu != raporSayacGunu) {
      raporSayacGunu = raporGunu;
      raporDenemeSayisi = 0;
    }
    if (pencerede && raporGunu != sonRaporGunu
        && (sonRaporDenemesi == 0 || (millis() - sonRaporDenemesi) > MAIL_YENIDEN_DENEME)) {
      sonRaporDenemesi = millis();
      if (sonRaporDenemesi == 0) sonRaporDenemesi = 1;
      mailDenendi = true;
      bool bitti = false;
      if (GunlukRaporMailiAt(kontrolSicaklik, kontrolNem, basincGecerli ? pres : NAN, isik)) {
        bitti = true;
      } else if (++raporDenemeSayisi >= RAPOR_MAKS_DENEME) {
        Serial.println(F("Gunluk rapor 3 denemede gonderilemedi; bugun icin vazgecildi."));
        bitti = true;
      }
      if (bitti) {
        // Ayın günü EEPROM'da saklanır: pencere içinde yeniden başlatma kopya rapor üretmesin
        sonRaporGunu = raporGunu;
        EEPROM.write(RAPOR_GUNU_ADRESI, (uint8_t)raporGunu);
        EEPROM.commit();  // değer değişmediyse flash'a yazmaz
      }
    }
  }
}

// ==============================================================
//                    EEPROM (KALICI HAFIZA) YÖNETİMİ
// ==============================================================
void EepromOku() {
  EEPROM.get(0, ayar);
}

// V4.3
void UzakOku() {
  EEPROM.get(UZAK_ADRESI, uzak);
  if (uzak.isaret != UZAK_ISARET) {
    UzakErisimV1 eski;
    EEPROM.get(UZAK_ADRESI, eski);
    UzakErisimV2 eski2;
    EEPROM.get(UZAK_ADRESI, eski2);
    UzakErisimV3 eski3;
    EEPROM.get(UZAK_ADRESI, eski3);
    memset(&uzak, 0, sizeof(uzak));
    uzak.isaret = UZAK_ISARET;
    if (eski3.isaret == UZAK_ISARET_V3) {
      // V4.7: V4.5/V4.6 yuvalari aynen tasinir (sure ve sira korunur); sahip kimligi bilinmiyor (0)
      uzak.komutKanali = eski3.komutKanali;
      memcpy(uzak.komutOkumaAnahtari, eski3.komutOkumaAnahtari, sizeof(uzak.komutOkumaAnahtari));
      for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
        uzak.tel[i].dolu = eski3.tel[i].dolu == 1 ? 1 : 0;
        memcpy(uzak.tel[i].ad, eski3.tel[i].ad, sizeof(uzak.tel[i].ad));
        memcpy(uzak.tel[i].gizli, eski3.tel[i].gizli, sizeof(uzak.tel[i].gizli));
        uzak.tel[i].sonSira = eski3.tel[i].sonSira;
        uzak.tel[i].bitisUtc = eski3.tel[i].bitisUtc;
      }
      Serial.println(F("V4.5/V4.6 uzak erisim kaydi V4.7 duzenine tasindi."));
    } else if (eski2.isaret == UZAK_ISARET_V2) {
      // V4.5: V4.4'un 5 yuvasi ilk 5 yuvaya, suresiz olarak tasinir
      uzak.komutKanali = eski2.komutKanali;
      memcpy(uzak.komutOkumaAnahtari, eski2.komutOkumaAnahtari, sizeof(uzak.komutOkumaAnahtari));
      for (uint8_t i = 0; i < 5; i++) {
        uzak.tel[i].dolu = eski2.tel[i].dolu == 1 ? 1 : 0;
        memcpy(uzak.tel[i].ad, eski2.tel[i].ad, sizeof(uzak.tel[i].ad));
        memcpy(uzak.tel[i].gizli, eski2.tel[i].gizli, sizeof(uzak.tel[i].gizli));
        uzak.tel[i].sonSira = eski2.tel[i].sonSira;
        uzak.tel[i].bitisUtc = 0;
      }
      Serial.println(F("V4.4 uzak erisim kaydi 10 telefon duzenine tasindi."));
    } else if (eski.isaret == UZAK_ISARET_V1) {
      // V4.4: V4.3'un tek eslesmesi ve komut kanali korunur (telefonun yeniden eslesmesi gerekmez)
      uzak.komutKanali = eski.komutKanali;
      memcpy(uzak.komutOkumaAnahtari, eski.komutOkumaAnahtari, sizeof(uzak.komutOkumaAnahtari));
      if (eski.eslesik == 1) {
        uzak.tel[0].dolu = 1;
        strcpy(uzak.tel[0].ad, "Telefon 1");
        memcpy(uzak.tel[0].gizli, eski.gizli, sizeof(eski.gizli));
        uzak.tel[0].sonSira = eski.sonSira;
      }
      Serial.println(F("V4.3 uzak erisim kaydi coklu telefon duzenine tasindi."));
    } else {
      Serial.println(F("Uzaktan erisim kaydi ilklendirildi (eslesmemis)."));
    }
    UzakYaz();
  }
  uzak.komutOkumaAnahtari[sizeof(uzak.komutOkumaAnahtari) - 1] = '\0';
  for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
    uzak.tel[i].ad[sizeof(uzak.tel[i].ad) - 1] = '\0';
    if (uzak.tel[i].dolu != 1) uzak.tel[i].dolu = 0;
  }
}

// V4.5: cihaz saatine gore simdiki UTC (saat gecersizse 0)
uint32_t UzakSimdiUtc() {
  return saatGecerli ? (uint32_t)(now.unixtime() - SAAT_DILIMI_SN) : 0;
}

// Sureli yuvanin suresi doldu mu? Saat gecersizken sureli yuva guvenlik geregi "dolmus" sayilir.
bool UzakSuresiDoldu(const UzakTelefon& t) {
  if (t.bitisUtc == 0) return false;
  uint32_t s = UzakSimdiUtc();
  return s == 0 || s >= t.bitisUtc;
}

// Bitis anini yerel saatle "GG.AA SS:DD" bicimine cevirir
String UzakBitisMetni(uint32_t bitisUtc) {
  DateTime d(bitisUtc + SAAT_DILIMI_SN);
  char b[16];
  snprintf(b, sizeof(b), "%02u.%02u %02u:%02u", (unsigned)d.day(), (unsigned)d.month(), (unsigned)d.hour(), (unsigned)d.minute());
  return String(b);
}

uint8_t UzakTelefonSayisi() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) if (uzak.tel[i].dolu) n++;
  return n;
}

void UzakYaz() {
  EEPROM.put(UZAK_ADRESI, uzak);
  if (!EEPROM.commit()) Serial.println(F("HATA: Uzak erisim kaydi EEPROM'a yazilamadi!"));
}

void EepromYaz() {
  // V4.1: RAM'deki mod bağlantı hatası nedeniyle geçici AP olabilir; EEPROM'a kullanıcının
  // seçtiği mod yazılır.
  bool calisanMod = ayar.apMode;
  ayar.apMode = kaliciApMode;
  EEPROM.put(0, ayar);
  ayar.apMode = calisanMod;
  if (EEPROM.commit()) {
    // Wi-Fi şifresini seri porta yazdırmıyoruz (eski kod yazdırıyordu).
    Serial.println(F("Ayarlar EEPROM'a basariyla kaydedildi."));
  } else {
    Serial.println(F("HATA: EEPROM commit basarisiz! Ayarlar KAYDEDILMEDI."));
  }
}

// ==============================================================
// V4.8.0: GUNES / KONUM AYARI (EEPROM'da UzakErisim'in arkasinda)
// ==============================================================
void GunesVarsayilan() {
  memset(&gunes, 0, sizeof(gunes));
  gunes.isaret = GUNES_ISARET;
  gunes.enlemX100 = GUNES_VARSAYILAN_ENLEM_X100;
  gunes.boylamX100 = GUNES_VARSAYILAN_BOYLAM_X100;
  gunes.isikModu = 0;
}

void GunesYaz() {
  EEPROM.put(GUNES_ADRESI, gunes);
  if (!EEPROM.commit()) Serial.println(F("HATA: Gunes/konum ayari EEPROM'a yazilamadi!"));
}

void GunesDogrula() {
  if (gunes.enlemX100 < -6600 || gunes.enlemX100 > 6600) gunes.enlemX100 = GUNES_VARSAYILAN_ENLEM_X100;
  if (gunes.boylamX100 < -18000 || gunes.boylamX100 > 18000) gunes.boylamX100 = GUNES_VARSAYILAN_BOYLAM_X100;
  if (gunes.isikModu > 1) gunes.isikModu = 0;
}

void GunesOku() {
  EEPROM.get(GUNES_ADRESI, gunes);
  if (gunes.isaret != GUNES_ISARET) {
    GunesVarsayilan();  // V4.7.x'ten yukseltme: Kirsehir + dogal isik egrisi
    GunesYaz();
    Serial.println(F("Gunes/konum ayari ilklendirildi (Kirsehir, dogal isik egrisi)."));
  }
  GunesDogrula();
}

// "39,14" veya "39.14" -> x100 (yuvarlanmis). Sayi degilse false.
static bool KoordinatAyristir(String s, int16_t& x100, int sinirX100) {
  s.trim();
  s.replace(',', '.');
  if (s.length() == 0) return false;
  bool rakam = false;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c >= '0' && c <= '9') rakam = true;
    else if (!(c == '.' || ((c == '-' || c == '+') && i == 0))) return false;
  }
  if (!rakam) return false;
  float v = s.toFloat() * 100.0f;
  long r = (long)(v < 0 ? v - 0.5f : v + 0.5f);
  if (r < -sinirX100 || r > sinirX100) return false;
  x100 = (int16_t)r;
  return true;
}

// Yalnizca cihazin kendi web formundan (yonetici oturumu): ag/sifre gibi mobil API/uzak komuttan DEGISMEZ.
void GunesFormUygula() {
  bool degisti = false;
  if (server.hasArg("seraIsikModu")) {
    uint8_t y = (server.arg("seraIsikModu") == "1") ? 1 : 0;
    if (y != gunes.isikModu) { gunes.isikModu = y; degisti = true; }
  }
  bool sehirSecildi = false;
  if (server.hasArg("sehir")) {
    String sa = server.arg("sehir");
    sa.trim();
    if (sa.length() > 0 && sa[0] >= '0' && sa[0] <= '9') {
      long idx = sa.toInt();
      if (idx >= 0 && idx < (long)SEHIR_SAYISI) {
        SehirKaydi k;
        memcpy_P(&k, &SEHIRLER[idx], sizeof(k));
        if (gunes.enlemX100 != k.enlem || gunes.boylamX100 != k.boylam) degisti = true;
        gunes.enlemX100 = k.enlem;
        gunes.boylamX100 = k.boylam;
        sehirSecildi = true;
      }
    }
  }
  if (!sehirSecildi) {  // listeden sehir secilmediyse elle girilen koordinat gecerlidir
    int16_t v;
    if (server.hasArg("enlem") && KoordinatAyristir(server.arg("enlem"), v, 6600) && v != gunes.enlemX100) {
      gunes.enlemX100 = v; degisti = true;
    }
    if (server.hasArg("boylam") && KoordinatAyristir(server.arg("boylam"), v, 18000) && v != gunes.boylamX100) {
      gunes.boylamX100 = v; degisti = true;
    }
  }
  if (degisti) {
    GunesDogrula();
    GunesYaz();
  }
}

// Bugunku gun dogumu/batimi (yerel saat metni). Saat gecersizse false.
static bool GunesBugunMetni(char* dogum, char* batim, size_t n) {
  if (!saatGecerli) return false;
  GunesSonuc s;
  GunesHesapla(gunes.enlemX100 / 100.0f, gunes.boylamX100 / 100.0f, SAAT_DILIMI_SN / 60,
               GunesYilGunu(now.year(), now.month(), now.day()), now.hour() * 60 + now.minute(), s);
  if (s.kutup) { snprintf(dogum, n, "--:--"); snprintf(batim, n, "--:--"); return true; }
  snprintf(dogum, n, "%02d:%02d", s.gunDogumuDk / 60, s.gunDogumuDk % 60);
  snprintf(batim, n, "%02d:%02d", s.gunBatimiDk / 60, s.gunBatimiDk % 60);
  return true;
}

// Web ayar sayfasi satirlari (Kullanim Modu satirinin altinda)
void GunesWebSatirlari(bool yetkiliMi) {
  server.sendContent("<tr><td>Sera Aydınlatma Takviyesi</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"seraIsikModu\"><option value=\"0\"");
    if (gunes.isikModu == 0) server.sendContent(" selected");
    server.sendContent(">Doğal ışığı izle (yalnız beklenenden karanlıksa takviye)</option><option value=\"1\"");
    if (gunes.isikModu == 1) server.sendContent(" selected");
    server.sendContent(">Sabit eşik (gün doğumundan batımına, eşiğin altında hemen takviye)</option></select>");
  } else {
    server.sendContent(gunes.isikModu == 1 ? "Sabit eşik" : "Doğal ışığı izle");
  }
  server.sendContent("</td></tr>\n");

  server.sendContent("<tr><td>Sera Konumu (Şehir)</td><td>:</td><td>");
  String ad = "Elle girilen koordinat";
  for (size_t i = 0; i < SEHIR_SAYISI; i++) {
    SehirKaydi k;
    memcpy_P(&k, &SEHIRLER[i], sizeof(k));
    if (k.enlem == gunes.enlemX100 && k.boylam == gunes.boylamX100) { ad = String(k.ad); break; }
  }
  if (yetkiliMi) {
    String s = "<select name=\"sehir\"><option value=\"-1\" selected>Elle girilen koordinatı koru (şu an: ";
    s += ad;
    s += ")</option>";
    for (size_t i = 0; i < SEHIR_SAYISI; i++) {
      SehirKaydi k;
      memcpy_P(&k, &SEHIRLER[i], sizeof(k));
      s += "<option value=\"";
      s += String((unsigned)i);
      s += "\">";
      s += k.ad;
      s += "</option>";
    }
    s += "</select>";
    server.sendContent(s);
  } else {
    server.sendContent(ad);
  }
  server.sendContent("</td></tr>\n");

  server.sendContent("<tr><td>Enlem / Boylam (derece)</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<input type=\"text\" name=\"enlem\" size=\"7\" inputmode=\"decimal\" value=\"");
    server.sendContent(String(gunes.enlemX100 / 100.0f, 2));
    server.sendContent("\"> / <input type=\"text\" name=\"boylam\" size=\"7\" inputmode=\"decimal\" value=\"");
    server.sendContent(String(gunes.boylamX100 / 100.0f, 2));
    server.sendContent("\"> (şehir seçilirse bu alanların yerine geçer)");
  } else {
    server.sendContent(String(gunes.enlemX100 / 100.0f, 2) + " / " + String(gunes.boylamX100 / 100.0f, 2));
  }
  server.sendContent("</td></tr>\n");

  server.sendContent("<tr><td>Bugün Gün Doğumu / Batımı</td><td>:</td><td>");
  char dg[8], bt[8];
  if (GunesBugunMetni(dg, bt, sizeof(dg))) {
    server.sendContent(String(dg) + " / " + String(bt));
    if (ayar.seraModu) {
      server.sendContent(gunesRejimiAktif ? " (Sera: gündüz rejimi bu saatlere göre)" : "");
      if (gunesRejimiAktif) {
        server.sendContent(" · etkin aydınlatma eşiği: % ");
        server.sendContent(String(etkinLdrEsik));
      }
    } else {
      server.sendContent(" (yalnız Sera modunda kullanılır)");
    }
  } else {
    server.sendContent("Saat ayarsız: Sera modunda manuel gündüz/gece saatleri kullanılır");
  }
  server.sendContent("</td></tr>\n");
}

// ==============================================================
//              OTURUM / YETKİ DENETİMİ (TEK NOKTA)
// ==============================================================
bool yetkiliMiKontrol() {
  if (!adminBaglandi) return false;
  if (server.client().remoteIP() != adminIP) return false;
  // Hareketsizlik zaman aşımı: eskiden oturum hiç bitmiyordu
  if (adminSonIslem != 0 && (millis() - adminSonIslem) > OTURUM_SURESI) {
    adminBaglandi = false;
    oturumAnahtari[0] = '\0';  // V4.1: eski formun anahtarı geçersiz olsun
    Serial.println(F("Admin oturumu zaman asimina ugradi."));
    return false;
  }
  adminSonIslem = millis();
  return true;
}

// ==============================================================
//                          WEB SAYFASI ARAYÜZÜ (HTML)
// ==============================================================
// V4.1: Sayfanın üstündeki durum mesajları. Yalnızca bilinen parametre değerlerine karşılık
// SABİT metin basılır; URL'den gelen hiçbir metin HTML'e yazılmaz.
static void DurumMesajlariniGonder() {
  String m;
  bool hata = false;
  if (server.arg("kayit") == "tamam") m = F("Ayarlar kaydedildi.");
  else if (server.arg("giris") == "hatali") { m = F("Hatalı şifre."); hata = true; }
  else if (server.arg("giris") == "kilitli") { m = F("Çok fazla hatalı deneme. 60 saniye sonra tekrar deneyin."); hata = true; }
  else if (server.arg("giris") == "bos") { m = F("Şifre boş bırakılamaz."); hata = true; }
  else if (server.arg("oturum") == "bitti") { m = F("Oturum süresi doldu; değişiklikler KAYDEDİLMEDİ. Tekrar giriş yapın."); hata = true; }
  else if (server.arg("hata") == "komutkanal") { m = F("Diğer ayarlar kaydedildi, ancak Komut Kanalı ID kaydedilmedi: ThingSpeak veri kanalıyla (Channel ID) aynı olamaz. Cihaz komutları sıcaklık kayıtları arasında arar ve hiçbirini bulamaz. ThingSpeak'te uzaktan ayar için açtığınız ayrı Komut kanalının numarasını girin."); hata = true; }  // V4.7.1
  else if (server.arg("hata") == "anahtar") { m = F("Form geçersiz veya süresi geçmiş; değişiklikler kaydedilmedi. Sayfayı yenileyip tekrar deneyin."); hata = true; }
  else if (server.arg("uzak") == "sifirlandi") m = F("Tüm telefonların uzaktan erişimi silindi. Yeniden eşleştirmeden uzaktan ayar gönderilemez.");
  else if (server.arg("uzak") == "bitirildi") m = F("Süreli eşleşmelerin ayar gönderme yetkisi bitirildi. Süresiz telefonlar etkilenmedi.");
  else if (server.arg("uzak") == "uzatildi") m = F("Telefonun ayar gönderme süresi 1 saat uzatıldı.");
  else if (server.arg("uzak") == "silindi") m = F("Telefon silindi; o telefondan gelen uzaktan komutlar artık uygulanmaz.");
  else if (server.arg("saat") == "ayarlandi") m = F("Saat bu cihazın (telefon/bilgisayar) saatine göre ayarlandı.");
  else if (server.arg("saat") == "gecersiz") { m = F("Tarayıcıdan geçerli bir saat alınamadı."); hata = true; }

  if (m.length() > 0) {
    String s = F("<tr><td colspan=\"3\" style=\"padding:10px; line-height:1.5; ");
    s += hata ? F("background:#fdecea; color:#a02216;") : F("background:#e8f5e9; color:#1b5e20;");
    s += F("\"><strong>");
    s += m;
    s += F("</strong></td></tr>\n");
    server.sendContent(s);
  }

  if (resetOnayBekleniyor) {
    long kalan = 30 - (long)((millis() - resetTalepZamani) / 1000);
    if (kalan < 0) kalan = 0;
    String s = F("<tr><td colspan=\"3\" style=\"background:#fff3e0; color:#e65100; padding:10px; line-height:1.5;\">"
                 "<strong>Fabrika ayarlarına dönüş bekleniyor.</strong> Onaylamak için <b>");
    s += String(kalan);
    s += F(" sn</b> içinde cihazdaki Flash düğmesine kısa basın. Basmazsanız talep kendiliğinden iptal olur.</td></tr>\n");
    server.sendContent(s);
  }

  if (!saatGecerli) {
    server.sendContent(F("<tr><td colspan=\"3\" style=\"background:#fdecea; color:#a02216; padding:10px; line-height:1.5;\">"
                         "<strong>Saat ayarlı değil.</strong> RTC ve internet saati (NTP) kullanılamıyor. Gündüz/gece "
                         "döngüsü süresi korunarak tahmini saatle çalışılıyor. Giriş yapıp alttaki "
                         "<b>Saati Bu Cihazdan Ayarla</b> butonuna basın.</td></tr>\n"));
  }
}

// V4.1: Kayıtlı değer açılır listede yoksa (liste aralığı doğrulama aralığından dar olabilir)
// ayrı bir "seçili" seçenek olarak eklenir. Eskiden hiçbir seçenek seçili gelmiyor, tarayıcı
// ilkini seçiyor ve yönetici başka bir alanı kaydederken bu değer sessizce değişiyordu.
static String KayitliSecenek(int deger, bool eslesti, const String& onEk = String()) {
  if (eslesti) return String();
  return "<option value=\"" + String(deger) + "\" selected>" + onEk + String(deger) + " (kayıtlı)</option>";
}

void HandleRoot() {
  // UserHandleForm yönlendirme yanıtı gönderdiyse ikinci bir yanıt yazma.
  // Eski kod aynı bağlantıya hem 303 hem 200 gönderiyordu.
  if (UserHandleForm()) return;

  // KararVer() burada ÇAĞRILMIYOR: bir sayfa yenilemesi röle sürmemeli ve
  // saniyelerce süren TLS mail gönderimi tetiklememeli. Ana döngü zaten
  // saniyede bir çalıştırıyor.

  bool yetkiliMi = yetkiliMiKontrol();

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  server.sendContent(page_front_1);
  icerikGonder(htmlEsc(webSayfasiBasligi));
  server.sendContent(page_front_2);

  server.sendContent("<form method=\"POST\" action=\"/\">\n");
  if (yetkiliMi) {
    // V4.1: CSRF anahtarı ve "Saati Bu Cihazdan Ayarla" için tarayıcı saati alanı
    server.sendContent(String(F("<input type=\"hidden\" name=\"csrf\" value=\"")) + oturumAnahtari + F("\">\n"));
    server.sendContent(F("<input type=\"hidden\" name=\"tarayiciSaati\" id=\"tarayiciSaati\" value=\"\">\n"));
  }

  // V4.6: sütun genişlikleri colgroup ile sabit (table-layout:fixed); dar ekranda CSS alt alta dizer
  server.sendContent(F("<table><colgroup><col class=\"e\"><col class=\"a\"><col class=\"d\"></colgroup>\n"));
  server.sendContent("<tr><th colspan=\"3\"><H2>" + htmlEsc(webSayfasiBasligi) + "</H2><small>Firmware V" FIRMWARE_SURUM "</small></th></tr>\n");
  DurumMesajlariniGonder();  // V4.1
  // V4.7: Fabrika şifresi uyarısı. /api/giris mobil uygulama için CORS'a açık; şifre 1234 kalırsa
  // aynı ağda açılan herhangi bir web sayfası bu şifreyle oturum açıp otomasyon ayarlarını değiştirebilir.
  if (yetkiliMi && strcmp(ayar.adminPassword, FABRIKA_ADMIN_SIFRESI) == 0) {
    server.sendContent(F("<tr><td colspan=\"3\" style=\"background:#fdecea; color:#a02216; padding:10px; line-height:1.5;\">"
                         "<strong>Yönetici şifresi fabrika değerinde (1234).</strong> Aynı ağdaki herkes ve bu ağda açılan "
                         "herhangi bir web sayfası bu şifreyle ayarları değiştirebilir. Sayfanın altındaki "
                         "<b>Admin Şifre</b> alanından yeni bir şifre belirleyip Kaydet'e basın.</td></tr>\n"));
  }
  // V4.7.1: V4.7.1 öncesinde kaydedilmiş hatalı ayar (komut kanalı = veri kanalı) görünür olsun
  if (yetkiliMi && KomutKanaliVeriKanaliMi(uzak.komutKanali)) {
    server.sendContent(F("<tr><td colspan=\"3\" style=\"background:#fdecea; color:#a02216; padding:10px; line-height:1.5;\">"
                         "<strong>Uzaktan ayar çalışmıyor:</strong> Komut Kanalı ID, ThingSpeak veri kanalıyla aynı. Cihaz "
                         "komutları sıcaklık kayıtları arasında arıyor ve hiçbirini bulamıyor. Aşağıdaki <b>Komut Kanalı ID</b> "
                         "alanına ayrı Komut kanalının numarasını girin ya da telefonu yeniden eşleştirin.</td></tr>\n"));
  }

  // --- FUNGAL HASTALIK ERKEN UYARI BÖLÜMÜ ---
  server.sendContent("<tr><th colspan=\"3\">FUNGAL HASTALIK ERKEN UYARI</th></tr>\n");
  server.sendContent("<tr><td>Çiğ Noktası (Dew Point)</td><td>:</td><td>");
  server.sendContent(Sayi(cigNoktasi));
  server.sendContent(" °C</td></tr>\n");
  server.sendContent("<tr><td>Mantar / Yoğuşma Riski</td><td>:</td><td>");
  if (fungalRisk) {
    server.sendContent("<strong style=\"color:#d32f2f;\">RİSKLİ (Havalandırma Önerilir!)</strong>");
  } else {
    server.sendContent("<strong style=\"color:#2e7d32;\">GÜVENLİ</strong>");
  }
  server.sendContent("</td></tr>\n");

  // --- FİZYOLOJİK METRİKLER (CİHAZ-ÜSTÜ / EDGE HESAPLAMA) ---
  server.sendContent("<tr><th colspan=\"3\">FİZYOLOJİK METRİKLER (EDGE)</th></tr>\n");
  server.sendContent("<tr><td>VPD (Buhar Basıncı Açığı)</td><td>:</td><td>");
  server.sendContent(Sayi(vpd));
  server.sendContent(" kPa</td></tr>\n");
  server.sendContent("<tr><td>Terleme İndeksi</td><td>:</td><td>");
  server.sendContent(Sayi(terlemeIndeksi, 0));
  server.sendContent(" / 100</td></tr>\n");
  server.sendContent("<tr><td>Mutlak Nem</td><td>:</td><td>");
  server.sendContent(Sayi(mutlakNem));
  server.sendContent(" g/m³</td></tr>\n");
  server.sendContent("<tr><td>Spesifik Nem</td><td>:</td><td>");
  server.sendContent(Sayi(spesifikNem));
  server.sendContent(" g/kg</td></tr>\n");

  // --- TERMAL GRADYAN (T1-T2 ÇİFT SENSÖR DENETİMİ) ---
  server.sendContent("<tr><th colspan=\"3\">TERMAL GRADYAN (T1-T2)</th></tr>\n");
  server.sendContent("<tr><td>Kanopi − Gölge Farkı (ΔT)</td><td>:</td><td>");
  server.sendContent(Sayi(termalGradyan));
  server.sendContent(" °C</td></tr>\n");
  server.sendContent("<tr><td>Gradyan Durumu</td><td>:</td><td>");
  if (sensorArizaRiski) {
    server.sendContent("<strong style=\"color:#d32f2f;\">SENSÖR ARIZA RİSKİ</strong>");
  } else if (termalGradyanRiski) {
    server.sendContent("<strong style=\"color:#d32f2f;\">ANOMALİ (Sirkülasyon/Termal Yük)</strong>");
  } else {
    server.sendContent("<strong style=\"color:#2e7d32;\">NORMAL</strong>");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Gradyan Üst Eşiği (°C)</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"termalGradyanEsik\">";
    for (int i = 2; i <= 20; i++) {
      secenekler += "<option value=\"" + String(i) + "\"";
      if (i == ayar.termalGradyanEsik) secenekler += " selected";
      secenekler += ">" + String(i) + "</option>";
    }
    secenekler += "</select>";
    server.sendContent(secenekler);
  } else {
    server.sendContent(String(ayar.termalGradyanEsik));
  }
  server.sendContent("</td></tr>\n");

  // --- NEM ---
  server.sendContent("<tr><th colspan=\"3\">HAVA BAĞIL NEMİ</th></tr>\n");
  server.sendContent("<tr><td>Algılayıcı 1 (HTU21d) </td><td>:</td><td>");
  server.sendContent(htuGecerli ? Sayi(nemHTU) : String(F("--")));
  server.sendContent(" % </td></tr>\n");  // V4.1: </td><tr> HTML hatası düzeltildi
  server.sendContent("<tr><td>Algılayıcı 2 (BME280) </td><td>:</td><td>");
  server.sendContent(bmeGecerli ? Sayi(nemBME) : String(F("--")));
  server.sendContent(" % </td></tr>\n");
  if (kontrolYedekSensorde) {
    server.sendContent("<tr><td>Kontrol Değeri (tahmini kanopi)</td><td>:</td><td>");
    server.sendContent(Sayi(kontrolNem));
    server.sendContent(" %</td></tr>\n");
  }
  server.sendContent("<tr><td>Eyleyici Durumu </td><td>:</td><td>");
  if (nemlendirmeAktifmi == 0 && nemalmaAktifmi == 0) server.sendContent("Beklemede ");
  if (nemlendirmeAktifmi == 1) server.sendContent("Nemlendirme Aktif ");
  if (nemalmaAktifmi == 1) server.sendContent("Nem Giderme Aktif ");
  server.sendContent("</td></tr>\n");
  server.sendContent(F("<tr><td>Gündüz Nem Hedefi (%)</td><td>:</td><td>"));
  if (yetkiliMi) {
    server.sendContent(F("<input type=\"text\" maxlength=\"3\" name=\"nemHedefGunduz\" value=\""));
    server.sendContent(String(ayar.nemHedefGunduz));
    server.sendContent(F("\">"));
  } else {
    server.sendContent(String(ayar.nemHedefGunduz));
  }
  server.sendContent(F("</td></tr>\n"));

  server.sendContent(F("<tr><td>Gece Nem Hedefi (%)</td><td>:</td><td>"));
  if (yetkiliMi) {
    server.sendContent(F("<input type=\"text\" maxlength=\"3\" name=\"nemHedefGece\" value=\""));
    server.sendContent(String(ayar.nemHedefGece));
    server.sendContent(F("\">"));
  } else {
    server.sendContent(String(ayar.nemHedefGece));
  }
  server.sendContent(F("</td></tr>\n"));
  server.sendContent("<tr><td>Nem Histerezis  (%±)</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"nemHisterezis\">";
    bool eslesti = false;
    for (int i = 2; i <= 10; i++) {
      secenekler += "<option value=\"" + String(i) + "\"";
      if (i == ayar.nemHisterezis) {
        secenekler += " selected";
        eslesti = true;
      }
      secenekler += ">" + String(i) + "</option>";
    }
    secenekler += KayitliSecenek(ayar.nemHisterezis, eslesti);
    secenekler += "</select>";
    server.sendContent(secenekler);
  } else {
    server.sendContent(String(ayar.nemHisterezis));
  }
  server.sendContent("</td></tr>\n");

  // --- SICAKLIK ---
  server.sendContent("<tr><th colspan = \"3\">SICAKLIK</th></tr>\n");
  server.sendContent("<tr><td>Algılayıcı 1 (HTU21d)</td><td>:</td><td>");
  server.sendContent(htuGecerli ? Sayi(tempHTU) : String(F("--")));
  server.sendContent(" °C</td></tr>\n");
  server.sendContent("<tr><td>Algılayıcı 2 (BME280)</td><td>:</td><td>");
  server.sendContent(bmeGecerli ? Sayi(tempBME) : String(F("--")));
  server.sendContent(" °C</td></tr>\n");
  if (kontrolYedekSensorde) {
    // V4.1: HTU21D arızalıyken rölelerin hangi değere göre sürüldüğü görünür olsun
    server.sendContent("<tr><td>Kontrol Değeri (tahmini kanopi)</td><td>:</td><td><strong style=\"color:#e65100;\">");
    server.sendContent(Sayi(kontrolSicaklik));
    server.sendContent(" °C</strong><br><small style=\"color:#666;\">HTU21D arızalı: BME280 + son ölçülen T1-T2 farkı</small></td></tr>\n");
  }
  server.sendContent("<tr><td>Eyleyici Durumu</td><td>:</td><td>");
  if (role3Acikmi == 1) server.sendContent("Isıtma Açık ");
  else server.sendContent("Beklemede ");
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Gündüz Sıcaklık Hedefi (°C)</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"sicaklikHedefGunduz\">\n");
    bool eslesti = false;
    for (int i = 15; i <= 26; i++) {
      server.sendContent("<option value=\"");
      server.sendContent(String(i));
      server.sendContent("\"");
      if (ayar.sicaklikHedefGunduz == i) {
        server.sendContent(" selected");
        eslesti = true;
      }
      server.sendContent(">");
      server.sendContent(String(i));
      server.sendContent("</option>\n");
    }
    if (!eslesti) server.sendContent(KayitliSecenek(ayar.sicaklikHedefGunduz, eslesti));
    server.sendContent("</select>\n");
  } else {
    server.sendContent(String(ayar.sicaklikHedefGunduz));
    server.sendContent(" °C");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Gece Sıcaklık Hedefi (°C)</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"sicaklikHedefGece\">\n");
    bool eslesti = false;
    for (int i = 15; i <= 26; i++) {
      server.sendContent("<option value=\"");
      server.sendContent(String(i));
      server.sendContent("\"");
      if (ayar.sicaklikHedefGece == i) {
        server.sendContent(" selected");
        eslesti = true;
      }
      server.sendContent(">");
      server.sendContent(String(i));
      server.sendContent("</option>\n");
    }
    if (!eslesti) server.sendContent(KayitliSecenek(ayar.sicaklikHedefGece, eslesti));
    server.sendContent("</select>\n");
  } else {
    server.sendContent(String(ayar.sicaklikHedefGece));
    server.sendContent(" °C");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Sıcaklık Histerezis  (±)</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"sicaklikHisterezis\">";
    bool eslesti = false;
    for (int i = 1; i <= 3; i++) {
      secenekler += "<option value=\"" + String(i) + "\"";
      if (i == ayar.sicaklikHisterezis) {
        secenekler += " selected";
        eslesti = true;
      }
      secenekler += ">" + String(i) + "</option>";
    }
    secenekler += KayitliSecenek(ayar.sicaklikHisterezis, eslesti);
    secenekler += "</select>";
    server.sendContent(secenekler);
  } else {
    server.sendContent(String(ayar.sicaklikHisterezis));
  }
  server.sendContent("</td></tr>\n");

  // --- IŞIK ---
  server.sendContent("<tr><th colspan=\"3\">IŞIK SEVİYESİ</th></tr>\n");
  server.sendContent("<tr><td>Algılayıcı 3 (LDR)</td><td>:</td><td>");
  server.sendContent(String(isik));
  server.sendContent(" %</td></tr>\n");
  server.sendContent("<tr><td>Gündüz / Gece Modu</td><td>:</td><td>");
  if (isikAktifmi) {
    server.sendContent("Gündüz Modu");
  } else {
    server.sendContent("Gece Modu");
  }
  server.sendContent(" </td></tr>\n");
  server.sendContent("<tr><td>Kullanım Modu</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"seraModu\">\n");
    server.sendContent("<option value=\"0\"");
    if (!ayar.seraModu) server.sendContent(" selected");
    server.sendContent(">Bitki Büyütme Odası (Kapalı/Karanlık)</option>\n");
    server.sendContent("<option value=\"1\"");
    if (ayar.seraModu) server.sendContent(" selected");
    server.sendContent(">Sera (Şeffaf, LDR Kontrollü)</option>\n");
    server.sendContent("</select>\n");
  } else {
    if (ayar.seraModu) {
      server.sendContent("Sera (Şeffaf, LDR Kontrollü)");
    } else {
      server.sendContent("Bitki Büyütme Odası (Kapalı/Karanlık)");
    }
  }
  server.sendContent("</td></tr>\n");
  GunesWebSatirlari(yetkiliMi);  // V4.8.0: sera aydinlatma takviyesi + konum + bugunku gun dogumu/batimi
  server.sendContent("<tr><td>Gündüz Modu Başlama Saati</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"gunduzBaslamaSaati\">\n");
    for (int i = 0; i <= 23; i++) {
      server.sendContent("<option value=\"");
      server.sendContent(String(i));
      server.sendContent("\"");
      if (ayar.gunduzBaslamaSaati == i) {
        server.sendContent(" selected");
      }
      server.sendContent(">");
      server.sendContent(String(i));
      server.sendContent("</option>\n");
    }
    server.sendContent("</select>\n");
  } else {
    server.sendContent(String(ayar.gunduzBaslamaSaati));
    server.sendContent(":00");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Gece Modu Başlama Saati</td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<select name=\"geceBaslamaSaati\">\n");
    for (int i = 0; i <= 23; i++) {
      server.sendContent("<option value=\"");
      server.sendContent(String(i));
      server.sendContent("\"");
      if (ayar.geceBaslamaSaati == i) {
        server.sendContent(" selected");
      }
      server.sendContent(">");
      server.sendContent(String(i));
      server.sendContent("</option>\n");
    }
    server.sendContent("</select>\n");
  } else {
    server.sendContent(String(ayar.geceBaslamaSaati));
    server.sendContent(":00");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Suni Aydınlatma Alt Eşik</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"ldrEsik\">";
    bool eslesti = false;
    for (int i = 5; i <= 90; i = i + 5) {  // V4.1: üst sınır 95 -> 90
      secenekler += "<option value=\"";
      secenekler += String(i);
      secenekler += "\"";
      if (i == ayar.ldrEsik) {
        secenekler += " selected ";
        eslesti = true;
      }
      secenekler += ">% ";
      secenekler += String(i);
      secenekler += "</option>";
    }
    secenekler += KayitliSecenek(ayar.ldrEsik, eslesti, "% ");
    secenekler += "</select>";
    server.sendContent(secenekler);
  } else {
    server.sendContent("% ");
    server.sendContent(String(ayar.ldrEsik));
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Aydınlatma Histerezisi</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"ldrHisterezis\">";
    bool eslesti = false;
    for (int i = 5; i <= 30; i = i + 5) {
      secenekler += "<option value=\"";
      secenekler += String(i);
      secenekler += "\"";
      if (i == ayar.ldrHisterezis) {
        secenekler += " selected ";
        eslesti = true;
      }
      secenekler += ">% ";
      secenekler += String(i);
      secenekler += "</option>";
    }
    secenekler += KayitliSecenek(ayar.ldrHisterezis, eslesti, "% ");
    secenekler += "</select>";
    server.sendContent(secenekler);
  } else {
    server.sendContent("% ");
    server.sendContent(String(ayar.ldrHisterezis));
  }
  server.sendContent("</td></tr>\n");

  // --- BASINÇ ---
  server.sendContent("<tr><th colspan=\"3\">HAVA BASINCI</th></tr>\n");
  server.sendContent("<tr><td>Algılayıcı 2 (BME280) </td><td>:</td><td>");
  server.sendContent(basincGecerli ? Sayi(pres) : String(F("--")));
  server.sendContent(" hPa </td></tr>\n");

  // --- AĞ / İNTERNET ---
  server.sendContent("<tr><th colspan=\"3\">AĞ / İNTERNET</th></tr>\n");
  server.sendContent("<tr><td> Çalışma Modu </td><td>:</td><td>\n");
  if (ayar.apMode == 1) {
    server.sendContent("Erişim Noktası");
  } else {
    server.sendContent("İstemci Modu");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td> Bağlı Olduğu Ağın Adı </td><td>:</td><td>\n");
  if (yetkiliMi) {
    if (ayar.apMode) {
      // V4.1: Eskiden "seçili" ağ kayıtlı ağ ADINA göre değil, bağlı olunmayan AP modunda anlamsız
      // olan WiFi.BSSID() karşılaştırmasıyla belirleniyordu. Hiçbir seçenek seçili gelmiyor,
      // tarayıcı ilk ağı seçiyor; yönetici yalnızca bir hedefi değiştirip Kaydet'e basınca SSID
      // sessizce komşu ağla değişiyor ve cihaz yeniden başlayıp yanlış ağa bağlanmaya çalışıyordu.
      // Artık varsayılan "Mevcut ağı koru" (boş değer; AdminHandleForm boş SSID'yi yok sayar).
      // Gizli ağlar listelenmez: eskiden "--Gizli Ağ--" metni SSID olarak kaydediliyordu.
      server.sendContent("<select name=\"ssid\" id=\"ssid-list\">\n");
      server.sendContent("<option value=\"\" selected>-- Mevcut ağı koru: " + htmlEsc(String(ayar.ssid)) + " --</option>\n");
      int scanResult = WiFi.scanNetworks(false, true); // Senkronize ve Gizli ağlar dahil
      if (scanResult > 0) {
        for (int i = 0; i < scanResult; i++) {
          String ssidT = WiFi.SSID(i);
          if (ssidT.length() == 0) continue;  // gizli ağ: adı bilinmeden bağlanılamaz
          String satir = "<option value=\"" + htmlEsc(ssidT) + "\">" + htmlEsc(ssidT);
          if (ssidT == String(ayar.ssid)) satir += " (kayıtlı)";
          satir += " #" + String(WiFi.channel(i)) + " " + String(WiFi.RSSI(i)) + " dBm</option>\n";
          server.sendContent(satir);
          delay(0); // Watchdog'u besle
        }
      } else {
         server.sendContent("<option value=\"\" disabled>-- Ağ Bulunamadı --</option>\n");
      }
      WiFi.scanDelete(); // Belleği serbest bırak
      server.sendContent("</select>\n");
      server.sendContent(F("<br><small style=\"color:#666;\">Cihazı bir ağa bağlamak için listeden ağı seçip şifresini girin. "
                           "\"Mevcut ağı koru\" seçiliyken Kaydet yalnızca diğer ayarları saklar ve cihaz erişim noktası modunda kalır.</small>\n"));
      server.sendContent(F("<input type=\"text\" maxlength=\"32\" name=\"ssidElle\" placeholder=\"Listede yoksa (gizli ağ) adını yazın\">\n"));
    } else {
      server.sendContent("<input type=\"text\" maxlength=\"32\" name=\"ssid\" value=\"");
      icerikGonder(htmlEsc(String(ayar.ssid)));
      server.sendContent("\">");
    }
    server.sendContent("</td></tr>\n");
    // Şifre forma GERİ BASILMIYOR: type="password" yalnızca görsel maskeleme
    // yapar, "kaynağı görüntüle" ile düz metin okunurdu. Boş bırakılırsa mevcut
    // şifre korunur (AdminHandleForm bunu böyle işliyor).
    server.sendContent("<tr><td> Şifre  </td><td>:</td><td><input type=\"password\" maxlength=\"63\" name=\"passw\" placeholder=\"");
    server.sendContent(strlen(ayar.password) > 0 ? "(degistirmemek icin bos birakin)" : "(sifre girin)");
    server.sendContent("\"></td></tr>\n");
    // V4.1: şifresiz (açık) ağ seçeneği
    server.sendContent(F("<tr><td> Şifresiz Ağ </td><td>:</td><td><label><input type=\"checkbox\" name=\"acikAg\" value=\"1\"> "
                         "Ağ şifresiz (kayıtlı şifreyi sil)</label></td></tr>\n"));
  } else {
    icerikGonder(htmlEsc(String(ayar.ssid)));
    server.sendContent("</td></tr>\n");
  }

  // --- SABİT ADRES (mDNS) ---
  server.sendContent(F("<tr><td>Sabit Adres</td><td>:</td><td>"));
  if (mdnsAktif) {
    server.sendContent(F("<a href=\"http://"));
    icerikGonder(htmlEsc(String(ayar.mdnsAdi)));
    server.sendContent(F(".local/\">http://"));
    icerikGonder(htmlEsc(String(ayar.mdnsAdi)));
    server.sendContent(F(".local</a>"));
  } else {
    server.sendContent(F("<span style=\"color:#a02216;\">mDNS başlatılamadı</span>"));
  }
  server.sendContent(F("</td></tr>\n"));
  if (yetkiliMi) {
    server.sendContent(F("<tr><td>Cihaz Adı (.local)</td><td>:</td><td><input type=\"text\" maxlength=\"23\" name=\"mdnsAdi\" value=\""));
    icerikGonder(htmlEsc(String(ayar.mdnsAdi)));
    server.sendContent(F("\"><br><small style=\"color:#666;\">Sadece küçük harf, rakam ve tire. Değişiklik kaydedince geçerli olur. "
                         "14 karakterden uzun adlar LCD ekranda \".local\" eki olmadan görünür.</small></td></tr>\n"));
  }

  // --- THINGSPEAK ---
  server.sendContent("<tr><th colspan = \"3\"><a target=\"_blank\" rel=\"noopener\" href=\"https://thingspeak.mathworks.com/channels/");
  server.sendContent(String(ayar.tsChannelid));
  server.sendContent("\"> THINGSPEAK </a></th></tr>\n");
  if (yetkiliMi) {
    server.sendContent("<tr><td>Write Api Key </td><td>:</td><td><input type=\"text\" maxlength=\"16\" name=\"tsApiKeyWrite\" value=\"");
    icerikGonder(htmlEsc(String(ayar.tsApiKeyWrite)));
    server.sendContent("\"></td></tr>\n");
    server.sendContent("<tr><td> Read Api Key </td><td>:</td><td><input type=\"text\" maxlength=\"16\" name=\"tsApiKeyRead\" value=\"");
    icerikGonder(htmlEsc(String(ayar.tsApiKeyRead)));
    server.sendContent("\"></td></tr>\n");
    // V4.3: uzaktan ayar (Komut kanali)
    server.sendContent(F("<tr><td>Komut Kanalı ID</td><td>:</td><td><input type=\"text\" maxlength=\"8\" name=\"komutKanali\" value=\""));
    server.sendContent(String(uzak.komutKanali));
    server.sendContent(F("\"></td></tr>\n<tr><td>Komut Kanalı Read Key</td><td>:</td><td><input type=\"text\" maxlength=\"16\" name=\"komutOkumaAnahtari\" value=\""));
    // V4.3 DUZELTME: alan bos olabilir; sendContent("") chunked yanitta 0 uzunluklu parca = yanit SONU
    // demektir ve sayfa burada kesilir (Kaydet dugmesi hic gelmezdi). Bu yuzden degerle sonraki
    // metin tek String'de birlestirilir, hicbir sendContent bos String almaz.
    String okumaSatiri = htmlEsc(String(uzak.komutOkumaAnahtari));
    okumaSatiri += F("\"></td></tr>\n<tr><td>Uzaktan Erişim</td><td>:</td><td>");
    server.sendContent(okumaSatiri);
    // V4.4: Silme dugmeleri type="button": Enter tusu formdaki ILK gonder dugmesini tetikledigi icin
    // (V4.3'te bu "Sifirla" idi) silme yalnizca onayli JavaScript ile gizli alan doldurularak yapilir.
    String u = F("<input type=\"hidden\" name=\"uzakSil\" value=\"\"><input type=\"hidden\" name=\"uzakSifirla\" value=\"\"><input type=\"hidden\" name=\"uzakUzat\" value=\"\"><input type=\"hidden\" name=\"uzakBitir\" value=\"\">");
    bool sureliAktifVar = false;
    uint8_t sayi = UzakTelefonSayisi();
    u += String(sayi) + "/" + String(UZAK_TELEFON_MAKS) + F(" telefon eşleşmiş");
    if (sayi == 0) u += F("<br><small>Mobil uygulamadan yerel Wi-Fi ile eşleştirin.</small>");
    for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
      if (!uzak.tel[i].dolu) continue;
      u += F("<div style=\"margin-top:6px;\">📱 <b>");
      u += htmlEsc(String(uzak.tel[i].ad));
      u += F("</b> <small>(yuva ");
      u += String(i + 1);
      // V4.7: Kurulum Kimligi, lisans kaydindaki (verilen_kodlar.csv) kimlikle eslestirilebilir
      if (uzak.tel[i].sahip[0] != '\0') {
        u += F(", kimlik ");
        for (uint8_t k = 0; k < UZAK_SAHIP_UZUNLUK; k++) {
          if (k > 0 && k % 4 == 0) u += '-';
          u += uzak.tel[i].sahip[k];
        }
      }
      u += F(", son komut #");
      u += String(uzak.tel[i].sonSira);
      u += F(")</small> ");
      // V4.5: eslesme suresi
      if (uzak.tel[i].bitisUtc == 0) {
        u += F("<small>♾️ süresiz</small> ");
      } else if (UzakSuresiDoldu(uzak.tel[i])) {
        u += F("<small style=\"color:#a02216;\">⛔ süresi doldu</small> ");
      } else {
        sureliAktifVar = true;
        u += F("<small style=\"color:#1b5e20;\">⏳ bitiş: ");
        u += UzakBitisMetni(uzak.tel[i].bitisUtc);
        u += F("</small> ");
      }
      if (uzak.tel[i].bitisUtc != 0) {
        u += F("<button type=\"button\" onclick=\"this.form.uzakUzat.value='");
        u += String(i + 1);
        u += F("';this.form.submit();\">+1 saat</button> ");
      }
      u += F("<button type=\"button\" onclick=\"if(confirm('Bu telefonun uzaktan komutları geçersiz olacak. Silinsin mi?')){this.form.uzakSil.value='");
      u += String(i + 1);
      u += F("';this.form.submit();}\">Sil</button></div>");
    }
    if (sureliAktifVar) {
      u += F("<div style=\"margin-top:8px;\"><button type=\"button\" onclick=\"if(confirm('Süreli eşleşmelerin (ör. öğrenci telefonları) ayar gönderme yetkisi ŞİMDİ bitecek. Süresiz telefonlar etkilenmez. Devam edilsin mi?')){this.form.uzakBitir.value='1';this.form.submit();}\">⏹ Süreli Eşleşmeleri Şimdi Bitir</button></div>");
    }
    if (sayi > 1) {
      u += F("<div style=\"margin-top:8px;\"><button type=\"button\" onclick=\"if(confirm('TÜM telefonların uzaktan komutları geçersiz olacak. Devam edilsin mi?')){this.form.uzakSifirla.value='1';this.form.submit();}\">Tümünü Sil</button></div>");
    }
    u += F("</td></tr>\n");
    server.sendContent(u);
  }
  server.sendContent("<tr><td> Channel ID </td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<input type=\"text\" maxlength=\"7\" name=\"tsChannelid\" value=\"");
    server.sendContent(String(ayar.tsChannelid));
    server.sendContent("\">");
  } else {
    server.sendContent("<a target=\"_blank\" rel=\"noopener\" href=\"https://thingspeak.com/channels/");
    server.sendContent(String(ayar.tsChannelid));
    server.sendContent("\">");
    server.sendContent(String(ayar.tsChannelid));
    server.sendContent("</a>");
  }
  server.sendContent("</td></tr>\n");
  server.sendContent("<tr><td>Veri Gönderme Sıklığı (Dakika)</td><td>:</td><td>");
  if (yetkiliMi) {
    String secenekler = "<select name=\"tsVeriGondermeSikligi\">";
    // V4.7.6: 0 = hızlı (gösterim) modu: veri 20 sn, komut kanalı 15 sn. Listenin SONUNDA durur ki
    // varsayılan/ilk seçenek olağan 1 dk kalsın.
    int sureler[] = { 1, 5, 10, 15, 0 };
    int elemanSayisi = sizeof(sureler) / sizeof(sureler[0]);
    bool eslesti = false;
    for (int i = 0; i < elemanSayisi; i++) {
      secenekler += "<option value=\"" + String(sureler[i]) + "\"";
      if (sureler[i] == ayar.tsVeriGondermeSikligi) {
        secenekler += " selected";
        eslesti = true;
      }
      if (sureler[i] == 0) secenekler += F(">20 sn (hızlı gösterim modu)</option>");
      else secenekler += ">" + String(sureler[i]) + "</option>";
    }
    secenekler += KayitliSecenek(ayar.tsVeriGondermeSikligi, eslesti);
    secenekler += "</select>";
    if (HizliModAktifMi()) {
      secenekler += F("<br><small style=\"color:#e65100;\">Hızlı mod AÇIK: veri 20 sn'de, komut kanalı 15 sn'de bir işlenir. "
                      "Gösterim bitince 1 dakikaya alın (ThingSpeak mesaj kotası ve veri trafiği).</small>");
      if (BulutSorunluMu()) {
        secenekler += F("<br><small style=\"color:#a02216;\">Bulut erişimi sorunlu: geçici olarak olağan aralıklar (1 dk / 2 dk) kullanılıyor.</small>");
      }
    }
    server.sendContent(secenekler);
  } else if (HizliModAktifMi()) {
    server.sendContent(F("20 sn (hızlı gösterim modu)"));
  } else {
    server.sendContent(String(ayar.tsVeriGondermeSikligi));
  }
  server.sendContent("</td></tr>\n");

  // --- YÖNETİM ---

  // --- E-POSTA VE RAPOR AYARLARI (HTTP CHUNK OPTİMİZASYONLU) ---
  server.sendContent(F("<tr><th colspan=\"3\">E-POSTA UYARI SİSTEMİ</th></tr>\n"));

  // Bildirim durumu herkese görünür (sır içermez), eksik yapılandırma uyarısı belirgin
  server.sendContent(F("<tr><td>Bildirim Durumu</td><td>:</td><td>"));
  if (mailAyarlariTamMi()) {
    server.sendContent(F("<strong style=\"color:#2e7d32;\">AKTİF</strong>"));
  } else {
    server.sendContent(F("<strong style=\"color:#d32f2f;\">YAPILANDIRILMADI</strong>"));
  }
  server.sendContent(F("</td></tr>\n"));

  if (!mailAyarlariTamMi()) {
    server.sendContent(F("<tr><td colspan=\"3\" style=\"background:#fdecea; color:#a02216; padding:10px; line-height:1.5;\">"
                         "<strong>E-posta bildirimleri kapalı.</strong> Fungal risk, termal gradyan ve günlük rapor "
                         "e-postalarının hiçbiri gönderilmiyor. Aşağıdaki üç alanı da doldurun: gönderici e-posta, "
                         "Google uygulama şifresi (16 hane) ve alıcı e-posta."
                         "</td></tr>\n"));
  }

  if (yetkiliMi) {
    // Boş metin çökmesini engellemek için HTML etiketleri ve değişkenleri tek bir String'de birleştirip yolluyoruz
    String mailHTML = F("<tr><td>Gönderici E-Posta</td><td>:</td><td><input type=\"text\" maxlength=\"49\" name=\"gondericiMail\" value=\"");
    mailHTML += htmlEsc(String(ayar.gondericiMail));
    mailHTML += F("\"></td></tr>\n");

    // Google uygulama şifresi forma GERİ BASILMIYOR (sayfa kaynağından okunurdu)
    mailHTML += F("<tr><td>Google Uygulama Şifresi</td><td>:</td><td><input type=\"password\" maxlength=\"16\" name=\"uygulamaSifresi\" placeholder=\"");
    mailHTML += (strlen(ayar.uygulamaSifresi) > 0) ? F("(degistirmemek icin bos birakin)") : F("(16 haneli sifre)");
    mailHTML += F("\"></td></tr>\n");

    mailHTML += F("<tr><td>Alıcı (Uyarı Gidecek) E-Posta</td><td>:</td><td><input type=\"text\" maxlength=\"49\" name=\"aliciMail\" value=\"");
    mailHTML += htmlEsc(String(ayar.aliciMail));
    mailHTML += F("\"></td></tr>\n");

    server.sendContent(mailHTML);

    server.sendContent(F("<tr><td>Günlük Rapor Saati (Saat:Dakika)</td><td>:</td><td>"));

    // Saat seçici
    String saatSecici = F("<select name=\"raporSaati\" style=\"width:45%; display:inline-block;\">");
    for (int i = 0; i <= 23; i++) {
      saatSecici += F("<option value=\"");
      saatSecici += String(i);
      saatSecici += F("\"");
      if (i == ayar.raporSaati) saatSecici += F(" selected");
      saatSecici += F(">");
      saatSecici += String(i);
      saatSecici += F("</option>");
    }
    saatSecici += F("</select> : ");
    server.sendContent(saatSecici);

    // Dakika seçici
    String dakikaSecici = F("<select name=\"raporDakikasi\" style=\"width:45%; display:inline-block;\">");
    for (int i = 0; i <= 59; i++) {
      dakikaSecici += F("<option value=\"");
      dakikaSecici += String(i);
      dakikaSecici += F("\"");
      if (i == ayar.raporDakikasi) dakikaSecici += F(" selected");
      dakikaSecici += F(">");
      if (i < 10) dakikaSecici += F("0");
      dakikaSecici += String(i);
      dakikaSecici += F("</option>");
    }
    dakikaSecici += F("</select></td></tr>\n");
    server.sendContent(dakikaSecici);
  } else {
    server.sendContent(F("<tr><td colspan=\"3\" style=\"text-align:center; color:#666;\">Ayarları görmek için giriş yapın.</td></tr>\n"));
  }

  server.sendContent("<tr><th colspan=\"3\">YÖNETİM</th></tr>\n");
  if (yetkiliMi) {
    server.sendContent("<tr><td>Mevcut Ayarları İndir</td><td>:</td><td><a href=\"/backup_json\" style=\"background-color:#1976d2; color:white; padding:8px 12px; text-decoration:none; border-radius:6px; display:inline-block; font-weight:bold; width: 100%; box-sizing: border-box; text-align: center;\">Yedek Dosyası İndir (.json)</a></td></tr>\n");
    server.sendContent("<tr><td>Yedekten Ayar Yükle</td><td>:</td><td><input type=\"file\" id=\"ayarDosyasi\" accept=\".json\" style=\"border:none; padding:5px 0;\"><br><button type=\"button\" onclick=\"ayarlariYukle()\" style=\"background-color:#f57c00; color:white; padding:8px; border:none; border-radius:6px; cursor:pointer; font-weight:bold; width:100%; margin-top:5px;\">Dosyayı Forma Doldur</button></td></tr>\n");
  }
  server.sendContent("<tr><td>Saat</td><td>:</td><td>");
  if (now.hour() < 10) server.sendContent("0");
  server.sendContent(String(now.hour()));
  server.sendContent(":");
  if (now.minute() < 10) server.sendContent("0");
  server.sendContent(String(now.minute()));
  // V4.1: saat kaynağı ve tarayıcıdan ayarlama (NTP'nin engellendiği / internetsiz ortam için)
  if (!saatGecerli) {
    server.sendContent(F(" <strong style=\"color:#d32f2f;\">(AYARSIZ - tahmini)</strong>"));
  } else if (!rtcVar) {
    server.sendContent(F(" <small style=\"color:#666;\">(RTC yok - yazılım saati)</small>"));
  }
  server.sendContent(" </td></tr>\n");
  server.sendContent("<tr><td> Admin Şifre  </td><td>:</td><td>");
  if (yetkiliMi) {
    server.sendContent("<input type=\"password\" maxlength=\"16\" name=\"adminPassword\" placeholder=\"Yeni şifre (isteğe bağlı)\">\n");
    server.sendContent("</td></tr>\n");
    server.sendContent("<tr><td></td><td></td><td><input type=\"submit\" name=\"kaydet\" value=\"Kaydet\"> <input type=\"submit\" name=\"cikis\" value=\"Çık\"></td></tr>\n");
  } else {
    server.sendContent("<input type=\"password\" maxlength=\"16\" name=\"adminPassword\">\n");
    server.sendContent("<input type=\"submit\" name=\"giris\" value=\"GİRİŞ\"></td></tr>\n");
  }

  if (yetkiliMi) {
    // V4.1: Saat ayar butonu Kaydet'ten SONRA gelir: metin kutusunda Enter'a basıldığında tarayıcı
    // formu sıradaki ilk gönder butonuyla yollar; o buton Kaydet olmalı.
    server.sendContent(F("<tr><td> Saati Ayarla </td><td>:</td><td><input type=\"submit\" name=\"saatAyarla\" value=\"Saati Bu Cihazdan Ayarla\" "
                         "style=\"background-color:#1976d2;\" "
                         "onclick=\"document.getElementById('tarayiciSaati').value=Math.floor(Date.now()/1000)-new Date().getTimezoneOffset()*60;\">"
                         "<br><small style=\"color:#666;\">Bu telefon/bilgisayarın saati cihaza ve RTC'ye yazılır. Formdaki kaydedilmemiş değişiklikler kaydedilmez.</small></td></tr>\n"));
    server.sendContent("<tr><td> Fabrika Ayarlarına Dön  </td><td>:</td><td><input type=\"submit\" name=\"fabrikaSifirla\" value=\"Sıfırla\" onclick=\"return confirm('30 sn içerisinde cihaz üzerindeki Wifi Mod Değiştirme (Flash) düğmesine de basılması halinde fabrika ayarlarına dönülecek ve cihaz yeniden başlatılacak! Onaylıyor musunuz?');\"></td></tr>\n");
  }

  server.sendContent("</table></form> ");
  server.sendContent(page_script);
  server.sendContent(page_end);

  // AP modu geri sayımı yalnızca YETKİLİ oturum varken tazelenir. Eskiden her
  // ziyaretçinin sayfa yüklemesi sayacı sıfırlıyordu ve cihaz AP modunda kalıyordu.
  if (ayar.apMode == true && yetkiliMi) WapAdminBaglanmaZamani = millis();
}

// ==============================================================
// WEB SAYFASI FORM VERİLERİNİ İŞLEME VE OTURUM KONTROLÜ
// ==============================================================
// Dönüş: true = yanıt zaten gönderildi, HandleRoot hemen çıkmalı
// V4.1: POST yolları her zaman yönlendirme (303) ile biter (Post/Redirect/Get). Eskiden kaydet,
// sıfırla ve yanlış şifre sonrası POST'a 200 ile sayfa basılıyordu; F5 formu yeniden gönderiyor,
// "Sıfırla" butonundaki onay penceresini atlayarak 30 sn'lik sıfırlama beklemesini yeniden kuruyordu.
// Sonuç, sayfada sabit metinli bir durum mesajıyla gösterilir (URL parametresi HTML'e basılmaz).
static void Yonlendir(const String& konum) {
  server.sendHeader("Location", konum);
  server.send(303);
}

// Kayıt sonrası cihaz yeniden başlayacaksa 303 sonrası GET'e cevap verilemez; bilgi sayfası gönderilir
static void YenidenBaslatmaSayfasiGonder() {
  String ad = htmlEsc(String(ayar.mdnsAdi));
  String s = F("<!DOCTYPE html><html lang=\"tr\"><head><meta charset=\"utf-8\">"
               "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
               "<meta http-equiv=\"refresh\" content=\"30;url=http://");
  s += ad;
  s += F(".local/\"><title>Yeniden başlatılıyor</title></head>"
         "<body style=\"font-family:'Segoe UI',Roboto,Arial,sans-serif; background:#f1f8e9; padding:20px;\">"
         "<div style=\"max-width:550px; margin:auto; background:#fff; border-radius:12px; padding:25px;\">"
         "<h2 style=\"color:#2e7d32;\">Ayarlar kaydedildi</h2>"
         "<p>Cihaz yeni ağ ayarlarıyla yeniden başlatılıyor.</p><p>Birkaç saniye sonra telefonunuzu veya bilgisayarınızı <b>");
  s += htmlEsc(String(ayar.ssid));
  s += F("</b> ağına bağlayın ve <a href=\"http://");
  s += ad;
  s += F(".local/\">http://");
  s += ad;
  s += F(".local</a> adresini ya da LCD ekranda görünen IP adresini açın.</p>"
         "<p style=\"color:#666;\">Cihaz ağa bağlanamazsa yaklaşık 10 saniye sonra yeniden <b>Temp-AP</b> erişim noktasını açar.</p>"
         "</div></body></html>");
  server.send(200, "text/html", s);
}

// V4.1: Yetkili kullanıcının tarayıcısından gelen yerel saati uygula (internetsiz ortam için)
// V4.2: deger parametre olarak alinir; web formu ("tarayiciSaati") ve mobil uygulama (/api/saat) ortak
static bool SaatiTarayicidanAyarla(const String& deger) {
  unsigned long epoch = strtoul(deger.c_str(), nullptr, 10);
  if (epoch < EPOCH_ALT_SINIR || epoch >= EPOCH_UST_SINIR) return false;
  DateTime t(epoch);
  if (rtcVar) {
    rtc.adjust(t);
    rtcGucKaybi = false;
  }
  YazilimSaatiniKur(t);
  now = t;
  Serial.println(F("Saat web arayuzunden (tarayici saati) ayarlandi."));
  return true;
}

bool UserHandleForm() {
  if (server.method() != HTTP_POST) return false;
  IPAddress currentIP = server.client().remoteIP();

  // Çıkış POST ile yapılır (eskiden GET ile yapılabiliyordu: <img src="/?cikis=1">
  // ile yönetici oturumdan düşürülebiliyordu).
  if (server.hasArg("cikis")) {
    if (adminBaglandi && currentIP == adminIP && CsrfGecerliMi()) {
      adminBaglandi = false;
      adminSonIslem = 0;
      oturumAnahtari[0] = '\0';
      Serial.println(F("Admin cikis yapti."));
    }
    Yonlendir("/");
    return true;
  }

  if (yetkiliMiKontrol()) {
    // V4.1: CSRF denetimi. Anahtar yalnızca cihazın kendi sayfasındaki formda bulunur.
    if (!CsrfGecerliMi()) {
      Serial.println(F("UYARI: Gecersiz form anahtari (CSRF?) - istek reddedildi."));
      Yonlendir("/?hata=anahtar");
      return true;
    }
    // V4.4: gizli alanlar her gonderimde bulunur; yalnizca dolu deger islem yapar
    if (server.arg("uzakBitir") == "1") {  // V4.5
      uint32_t s = UzakSimdiUtc();
      for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
        if (uzak.tel[i].dolu && uzak.tel[i].bitisUtc != 0 && !UzakSuresiDoldu(uzak.tel[i])) uzak.tel[i].bitisUtc = s > 0 ? s : 1;
      }
      UzakYaz();
      Serial.println(F("Sureli eslesmeler yonetici tarafindan bitirildi."));
      Yonlendir("/?uzak=bitirildi");
      return true;
    }
    {
      long uzatNo = server.arg("uzakUzat").toInt();  // V4.5: +1 saat (bitmisse simdiden itibaren)
      if (uzatNo >= 1 && uzatNo <= UZAK_TELEFON_MAKS && uzak.tel[uzatNo - 1].dolu && uzak.tel[uzatNo - 1].bitisUtc != 0) {
        uint32_t s = UzakSimdiUtc();
        if (s == 0) { Yonlendir("/?saat=gecersiz"); return true; }
        UzakTelefon& t = uzak.tel[uzatNo - 1];
        t.bitisUtc = (t.bitisUtc > s ? t.bitisUtc : s) + 3600UL;
        UzakYaz();
        Yonlendir("/?uzak=uzatildi");
        return true;
      }
    }
    if (server.arg("uzakSifirla") == "1") {
      UzakErisimiSifirla();
      Yonlendir("/?uzak=sifirlandi");
      return true;
    }
    {
      long silNo = server.arg("uzakSil").toInt();
      if (silNo >= 1 && silNo <= UZAK_TELEFON_MAKS) {
        UzakTelefonSil((uint8_t)(silNo - 1));
        Yonlendir("/?uzak=silindi");
        return true;
      }
    }
    if (server.hasArg("saatAyarla")) {
      Yonlendir(SaatiTarayicidanAyarla(server.arg("tarayiciSaati")) ? "/?saat=ayarlandi" : "/?saat=gecersiz");
      return true;
    }
    if (server.hasArg("kaydet") || server.hasArg("fabrikaSifirla")) {
      bool sifirlama = server.hasArg("fabrikaSifirla");
      komutKanaliReddedildi = false;
      AdminHandleForm();
      if (cihazYenidenBaslat) {
        YenidenBaslatmaSayfasiGonder();
        return true;
      }
      if (komutKanaliReddedildi) {  // V4.7.1: diger ayarlar kaydedildi, komut kanali kaydedilmedi
        komutKanaliReddedildi = false;
        Yonlendir("/?hata=komutkanal");
        return true;
      }
      Yonlendir(sifirlama ? "/" : "/?kayit=tamam");
      return true;
    }
    Yonlendir("/");
    return true;
  }

  // Yetkisiz POST: oturum süresi dolmuşken Kaydet'e basıldıysa kullanıcıyı açıkça uyar
  if (server.hasArg("kaydet") || server.hasArg("fabrikaSifirla") || server.hasArg("saatAyarla")) {
    Yonlendir("/?oturum=bitti");
    return true;
  }

  if (server.hasArg("adminPassword")) {
    switch (GirisDene(server.arg("adminPassword"), currentIP)) {
      case GIRIS_TAMAM:   Yonlendir("/"); break;
      case GIRIS_KILITLI: Yonlendir("/?giris=kilitli"); break;
      case GIRIS_BOS:     Yonlendir("/?giris=bos"); break;
      default:            Yonlendir("/?giris=hatali"); break;
    }
    return true;
  }

  Yonlendir("/");
  return true;
}

// V4.2: Sifre denetimi web formu ve mobil uygulama (/api/giris) icin tek noktada. Kaba kuvvet
// kilidi ve "yanlis sifre aktif yoneticiyi dusurmez" kurali V4.1'deki gibi korunur.
static uint8_t GirisDene(String girilenSifre, IPAddress istemciIP) {
  if (girisKilitZamani != 0) {
    if ((millis() - girisKilitZamani) < GIRIS_KILIT_SURESI) {
      Serial.println(F("Giris kilitli, deneme reddedildi."));
      return GIRIS_KILITLI;
    }
    girisKilitZamani = 0;
    hataliDeneme = 0;
  }

  girilenSifre.trim();
  String kayitliSifre = String(ayar.adminPassword);
  kayitliSifre.trim();

  // Boş kayıtlı şifre ile parametresiz POST'un yetki vermesini engelle
  if (kayitliSifre.length() == 0 || girilenSifre.length() == 0) {
    Serial.println(F("Bos sifre kabul edilmez."));
    return GIRIS_BOS;
  }

  if (girilenSifre == kayitliSifre) {
    adminBaglandi = true;
    adminIP = istemciIP;
    adminSonIslem = millis();
    hataliDeneme = 0;
    WapAdminBaglanmaZamani = millis();
    OturumAnahtariUret();  // V4.1
    Serial.println(F("Yetki Onaylandi. IP Kaydedildi."));
    return GIRIS_TAMAM;
  }

  Serial.println(F("Yanlis Sifre Girildi!"));
  // adminBaglandi BURADA SIFIRLANMAZ: aksi hâlde ağdaki herhangi biri
  // yanlış şifre göndererek aktif yöneticiyi oturumdan atabilirdi.
  if (++hataliDeneme >= 5) {
    girisKilitZamani = millis();
    hataliDeneme = 0;
    Serial.println(F("5 hatali deneme: giris 60 saniye kilitlendi."));
    return GIRIS_KILITLI;
  }
  return GIRIS_HATALI;
}

// V4.2: Sayisal (otomasyon) alanlari AdminHandleForm ve /api/ayar icin ortak. Ag, sifre, API
// anahtari ve e-posta alanlari BURADA YOK; mobil uygulama yalnizca bu alanlari degistirebilir.
// V4.3: Deger kaynagi parametre: web formu/yerel API (SunucuArgKaynagi) veya imzasi dogrulanmis
// uzaktan komut (UzakKomutKaynagi). Sinirlar her iki yol icin AYNIDIR.
static bool SunucuArgKaynagi(const char* ad, long& deger) {
  if (!server.hasArg(ad)) return false;
  deger = server.arg(ad).toInt();
  return true;
}

static void SayisalAyarlariUygula(bool (*kaynak)(const char* ad, long& deger)) {
  long d;
  // --- SAYISAL ALANLAR: hepsi kaynakta varsa ve aralık denetimli ---
  if (kaynak("raporSaati", d))
    ayar.raporSaati = sinirla(d, 0, 23, ayar.raporSaati);
  if (kaynak("raporDakikasi", d))
    ayar.raporDakikasi = sinirla(d, 0, 59, ayar.raporDakikasi);
  if (kaynak("termalGradyanEsik", d))
    ayar.termalGradyanEsik = sinirla(d, 2, 20, ayar.termalGradyanEsik);
  if (kaynak("nemHedefGunduz", d))
    ayar.nemHedefGunduz = sinirla(d, 20, 95, ayar.nemHedefGunduz);
  if (kaynak("nemHedefGece", d))
    ayar.nemHedefGece = sinirla(d, 20, 95, ayar.nemHedefGece);
  if (kaynak("nemHisterezis", d))
    ayar.nemHisterezis = sinirla(d, 2, 20, ayar.nemHisterezis);
  if (kaynak("sicaklikHisterezis", d))
    ayar.sicaklikHisterezis = sinirla(d, 1, 10, ayar.sicaklikHisterezis);
  if (kaynak("sicaklikHedefGunduz", d))
    ayar.sicaklikHedefGunduz = sinirla(d, 10, 40, ayar.sicaklikHedefGunduz);
  if (kaynak("sicaklikHedefGece", d))
    ayar.sicaklikHedefGece = sinirla(d, 10, 40, ayar.sicaklikHedefGece);
  if (kaynak("gunduzBaslamaSaati", d))
    ayar.gunduzBaslamaSaati = sinirla(d, 0, 23, ayar.gunduzBaslamaSaati);
  if (kaynak("geceBaslamaSaati", d))
    ayar.geceBaslamaSaati = sinirla(d, 0, 23, ayar.geceBaslamaSaati);
  if (kaynak("ldrEsik", d))
    ayar.ldrEsik = sinirla(d, 5, 90, ayar.ldrEsik);  // V4.1: üst sınır 90
  if (kaynak("ldrHisterezis", d))
    ayar.ldrHisterezis = sinirla(d, 5, 30, ayar.ldrHisterezis);
  if (kaynak("seraModu", d))
    ayar.seraModu = (d == 1);
  if (kaynak("tsVeriGondermeSikligi", d))
    ayar.tsVeriGondermeSikligi = sinirla(d, 1, 60, ayar.tsVeriGondermeSikligi);
}

// ==============================================================
// ADMIN PANELİNDEN GELEN YENİ AYARLARI KAYDETME
// ==============================================================
void AdminHandleForm() {
  if (server.hasArg("fabrikaSifirla")) {
    resetOnayBekleniyor = true;
    resetTalepZamani = millis();
    Serial.println(F("Web'den sifirlama talebi geldi. 30 saniye icinde fiziksel butona basiniz!"));
    return;
  }

  // --- ZEKİ YENİDEN BAŞLATMA KONTROLÜ İÇİN ESKİ AYARLARI SAKLA ---
  String eskiSsid = String(ayar.ssid);
  String eskiPassw = String(ayar.password);
  bool eskiApMode = ayar.apMode;

  // --- METİN ALANLARI ---
  // TEMEL KURAL: Bir alan POST'ta YOKSA mevcut değer korunur. Eskiden
  // server.arg() boş String döndürdüğü için eksik alanlar sessizce SİLİNİYORDU.
  bool agDegisti = false;

  if (server.hasArg("ssid")) {
    String yeniSsid = server.arg("ssid");
    yeniSsid.trim();
    if (yeniSsid.length() > 0) {
      yeniSsid.toCharArray(ayar.ssid, sizeof(ayar.ssid));
      agDegisti = true;
    }
  }

  // V4.1: AP modunda listede görünmeyen (gizli) ağın adı elle girilebilir; doluysa listedeki seçimin önüne geçer
  if (server.hasArg("ssidElle")) {
    String elleSsid = server.arg("ssidElle");
    elleSsid.trim();
    if (elleSsid.length() > 0) {
      elleSsid.toCharArray(ayar.ssid, sizeof(ayar.ssid));
      agDegisti = true;
    }
  }

  // Şifre alanı boş bırakılırsa mevcut şifre korunur (forma geri basılmıyor)
  if (server.hasArg("passw")) {
    String yeniPassw = server.arg("passw");
    if (yeniPassw.length() > 0) {
      yeniPassw.toCharArray(ayar.password, sizeof(ayar.password));
      agDegisti = true;
    }
  }

  // V4.1: Şifresiz ağ. Boş şifre alanı mevcut şifreyi koruduğu için eskiden açık ağa bağlanmak
  // imkânsızdı: WiFi.begin eski şifreyle WPA eşiği kurduğundan SDK açık ağı eşleştirmiyordu.
  if (server.arg("acikAg") == "1") {
    ayar.password[0] = '\0';
    agDegisti = true;
  }

  String yeniAdminSifre = server.arg("adminPassword");
  yeniAdminSifre.trim();
  if (yeniAdminSifre.length() > 0) {
    if (yeniAdminSifre.length() > sizeof(ayar.adminPassword) - 1) {
      Serial.println(F("UYARI: Admin sifresi cok uzun, kirpildi."));
    }
    yeniAdminSifre.toCharArray(ayar.adminPassword, sizeof(ayar.adminPassword));
  }

  if (server.hasArg("tsApiKeyWrite")) {
    String yazmaAnahtari = server.arg("tsApiKeyWrite");
    yazmaAnahtari.trim();
    yazmaAnahtari.toCharArray(ayar.tsApiKeyWrite, sizeof(ayar.tsApiKeyWrite));
  }

  if (server.hasArg("tsApiKeyRead")) {
    String okumaAnahtari = server.arg("tsApiKeyRead");
    okumaAnahtari.trim();
    okumaAnahtari.toCharArray(ayar.tsApiKeyRead, sizeof(ayar.tsApiKeyRead));
  }

  // V4.3: Komut kanali (uzaktan ayar). Gizli anahtar burada DEGISMEZ (yalnizca eslestirme/sifirlama).
  uint32_t eskiKomutKanali = uzak.komutKanali;  // V4.7.1: veri kanaliyla cakisirsa geri alinir (asagida)
  if (server.hasArg("komutKanali") || server.hasArg("komutOkumaAnahtari")) {
    if (server.hasArg("komutKanali")) {
      long k = server.arg("komutKanali").toInt();
      uzak.komutKanali = k > 0 ? (uint32_t)k : 0;
    }
    if (server.hasArg("komutOkumaAnahtari")) {
      String a = server.arg("komutOkumaAnahtari");
      a.trim();
      a.toCharArray(uzak.komutOkumaAnahtari, sizeof(uzak.komutOkumaAnahtari));
    }
    UzakYaz();
  }

  if (server.hasArg("tsChannelid")) {
    long kanal = server.arg("tsChannelid").toInt();
    if (kanal >= 0) ayar.tsChannelid = (uint32_t)kanal;
  }

  // V4.7.1: Komut kanali veri kanaliyla ayni olamaz (yeni veri kanali numarasiyla denetlenir). Eskiden
  // kaydediliyordu; cihaz komutlari sicaklik kayitlari arasinda ariyor ve uzaktan ayar sessizce calismiyordu.
  // Onceki deger gecerliyse ona donulur, o da ayni hataliysa komut kanali kapatilir (0).
  if (KomutKanaliVeriKanaliMi(uzak.komutKanali)) {
    komutKanaliReddedildi = true;
    uzak.komutKanali = KomutKanaliVeriKanaliMi(eskiKomutKanali) ? 0 : eskiKomutKanali;
    UzakYaz();
    Serial.println(F("UYARI: Komut kanali veri kanaliyla ayni olamaz - komut kanali kaydedilmedi."));
  }

  // Cihaz adı (mDNS). Değişirse yayını yeniden başlatmak gerekir.
  String eskiMdns = String(ayar.mdnsAdi);
  if (server.hasArg("mdnsAdi")) {
    String yeniMdns = server.arg("mdnsAdi");
    yeniMdns.trim();
    if (yeniMdns.length() > 0) {
      yeniMdns.toCharArray(ayar.mdnsAdi, sizeof(ayar.mdnsAdi));
    }
  }

  // --- E-POSTA AYARLARI ---
  if (server.hasArg("gondericiMail")) {
    server.arg("gondericiMail").toCharArray(ayar.gondericiMail, sizeof(ayar.gondericiMail));
  }
  // Uygulama şifresi boş bırakılırsa mevcut şifre korunur
  if (server.hasArg("uygulamaSifresi")) {
    String us = server.arg("uygulamaSifresi");
    us.trim();
    if (us.length() > 0) us.toCharArray(ayar.uygulamaSifresi, sizeof(ayar.uygulamaSifresi));
  }
  if (server.hasArg("aliciMail")) {
    server.arg("aliciMail").toCharArray(ayar.aliciMail, sizeof(ayar.aliciMail));
  }

  SayisalAyarlariUygula(SunucuArgKaynagi);
  GunesFormUygula();  // V4.8.0: sera ISIK modu + enlem/boylam (yalnizca yerel web formu)

  // V4.7.6: Hızlı (gösterim) modu yalnızca BURADAN, yani cihazın kendi web formundan ve tam "0" değeriyle
  // açılır. SayisalAyarlariUygula 0'ı kabul etmez (1-60): boş/sayı olmayan bir alan toInt() ile 0 olur ve
  // mod yanlışlıkla açılabilirdi; mobil uygulama API'si (/api/ayar) ve uzaktan komut da bu modu açamaz.
  // Moddan çıkmak için listeden 1-15 dk seçmek yeterlidir (yukarıdaki olağan yol).
  if (server.arg("tsVeriGondermeSikligi") == "0") {
    if (!HizliModAktifMi()) Serial.println(F("Hizli (gosterim) modu ACILDI: veri 20 sn, komut kanali 15 sn."));
    ayar.tsVeriGondermeSikligi = 0;
  }

  // Saat çakışması, LDR bandı ve kalan tüm sınırlar tek noktadan doğrulanır
  AyarlariDogrula();

  // --- KAYDETME VE KARAR AŞAMASI ---
  // Kayıt artık SSID'nin dolu olmasına bağlı DEĞİL. Eskiden boş bir ssid alanı
  // (örn. tarama hiç ağ bulamadıysa) tüm ayarların sessizce kaybolmasına yol açıyordu.
  // V4.1: AP modundan yalnızca bir ağ seçildiğinde veya şifre girildiğinde çıkılır (aşağıda yeniden
  // başlatma da yapılır). Eskiden SSID dolu olduğu sürece apMode=false yazılıyordu; AP modunda
  // "Mevcut ağı koru" ile kayıt yapılınca radyo AP'de kalırken durum "istemci" oluyor ve
  // 10 dk'lık AP zaman aşımı bir daha hiç çalışmıyordu.
  if (eskiApMode && agDegisti && strlen(ayar.ssid) > 0) {
    ayar.apMode = false;
    kaliciApMode = false;
  }
  EepromYaz();
  baslikGuncellendi = false;  // Ayarlar kaydedildiğinde başlığı yeniden çekmeye izin ver
  sonBaslikDenemesi = 0;      // V4.1

  if (!mailAyarlariTamMi()) {
    Serial.println(F("UYARI: Kayit sonrasi mail ayarlari hala eksik - bildirimler kapali."));
  }

  // Cihaz adı değiştiyse mDNS yayınını yeni isimle yeniden başlat
  if (eskiMdns != String(ayar.mdnsAdi)) {
    MdnsBaslat();
  }

  // Sadece Ağ Değiştiyse veya Cihaz İlk Kurulumdaysa (AP modundan çıkıyorsa) Restart At!
  if (strlen(ayar.ssid) > 0 && agDegisti) {
    if (String(ayar.ssid) != eskiSsid || String(ayar.password) != eskiPassw || eskiApMode == true) {
      Serial.println(F("Ağ ayarları değişti veya AP modundan çıkıldı. Temiz bağlantı için yeniden başlatılıyor..."));
      cihazYenidenBaslat = true;
    }
  }
}

// ==============================================================
//                    WI-FI MODLARININ BAŞLATILMASI
// ==============================================================
void ModeUygula(void) {
  if (ayar.apMode == 1) {
    Serial.println("mode uygula WAP");
    WapModeBegin();
  } else {
    Serial.println("mode uygula CLIENT");
    ClientModeBegin();
  }
}

// ==============================================================
//                    (Wireless) AP MODE (ERİŞİM NOKTASI) BAŞLAT
// ==============================================================
void WapModeBegin() {
  ModeDegissinmi = false;
  WiFi.mode(WIFI_AP);
  Serial.print(F("Access Point Moduna geçiliyor ... "));
  Serial.print(F("wifi ssid:Temp-AP  password:12345678"));

  WiFi.softAP("Temp-AP", "12345678");

  Serial.print(F(" IP adres = "));
  Serial.println(WiFi.softAPIP());

  WapAdminBaglanmaZamani = millis();
  MdnsBaslat();  // AP'ye bağlanan cihazlar da http://<isim>.local kullanabilir
  EkranaYaz();
  ayar.apMode = 1;
}

// ==============================================================
//                    CLIENT MODE (İSTEMCİ) BAŞLAT
// ==============================================================
void ClientModeBegin() {
  ModeDegissinmi = false;
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  Serial.print(F("İstemci Modunda Bağlanılacak Ağ : "));
  Serial.println(ayar.ssid);
  WiFi.softAPdisconnect(true);
  // V4.2: DHCP ana bilgisayar adi eskiden "ESP-XXXXXX" gidiyordu. Yerel DNS sunan modemlerde
  // (cogu ev/kurum modemi) cihaz artik http://<ad>/ veya http://<ad>.lan ile de bulunabilir.
  WiFi.hostname(ayar.mdnsAdi);
  WiFi.begin(ayar.ssid, ayar.password);

  unsigned long ClientBaslamaZamani = millis();
  do {
    delay(500);
    Serial.print(F("."));
    EkranaYaz();
  } while (WiFi.status() != WL_CONNECTED && ((millis() - ClientBaslamaZamani) < 10000));

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F(""));
    Serial.print(F("Can't connect to "));
    Serial.println(ayar.ssid);
    Serial.println(F("Returning to Wireless Access Point Mode (192.168.4.1)"));
    ModeDegissinmi = 1;
    ayar.apMode = 1;
    WapModeBegin();
  } else {
    Serial.println(F(""));
    Serial.print(F("Connected to "));
    Serial.println(ayar.ssid);
    Serial.print(F("IP address: "));
    Serial.println(WiFi.localIP());
    ayar.apMode = 0;
    ModeDegissinmi = 0;
    MdnsBaslat();  // IP degisse bile http://<isim>.local sabit kalir
    mdnsYenidenBaslat = false;  // V4.2: bu baglantinin GotIP olayi icin ikinci kez baslatma
  }

  // V4.1: Eskiden burada tarih RTC'den, saat NTP'den alınıyordu (pil bitmişse tarih 2000) ve
  // açılışta saat farkı henüz kurulmadığı için RTC UTC'ye ayarlanıyordu. Ayrıca bağlantı
  // başarısız olup AP'ye düşülse bile NTP deneniyor, ~1 sn boşuna bekleniyordu.
  if (WiFi.status() == WL_CONNECTED) NtpSenkronEt();
  EkranaYaz();
}

// ==============================================================
//                    EKRANA YAZ (Karakter LCD)
// ==============================================================
// Bir satırı her zaman TAM 20 karakter olarak yazar: kısa içerikte sağı boşlukla
// doldurur, uzun içeriği kırpar. Böylece değer kısaldığında eski karakterler
// ekranda kalmaz ve hiçbir satır alt satıra sarkmaz.
static void lcdSatirYaz(uint8_t satirNo, const char* metin) {
  char b[21];
  snprintf(b, sizeof(b), "%-20.20s", metin);
  lcd.setCursor(0, satirNo);
  lcd.print(b);
}

// V4.7.4: metni 20 sütunda ortalayarak yazar (uzun metin kırpılır)
static void lcdSatirOrtala(uint8_t satirNo, const char* metin) {
  char b[21];
  int n = (int)strlen(metin);
  if (n > 20) n = 20;
  int bas = (20 - n) / 2;
  memset(b, ' ', 20);
  memcpy(b + bas, metin, n);
  b[20] = '\0';
  lcd.setCursor(0, satirNo);
  lcd.print(b);
}

void EkranaYaz(void) {
  lcd.display();
  String ipim;
  String ag;

  if (ayar.apMode == 1) {
    ipim = IpAddress2String(WiFi.softAPIP());
    ag = "Temp-AP";
  } else {
    ipim = IpAddress2String(WiFi.localIP());
    ag = ayar.ssid;
  }

  char satir[24], sol[20], deger[8], sag[10];  // V4.1: sol 16 -> 20 ("~" yedek sensör işareti)

  // --- SATIR 0: DURUM / AĞ ---
  // V4.1: 5 sn'lik dilimler: 0 = IP+ağ, 1 = mDNS adresi, 2 = saat ayarsızsa uyarı (değilse IP+ağ)
  if (butonBasiliDurumu && (millis() - butonBasmaZamani > KISA_BASIS_UST_MS)) {
    int kalanSaniye = 10 - (int)((millis() - butonBasmaZamani) / 1000);
    if (kalanSaniye < 0) kalanSaniye = 0;
    snprintf(satir, sizeof(satir), "HARD RESET: %02d sn", kalanSaniye);
    lcdSatirYaz(0, satir);
  } else if (resetOnayBekleniyor) {
    int kalanSaniye = 30 - (int)((millis() - resetTalepZamani) / 1000);
    if (kalanSaniye < 0) kalanSaniye = 0;
    snprintf(satir, sizeof(satir), "SIFIRLAMA ICIN: %02d s", kalanSaniye);
    lcdSatirYaz(0, satir);
  } else {
    // V4.7.4: 5 sn'lik dilimler, ortalanmış: IP -> ağ adı -> mDNS adresi (açıksa) -> saat ayarsızsa uyarı.
    // IP her istemcide çalışır ama değişir; .local adresi sabittir ama her cihaz çözemez; dönüşümlü gösterim
    // ikisini de kapsar. V4.1: 14 karakterden uzun adlarda ".local" 20 sütuna sığmıyor, kırpılıp okunamıyordu.
    String dilimler[4];
    uint8_t dilimSayisi = 0;
    dilimler[dilimSayisi++] = ipim;
    dilimler[dilimSayisi++] = (ag.length() <= 17) ? String("Ag:") + ag : ag;
    if (mdnsAktif) {
      String m = String(ayar.mdnsAdi);
      if (m.length() <= 14) m += ".local";
      dilimler[dilimSayisi++] = m;
    }
    if (!saatGecerli) dilimler[dilimSayisi++] = "SAAT AYARSIZ! (web)";
    lcdSatirOrtala(0, dilimler[(millis() / 5000) % dilimSayisi].c_str());
  }

  // --- SATIR 1: SICAKLIK ---  ".Sck: 23/24" + sağda ThingSpeak kanal no
  // V4.1: ekranda rölelerin sürüldüğü kontrol değeri gösterilir (HTU21D arızalıyken tahmini kanopi)
  if (isnan(kontrolSicaklik)) {
    strcpy(deger, "--");
  } else {
    snprintf(deger, sizeof(deger), "%d", (int)(kontrolSicaklik + (kontrolSicaklik < 0 ? -0.5 : 0.5)));
  }
  // "~" = HTU21D arızalı, değer BME280'den tahmin (eskiden arıza ekranda "--" ile görünüyordu)
  snprintf(sol, sizeof(sol), "Sck:%s%s/%u", kontrolYedekSensorde ? "~" : "", deger, (unsigned)hedefSicaklik);
  snprintf(sag, sizeof(sag), "%lu", (unsigned long)ayar.tsChannelid);
  snprintf(satir, sizeof(satir), "%c%-12.12s%7.7s", role3Acikmi ? '+' : '.', sol, sag);
  lcdSatirYaz(1, satir);

  // --- SATIR 2: NEM ---  ".Nem: 55/60" + sağda son gönderim saati
  char nemIsareti = '.';
  if (nemalmaAktifmi) nemIsareti = '-';
  else if (nemlendirmeAktifmi) nemIsareti = '+';

  if (isnan(kontrolNem)) {
    strcpy(deger, "--");
  } else {
    snprintf(deger, sizeof(deger), "%d", (int)(kontrolNem + 0.5));
  }
  snprintf(sol, sizeof(sol), "Nem:%s%s/%u", kontrolYedekSensorde ? "~" : "", deger, (unsigned)hedefNem);
  // V4.2: art arda gonderim hatasinda saat yerine 5 sn araliklarla "HATA!" gosterilir
  const char* bulutMetni = tsSonGonderimZamani;
  if (tsArtArdaHata >= TS_HATA_UYARI_ESIGI && ((millis() / 5000) % 2) == 0) bulutMetni = "HATA!";
  snprintf(satir, sizeof(satir), "%c%-14.14s%5.5s", nemIsareti, sol, bulutMetni);
  lcdSatirYaz(2, satir);

  // --- SATIR 3: IŞIK ---  "+Ayd:45(05-20) P:1013"
  // V4.7.5: satırın başında aydınlatma rölesinin (role 4) anlık durumu: '+' açık, '.' kapalı (Sck/Nem satırlarıyla aynı mantık).
  // SÜTUN BÜTÇESİ (toplam 20): işaret 1 + "Ayd:" 4 + ışık 1-3 + "(05-20)" 7 + "P:" 2 + basınç 4 (en kötü: 21).
  // En kötü durumda (ışık 100 + basınç 4 haneli) "P:" etiketindeki ":" atılır ("P1013"); böylece taşma/kırpılma olmaz.
  // Basınç sütunu sabit. Eskiden "16 - abs(pres/1000)" hesaplanıyordu; pres NaN
  // olunca uint8_t dönüşümü tanımsız davranıştı ve ekran bozuluyordu.
  // V4.7.4: saat aralığı ışık değerine bitişik ("Ayd:34(05-21)"), basınç sağa yaslı; aradaki boşluk kalan sütunlardan hesaplanır.
  if (!basincGecerli) {
    strcpy(sag, "----");
  } else {
    snprintf(sag, sizeof(sag), "%d", (int)(pres + 0.5));
  }
  char sagMetin[12], solMetin[20];
  // V4.8.0: sera gunes rejiminde parantez icinde gun dogumu/batimi saati (yerel), aksi halde manuel saatler
  unsigned lcdBas = gunesRejimiAktif ? (unsigned)(gunesSonuc.gunDogumuDk / 60) : (unsigned)ayar.gunduzBaslamaSaati;
  unsigned lcdBit = gunesRejimiAktif ? (unsigned)(gunesSonuc.gunBatimiDk / 60) : (unsigned)ayar.geceBaslamaSaati;
  int solN = snprintf(solMetin, sizeof(solMetin), "%cAyd:%u(%02u-%02u)",
                      role4Acikmi ? '+' : '.',
                      (unsigned)isik,
                      lcdBas % 100,
                      lcdBit % 100);
  snprintf(sagMetin, sizeof(sagMetin), "P:%s", sag);
  if (solN + (int)strlen(sagMetin) > 20) snprintf(sagMetin, sizeof(sagMetin), "P%s", sag);  // ":" atılır
  int bosluk = 20 - solN - (int)strlen(sagMetin);
  if (bosluk < 0) bosluk = 0;
  snprintf(satir, sizeof(satir), "%s%*s%s", solMetin, bosluk, "", sagMetin);
  lcdSatirYaz(3, satir);
}

String IpAddress2String(const IPAddress& ipAddress) {
  return String(ipAddress[0]) + String(".") + String(ipAddress[1]) + String(".") + String(ipAddress[2]) + String(".") + String(ipAddress[3]);
}


// ==============================================================
//               AYARLARI JSON OLARAK İNDİRME
// ==============================================================
void HandleBackup() {
  // Sadece giriş yapmış yönetici dosyayı indirebilsin
  if (!yetkiliMiKontrol()) {
    server.send(401, "text/plain", "Yetkisiz Erisim! Lutfen once arayuzden giris yapin.");
    return;
  }

  // GÜVENLİK: Wi-Fi şifresi, Google uygulama şifresi ve API anahtarları yedeğe
  // DAHİL EDİLMEZ. Dosya düz metindir ve İndirilenler klasöründe kalıcı olarak
  // durur. Şifreleri geri yükleme sonrası arayüzden tekrar girin.
  String json = "{";
  json += "\"ssid\":\"" + jsonEsc(String(ayar.ssid)) + "\",";
  json += "\"tsChannelid\":\"" + String(ayar.tsChannelid) + "\",";
  json += "\"nemHedefGunduz\":\"" + String(ayar.nemHedefGunduz) + "\",";
  json += "\"nemHedefGece\":\"" + String(ayar.nemHedefGece) + "\",";
  json += "\"nemHisterezis\":\"" + String(ayar.nemHisterezis) + "\",";
  json += "\"sicaklikHedefGunduz\":\"" + String(ayar.sicaklikHedefGunduz) + "\",";
  json += "\"sicaklikHedefGece\":\"" + String(ayar.sicaklikHedefGece) + "\",";
  json += "\"sicaklikHisterezis\":\"" + String(ayar.sicaklikHisterezis) + "\",";
  json += "\"gunduzBaslamaSaati\":\"" + String(ayar.gunduzBaslamaSaati) + "\",";
  json += "\"geceBaslamaSaati\":\"" + String(ayar.geceBaslamaSaati) + "\",";
  json += "\"ldrEsik\":\"" + String(ayar.ldrEsik) + "\",";
  json += "\"ldrHisterezis\":\"" + String(ayar.ldrHisterezis) + "\",";
  json += "\"tsVeriGondermeSikligi\":\"" + String(ayar.tsVeriGondermeSikligi) + "\",";
  json += "\"seraModu\":\"" + String(ayar.seraModu ? 1 : 0) + "\"";
  json += ",\"gondericiMail\":\"" + jsonEsc(String(ayar.gondericiMail)) + "\",";
  json += "\"aliciMail\":\"" + jsonEsc(String(ayar.aliciMail)) + "\",";
  json += "\"raporSaati\":\"" + String(ayar.raporSaati) + "\",";
  json += "\"raporDakikasi\":\"" + String(ayar.raporDakikasi) + "\",";
  json += "\"termalGradyanEsik\":\"" + String(ayar.termalGradyanEsik) + "\"";
  json += "}";

  // Tarayıcıya bunun bir indirme dosyası olduğunu bildir
  server.sendHeader("Content-Disposition", "attachment; filename=\"sera_ayarlari.json\"");
  server.send(200, "application/json", json);
}

// ==============================================================
//        V4.2: MOBIL UYGULAMA ICIN CANLI DURUM (/json)
// ==============================================================
// Eskiden mobil uygulama ana sayfa HTML'ini etiket metniyle kaziyordu ve sayfa CORS basligi
// tasimadigi icin uygulamanin WebView'i (https://localhost kokeni) yaniti okuyamiyordu.
// Bu uc nokta yalnizca ana sayfada oturum acmadan zaten gorunen olcumleri dondurur:
// sifre, API anahtari, e-posta adresi icermez ve hicbir ayari degistirmez. Bu yuzden yetki
// istemez ve Access-Control-Allow-Origin: * guvenlidir. Gecersiz degerler 0 degil null gider.
String JsonSayi(float v, unsigned char basamak = 2) {
  if (isnan(v) || isinf(v)) return String(F("null"));
  return String(v, basamak);
}

void HandleJson() {
  String j;
  j.reserve(640);
  j += F("{\"surum\":\"" FIRMWARE_SURUM "\"");
  j += F(",\"tempHTU\":");        j += htuGecerli ? JsonSayi(tempHTU) : String(F("null"));
  j += F(",\"nemHTU\":");         j += htuGecerli ? JsonSayi(nemHTU) : String(F("null"));
  j += F(",\"tempBME\":");        j += bmeGecerli ? JsonSayi(tempBME) : String(F("null"));
  j += F(",\"nemBME\":");         j += bmeGecerli ? JsonSayi(nemBME) : String(F("null"));
  j += F(",\"pres\":");           j += basincGecerli ? JsonSayi(pres) : String(F("null"));
  j += F(",\"isik\":");           j += String(isik);
  j += F(",\"htuGecerli\":");     j += htuGecerli ? F("true") : F("false");
  j += F(",\"bmeGecerli\":");     j += bmeGecerli ? F("true") : F("false");
  j += F(",\"basincGecerli\":");  j += basincGecerli ? F("true") : F("false");
  j += F(",\"kontrolSicaklik\":"); j += JsonSayi(kontrolSicaklik);
  j += F(",\"kontrolNem\":");     j += JsonSayi(kontrolNem);
  j += F(",\"kontrolYedekSensorde\":"); j += kontrolYedekSensorde ? F("true") : F("false");
  j += F(",\"vpd\":");            j += JsonSayi(vpd, 3);
  j += F(",\"terlemeIndeksi\":"); j += JsonSayi(terlemeIndeksi, 1);
  j += F(",\"cigNoktasi\":");     j += JsonSayi(cigNoktasi);
  j += F(",\"mutlakNem\":");      j += JsonSayi(mutlakNem);
  j += F(",\"spesifikNem\":");    j += JsonSayi(spesifikNem);
  j += F(",\"termalGradyan\":");  j += JsonSayi(termalGradyan);
  j += F(",\"fungalRisk\":");     j += fungalRisk ? F("true") : F("false");
  j += F(",\"termalGradyanRiski\":"); j += termalGradyanRiski ? F("true") : F("false");
  j += F(",\"sensorArizaRiski\":");   j += sensorArizaRiski ? F("true") : F("false");
  j += F(",\"role1Acikmi\":");    j += role1Acikmi ? F("true") : F("false");
  j += F(",\"role2Acikmi\":");    j += role2Acikmi ? F("true") : F("false");
  j += F(",\"role3Acikmi\":");    j += role3Acikmi ? F("true") : F("false");
  j += F(",\"role4Acikmi\":");    j += role4Acikmi ? F("true") : F("false");
  j += F(",\"seraModu\":");       j += ayar.seraModu ? F("true") : F("false");
  char saatMetni[32];  // V4.7: 24 -> 32 (derleyici int araligina gore kesilme uyarisi veriyordu)
  snprintf(saatMetni, sizeof(saatMetni), "%04d-%02d-%02d %02d:%02d:%02d",
           now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
  j += F(",\"saat\":\"");         j += saatMetni; j += '"';
  j += F(",\"saatGecerli\":");    j += saatGecerli ? F("true") : F("false");
  j += F(",\"saatTahmini\":");    j += saatTahmini ? F("true") : F("false");
  j += F(",\"calismaSuresiSn\":"); j += String(millis() / 1000UL);
  j += F(",\"ip\":\"");           j += (ayar.apMode == 1 ? WiFi.softAPIP() : WiFi.localIP()).toString(); j += '"';
  j += F(",\"ag\":\"");           j += jsonEsc(ayar.apMode == 1 ? WiFi.softAPSSID() : WiFi.SSID()); j += '"';  // V4.7.3
  j += F(",\"mdnsAdi\":\"");      j += jsonEsc(String(ayar.mdnsAdi)); j += '"';
  j += F(",\"mdnsAktif\":");      j += mdnsAktif ? F("true") : F("false");
  j += F(",\"tsGonderimDk\":");   j += String(ayar.tsVeriGondermeSikligi);
  // V4.7.6: hizli mod, o an gecerli araliklar (sn) ve bellek izleme (sik ag isleminde yigin parcalanmasi)
  j += F(",\"hizliMod\":");       j += HizliModAktifMi() ? F("true") : F("false");
  j += F(",\"tsGonderimSn\":");   j += String(VeriGonderimAraligiMs() / 1000UL);
  j += F(",\"komutOkumaSn\":");   j += String(KomutOkumaAraligiMs() / 1000UL);
  j += F(",\"komutHata\":");      j += String(komutArtArdaHata);
  j += F(",\"bosBellek\":");      j += String(ESP.getFreeHeap());
  j += F(",\"enBuyukBlok\":");    j += String(ESP.getMaxFreeBlockSize());
  j += F(",\"cihazId\":\"");      j += CihazKimligi(); j += '"';
  j += F(",\"uzakEslesik\":");    j += UzakTelefonSayisi() > 0 ? F("true") : F("false");
  j += F(",\"uzakTelefonSayisi\":"); j += String(UzakTelefonSayisi());
  j += F(",\"uzakMaks\":");       j += String(UZAK_TELEFON_MAKS);
  j += F(",\"uzakKanal\":");      j += String(uzak.komutKanali);
  j += F(",\"uzakSiralar\":[");   // her yuvanin son uygulanan sirasi (bos yuva = -1); adlar yayinlanmaz
  for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
    if (i) j += ',';
    j += uzak.tel[i].dolu ? String(uzak.tel[i].sonSira) : String(F("-1"));
  }
  j += ']';
  j += F(",\"uzakBitisler\":[");   // V4.5: yuva bitisleri (0 = suresiz, -1 = bos)
  for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
    if (i) j += ',';
    j += uzak.tel[i].dolu ? String(uzak.tel[i].bitisUtc) : String(F("-1"));
  }
  j += ']';
  j += F(",\"utc\":");             j += String(UzakSimdiUtc());
  j += F(",\"uzakSonKomut\":\"");  j += String(sonKomutTel) + "-" + String(sonKomutSira); j += '"';
  j += F(",\"uzakSonSonuc\":\"");  j += sonKomutSonuc; j += '"';
  j += F(",\"bulutHata\":");      j += String(tsArtArdaHata);
  j += F(",\"bulutSonBasariSn\":"); j += tsSonBasariMs ? String((millis() - tsSonBasariMs) / 1000UL) : String(F("null"));
  // V4.8.0: sera gunes rejimi (gun dogumu/batimi dakika cinsinden, yerel saat; gecersizse -1)
  j += F(",\"gunesRejimi\":");     j += gunesRejimiAktif ? F("true") : F("false");
  j += F(",\"gunDogumuDk\":");     j += gunesRejimiAktif ? String(gunesSonuc.gunDogumuDk) : String(F("-1"));
  j += F(",\"gunBatimiDk\":");     j += gunesRejimiAktif ? String(gunesSonuc.gunBatimiDk) : String(F("-1"));
  j += F(",\"gunesYukseklik\":");  j += gunesRejimiAktif ? String(gunesSonuc.yukseklik, 1) : String(F("null"));
  j += F(",\"seraIsikModu\":");    j += String(gunes.isikModu);
  j += F(",\"etkinLdrEsik\":");    j += String(etkinLdrEsik);
  j += F(",\"enlem\":");           j += String(gunes.enlemX100 / 100.0f, 2);
  j += F(",\"boylam\":");          j += String(gunes.boylamX100 / 100.0f, 2);
  j += '}';

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

// ==============================================================
//        V4.2: MOBIL UYGULAMA YAZMA API'SI (/api/giris, /api/ayar, /api/saat)
// ==============================================================
// Eskiden uygulama ayarlari GET /kaydet?... adresine gonderiyordu; cihazda boyle bir adres
// yoktu (her gonderim 404) ve "Saati senkronla" cihaza hic istek atmiyordu.
// Guvenlik: yalnizca POST (application/x-www-form-urlencoded). Yazma istekleri web formuyla
// ayni oturumu kullanir: giris yapan IP + 16 haneli oturum anahtari ("csrf" alani). Anahtar
// yalnizca dogru sifreyle /api/giris yanitinda verilir; baska bir sitenin sayfasi anahtari
// bilemedigi icin CORS * yazma yetkisi vermez. Tek yonetici oturumu vardir: uygulamadan giris
// yapilinca tarayicidaki yonetici oturumu kapanir (ve tersi).
static void ApiYanit(int kod, const String& govde) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(kod, "application/json", govde);
}

static void ApiHata(int kod, const __FlashStringHelper* sebep) {
  String g = F("{\"ok\":false,\"hata\":\"");
  g += sebep;
  g += F("\"}");
  ApiYanit(kod, g);
}

// Tarayici on-kontrol (preflight) istekleri icin; basit POST'ta gerekmez ama zarari yok
void HandleApiOptions() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.sendHeader("Access-Control-Allow-Private-Network", "true");
  server.sendHeader("Access-Control-Max-Age", "600");
  server.send(204);
}

// Yazma isteklerinde ortak yetki denetimi. false donerse yanit zaten gonderilmistir.
static bool ApiYetkiliMi() {
  if (!yetkiliMiKontrol()) {
    ApiHata(401, F("oturum_yok"));
    return false;
  }
  if (!CsrfGecerliMi()) {
    ApiHata(403, F("anahtar_gecersiz"));
    return false;
  }
  return true;
}

void HandleApiGiris() {
  switch (GirisDene(server.arg("sifre"), server.client().remoteIP())) {
    case GIRIS_TAMAM: {
      String g = F("{\"ok\":true,\"oturum\":\"");
      g += oturumAnahtari;
      g += F("\",\"sureSn\":");
      g += String(OTURUM_SURESI / 1000UL);
      g += '}';
      ApiYanit(200, g);
      break;
    }
    case GIRIS_KILITLI: ApiHata(429, F("kilitli")); break;
    case GIRIS_BOS:     ApiHata(400, F("bos_sifre")); break;
    default:            ApiHata(401, F("hatali_sifre")); break;
  }
}

static String AyarlarJson() {
  String j = F("{\"ok\":true");
  j += F(",\"sicaklikHedefGunduz\":"); j += String(ayar.sicaklikHedefGunduz);
  j += F(",\"sicaklikHedefGece\":");   j += String(ayar.sicaklikHedefGece);
  j += F(",\"sicaklikHisterezis\":");  j += String(ayar.sicaklikHisterezis);
  j += F(",\"nemHedefGunduz\":");      j += String(ayar.nemHedefGunduz);
  j += F(",\"nemHedefGece\":");        j += String(ayar.nemHedefGece);
  j += F(",\"nemHisterezis\":");       j += String(ayar.nemHisterezis);
  j += F(",\"seraModu\":");            j += ayar.seraModu ? F("true") : F("false");
  j += F(",\"gunduzBaslamaSaati\":");  j += String(ayar.gunduzBaslamaSaati);
  j += F(",\"geceBaslamaSaati\":");    j += String(ayar.geceBaslamaSaati);
  j += F(",\"ldrEsik\":");             j += String(ayar.ldrEsik);
  j += F(",\"ldrHisterezis\":");       j += String(ayar.ldrHisterezis);
  j += F(",\"termalGradyanEsik\":");   j += String(ayar.termalGradyanEsik);
  j += F(",\"seraIsikModu\":");        j += String(gunes.isikModu);              // V4.8.0 (salt okunur)
  j += F(",\"enlem\":");               j += String(gunes.enlemX100 / 100.0f, 2);
  j += F(",\"boylam\":");              j += String(gunes.boylamX100 / 100.0f, 2);
  j += '}';
  return j;
}

// Yalnizca SayisalAyarlariUygula() alanlari islenir (ag/sifre/anahtar/e-posta alanlari
// gonderilse bile yok sayilir). Sinirlar ve AyarlariDogrula() web formuyla aynidir; uygulama
// yanittaki degerlerle kendi ekranini gunceller (kirpilan deger sessizce farkli kalmasin).
void HandleApiAyar() {
  if (!ApiYetkiliMi()) return;
  SayisalAyarlariUygula(SunucuArgKaynagi);
  AyarlariDogrula();
  EepromYaz();
  Serial.println(F("Ayarlar mobil uygulamadan guncellendi."));
  ApiYanit(200, AyarlarJson());
}

void HandleApiSaat() {
  if (!ApiYetkiliMi()) return;
  if (!SaatiTarayicidanAyarla(server.arg("epoch"))) {
    ApiHata(400, F("gecersiz_saat"));
    return;
  }
  char saatMetni[32];  // V4.7: 24 -> 32 (derleyici int araligina gore kesilme uyarisi veriyordu)
  snprintf(saatMetni, sizeof(saatMetni), "%04d-%02d-%02d %02d:%02d:%02d",
           now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
  String g = F("{\"ok\":true,\"saat\":\"");
  g += saatMetni;
  g += F("\"}");
  ApiYanit(200, g);
}

// ==============================================================
//        THINGSPEAK KANAL ADINI ÇEKİP BAŞLIK YAPMA
// ==============================================================
bool ThingSpeakKanalAdiGuncelle() {
  if (WiFi.status() != WL_CONNECTED || ayar.tsChannelid == 0) return false;

  Serial.println(F("ThingSpeak kanal adi (Baslik) cekiliyor..."));
  if (TSclient.connect("api.thingspeak.com", 80)) {
    // Gizli kanallar için Okuma (Read) API Key kullanılıyor
    String url = "/channels/" + String(ayar.tsChannelid) + ".json";
    if (String(ayar.tsApiKeyRead).length() > 0) {
      url += "?api_key=" + String(ayar.tsApiKeyRead);
    }

    TSclient.print(String("GET ") + url + " HTTP/1.1\r\n" + "Host: api.thingspeak.com\r\n" + "Connection: close\r\n\r\n");

    bool bulundu = false;
    unsigned long timeout = millis();
    // delay(1): yield olmadan bu döngü yazılım watchdog'unu (~3.2 sn) tetikliyordu
    while (TSclient.available() == 0) {
      if (!TSclient.connected() || millis() - timeout > 5000) {
        Serial.println(F("HATA: Kanal adi cekme zaman asimi!"));
        TSclient.stop();
        return false;
      }
      delay(1);
      yield();
    }

    // Gelen JSON metnini satır satır okuyup "name" (Kanal Adı) bilgisini ayıklıyoruz
    while (TSclient.available()) {
      String line = TSclient.readStringUntil('\n');
      int nameIndex = line.indexOf("\"name\":\"");

      if (nameIndex != -1) {
        int startIndex = nameIndex + 8;  // "name":" sonrasından başla
        int endIndex = line.indexOf("\"", startIndex);

        if (endIndex != -1) {
          String kanalAdi = line.substring(startIndex, endIndex);
          if (kanalAdi.length() > 0) {
            if (kanalAdi.length() > 48) kanalAdi = kanalAdi.substring(0, 48);
            webSayfasiBasligi = kanalAdi;  // HTML'e basılırken htmlEsc'ten geçer
            Serial.println("Web Sayfasi Basligi Buluttan Guncellendi: " + webSayfasiBasligi);
            bulundu = true;
          }
        }
        break;  // Değeri bulduk, gerisini okumaya gerek yok
      }
      delay(0);
    }
    TSclient.stop();
    return bulundu;
  }
  return false;
}


// ==============================================================
//         THINGSPEAK BULUT SERVİSİNE VERİ GÖNDERME
// ==============================================================
// V4.7: ThingSpeak Write Key her zaman 16 karakterdir. Fabrika değeri ("AAAAAAAAA") veya eksik anahtarla
// eskiden her dakika gönderim deneniyor, ThingSpeak reddedince LCD'de sürekli "HATA!" yanıp sönüyor ve
// döngü her dakika boşuna bloklanıyordu (ThingSpeak kullanmayan cihazlarda).
static bool TsYapilandirildiMi() {
  return strlen(ayar.tsApiKeyWrite) == 16;
}

void ThingSpeakGonder() {
  // AP modunda internet yoktur; eski kod her aralıkta DNS/TCP zaman aşımına
  // girip ana döngüyü bloklardı.
  if (!TsYapilandirildiMi()) {
    tsArtArdaHata = 0;  // V4.7: anahtar silindiyse eski hata uyarısı LCD'de kalmasın
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    // V4.2: istemci modunda ag koptuysa bu da kayip bir gonderimdir (AP modunda internet beklenmez)
    if (!ayar.apMode) TsSonucKaydet(false);
    return;
  }

  bool basariliMi = false;
  if (TSclient.connect("api.thingspeak.com", 80)) {

    // --- THINGSPEAK PROTOKOL DÜZELTMESİ ---
    // NaN/hata kodu içeren alanlar HİÇ gönderilmez: String(NaN) "nan" üretir ve
    // ThingSpeak gövdenin tamamını reddeder (sadece o alanı değil).
    // V4.1: SensorOku'daki geçerlilik sonucu kullanılır (eskiden yalnızca NaN/998-999 elenip
    // aralık dışı değerler gönderiliyordu). Alanı hiç göndermemek ThingSpeak'te boş (null) kayıt
    // demektir; bu, arızalı sensör için doğru davranış.
    String postStr = "api_key=" + String(ayar.tsApiKeyWrite);
    if (htuGecerli) postStr += "&field1=" + String(tempHTU);
    if (basincGecerli) postStr += "&field2=" + String(pres);
    if (htuGecerli) postStr += "&field3=" + String(nemHTU);
    postStr += "&field4=" + String(isik);
    if (bmeGecerli) postStr += "&field5=" + String(tempBME);
    postStr += "&field6=" + String(ayar.seraModu);
    if (!isnan(vpd)) postStr += "&field7=" + String(vpd);
    if (!isnan(terlemeIndeksi)) postStr += "&field8=" + String(terlemeIndeksi);
    // V4.2: yerel IP kanal durum alanina yazilir. .local adini cozemeyen telefonlarda mobil
    // uygulama cihazi bu IP ile otomatik bulur (IP yalnizca ayni yerel agdan erisilebilir).
    postStr += "&status=" + WiFi.localIP().toString();
    // V4.3: uzaktan komut sonuclari ('|' form kodlamasinda %7C)
    // V4.4: "ack:<yuva>-<sira>" / "red:<yuva>-<sira>:<sebep>"
    // V4.7: son turdaki TUM sonuclar (eskiden yalnizca son komut): "<ip>|ack:1-5|red:2-3:imza"
    if (uzakSonucMetni.length() > 0) {
      String ks = uzakSonucMetni;
      ks.replace("|", "%7C");
      postStr += ks;
    }
    // V4.7.2: gecerli ayarlarin ozeti (uygulama "bitki ayari elle degisti mi?" denetimi icin)
    postStr += "%7Cay:" + String(ayar.sicaklikHedefGunduz) + "," + String(ayar.sicaklikHedefGece) + "," +
               String(ayar.sicaklikHisterezis) + "," + String(ayar.nemHedefGunduz) + "," +
               String(ayar.nemHedefGece) + "," + String(ayar.nemHisterezis) + "," +
               String(ayar.gunduzBaslamaSaati) + "," + String(ayar.geceBaslamaSaati);
    // V4.7.3: bagli olunan Wi-Fi agi adi ("|ag:<ad>"); uygulama Cihaz Ekrani'nda gosterir
    postStr += "%7Cag:" + formKodla(WiFi.SSID());

    TSclient.print("POST /update HTTP/1.1\r\n");
    TSclient.print("Host: api.thingspeak.com\r\n");
    TSclient.print("Connection: close\r\n");
    TSclient.print("X-THINGSPEAKAPIKEY: ");
    TSclient.print(ayar.tsApiKeyWrite);
    TSclient.print("\r\n");
    TSclient.print("Content-Type: application/x-www-form-urlencoded\r\n");
    TSclient.print("Content-Length: ");
    TSclient.print(postStr.length());
    TSclient.print("\r\n\r\n");
    TSclient.print(postStr);

    unsigned long timeout = millis();

    // delay(1): yield olmayan bekleme döngüsü yazılım watchdog'unu tetikliyordu
    while (TSclient.available() == 0) {
      if (!TSclient.connected() || millis() - timeout > 5000) {
        Serial.println(F("HATA: ThingSpeak sunucusu yanit vermedi (Zaman Asimi)!"));
        TSclient.stop();
        TsSonucKaydet(false);
        return;
      }
      delay(1);
      yield();
    }

    // V4.7: Yanit, sunucu baglantiyi kapatana kadar (en fazla 5 sn) okunur. Eskiden yalnizca o an
    // tamponda olan baytlar okunuyordu; govde (entry_id) basliklardan ayri bir TCP parcasinda gelirse
    // son satir bir baslik oluyor, toInt() 0 donuyor ve basarili gonderim "hata" sayiliyordu.
    bool http200 = false;
    String sonSatir;
    timeout = millis();
    while ((TSclient.connected() || TSclient.available()) && millis() - timeout < 5000) {
      if (!TSclient.available()) {
        delay(1);
        continue;
      }
      String line = TSclient.readStringUntil('\r');
      if (line.indexOf("200 OK") != -1) http200 = true;
      line.trim();
      if (line.length() > 0) sonSatir = line;
      delay(0);
      yield();
    }

    // ThingSpeak REDDEDİLEN veriyi de HTTP 200 ile döndürür; gövdede entry_id
    // olarak "0" yazar (hatalı API anahtarı, 15 sn kuralı ihlali vb.).
    // Sadece durum satırına bakmak yanlış "başarılı" sonucu üretiyordu.
    long entryId = sonSatir.toInt();
    basariliMi = http200 && (entryId > 0);

    if (basariliMi) {
      snprintf(tsSonGonderimZamani, sizeof(tsSonGonderimZamani), "%02u:%02u",
               (unsigned)(now.hour() % 24), (unsigned)(now.minute() % 60));  // V4.7: aralik derleyiciye bildirilir
    } else if (http200) {
      Serial.println(F("HATA: ThingSpeak veriyi reddetti (entry_id=0). API Key veya gonderim sikligi kontrol edin."));
    } else {
      Serial.println(F("HATA: Veri gonderilemedi!"));
    }

  } else {
    Serial.println(F("HATA: ThingSpeak sunucusuna baglanilamadi!"));
  }

  TSclient.stop();
  TsSonucKaydet(basariliMi);

  // Başlık çekme başarısız olursa bayrak kurulmaz; bir sonraki gönderimde
  // yeniden denenir (eskiden tek denemeden sonra kalıcı olarak vazgeçiliyordu).
  // V4.1: Denemeler arasında 1 saat beklenir. Kanal özel ve Read Key hatalıysa her gönderimden
  // sonra süresiz ikinci bir bloklayan HTTP isteği yapılıyordu.
  if (basariliMi && !baslikGuncellendi
      && (sonBaslikDenemesi == 0 || (millis() - sonBaslikDenemesi) > BASLIK_YENIDEN_DENEME)) {
    sonBaslikDenemesi = millis();
    if (sonBaslikDenemesi == 0) sonBaslikDenemesi = 1;
    baslikGuncellendi = ThingSpeakKanalAdiGuncelle();
  }
}

// ==============================================================
//                    E-POSTA UYARISI GÖNDERME
// ==============================================================
// Mail yapılandırması eksikse hiç denemeye girme: aksi hâlde her tetiklemede
// boşuna ~20 KB'lık TLS el sıkışması yapılır ve cihaz saniyelerce bloklanır.
bool mailAyarlariTamMi() {
  return strlen(ayar.gondericiMail) > 0
         && strlen(ayar.aliciMail) > 0
         && strlen(ayar.uygulamaSifresi) > 0;
}

// Gönderim öncesi ortak kapı. Atlanma sebebini SERİ PORTA yazar; eskiden
// fonksiyonlar sessizce çıkıyor ve "neden mail gelmiyor?" teşhis edilemiyordu.
bool mailGonderilebilirMi(const __FlashStringHelper* baglam) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print(baglam);
    Serial.println(F(" -> ATLANDI: WiFi baglantisi yok."));
    return false;
  }
  if (!mailAyarlariTamMi()) {
    Serial.print(baglam);
    Serial.println(F(" -> ATLANDI: Mail ayarlari eksik."));
    if (strlen(ayar.gondericiMail) == 0) Serial.println(F("   - Gonderici e-posta bos"));
    if (strlen(ayar.uygulamaSifresi) == 0) Serial.println(F("   - Google uygulama sifresi bos"));
    if (strlen(ayar.aliciMail) == 0) Serial.println(F("   - Alici e-posta bos"));
    Serial.println(F("   Web arayuzunde E-POSTA UYARI SISTEMI bolumunu doldurun."));
    return false;
  }
  return true;
}

bool UyariMailiAt(float sicaklik, float cigNoktasi, float nem) {
  if (!mailGonderilebilirMi(F("Fungal risk uyarisi"))) return false;

  // static: kütüphane bu nesnenin ADRESİNİ saklıyor (smtp->_session_cfg).
  // Yerel değişken olsaydı fonksiyon dönünce asılı işaretçi kalırdı.
  static ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = ayar.gondericiMail;
  session.login.password = ayar.uygulamaSifresi;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "İklim Kontrol Cihazı";
  message.sender.email = ayar.gondericiMail;
  message.addRecipient("Yönetici", ayar.aliciMail);
  message.subject = "ACİL: Fungal Hastalık Riski Tespit Edildi!";
  message.text.charSet = "utf-8";  // Türkçe karakterler bozuk gitmesin

  String mesajIcerigi = "Dikkat!\n\nBitki büyütme odasında yoğuşma ve mantar riski tespit edildi.\n\n";
  mesajIcerigi += "Mevcut Sıcaklık: " + Sayi(sicaklik) + " °C\n";
  mesajIcerigi += "Mevcut Nem: % " + Sayi(nem) + "\n";
  mesajIcerigi += "Çiğ Noktası: " + Sayi(cigNoktasi) + " °C\n\n";
  if (kontrolYedekSensorde) {
    mesajIcerigi += "Not: Kanopi sensörü (HTU21D) arızalı; değerler BME280'den tahmin edildi.\n\n";
  }
  mesajIcerigi += "Sıcaklık ve çiğ noktası arasındaki fark 2 derecenin altına düştü. Lütfen havalandırmayı veya nem alma cihazını kontrol edin.";

  message.text.content = mesajIcerigi;

  Serial.println(F("Uyari maili gonderiliyor..."));
  if (!smtp.connect(&session)) {
    smtp.closeSession();
    return false;
  }

  bool ok = MailClient.sendMail(&smtp, &message);
  if (!ok) {
    Serial.println("Mail gonderilemedi: " + smtp.errorReason());
  } else {
    Serial.println(F("Uyari maili basariyla gonderildi!"));
  }
  // TLS oturumu kapatılmazsa ~20 KB heap kalıcı olarak tutulur ve ikinci mail
  // bellek yetersizliğinden hiç gitmez.
  smtp.closeSession();
  return ok;
}

// ==============================================================
//          TERMAL GRADYAN (T1-T2) UYARI E-POSTASI
// ==============================================================
bool GradyanUyariMailiAt(float t1, float t2, float fark) {
  if (!mailGonderilebilirMi(F("Termal gradyan uyarisi"))) return false;

  static ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = ayar.gondericiMail;
  session.login.password = ayar.uygulamaSifresi;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "İklim Kontrol Cihazı";
  message.sender.email = ayar.gondericiMail;
  message.addRecipient("Yönetici", ayar.aliciMail);
  message.subject = "UYARI: Termal Gradyan Anomalisi (T1-T2)";
  message.text.charSet = "utf-8";

  String mesajIcerigi = "Dikkat!\n\nKanopi (aydinlatmali bolge) ile golge bolge arasindaki sicaklik farki anormal.\n\n";
  mesajIcerigi += "Kanopi Sicakligi (T1 / HTU21D): " + Sayi(t1) + " °C\n";
  mesajIcerigi += "Golge Bolge Sicakligi (T2 / BME280): " + Sayi(t2) + " °C\n";
  mesajIcerigi += "Fark (T1-T2): " + Sayi(fark) + " °C\n\n";
  if (fark < 0) {
    mesajIcerigi += "Aydinlatma acikken golge bolge kanopiden sicak gorunuyor. Olasi sensor konumu veya hava akisi anomalisi; sensor yerlesimini kontrol edin.";
  } else {
    mesajIcerigi += "Kanopi-golge sicaklik farki ust esigi asti. Asiri LED termal yuku veya yetersiz hava sirkulasyonu olabilir; havalandirmayi kontrol edin.";
  }

  message.text.content = mesajIcerigi;

  Serial.println(F("Termal gradyan uyari maili gonderiliyor..."));
  if (!smtp.connect(&session)) {
    smtp.closeSession();
    return false;
  }

  bool ok = MailClient.sendMail(&smtp, &message);
  if (!ok) {
    Serial.println("Gradyan maili gonderilemedi: " + smtp.errorReason());
  } else {
    Serial.println(F("Gradyan uyari maili gonderildi!"));
  }
  smtp.closeSession();
  return ok;
}

// ==============================================================
//     V4.1: ÇİFT SENSÖR ARIZASI E-POSTASI (EYLEYİCİLER KAPATILDI)
// ==============================================================
bool SensorArizaMailiAt() {
  if (!mailGonderilebilirMi(F("Sensor ariza uyarisi"))) return false;

  static ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = ayar.gondericiMail;
  session.login.password = ayar.uygulamaSifresi;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "İklim Kontrol Cihazı";
  message.sender.email = ayar.gondericiMail;
  message.addRecipient("Yönetici", ayar.aliciMail);
  message.subject = "ACİL: Sensör Arızası - Isıtıcı ve Nem Cihazları Kapatıldı";
  message.text.charSet = "utf-8";

  String mesajIcerigi = "Dikkat!\n\nHTU21D (kanopi) ve BME280 (gölge) sensörlerinin ikisinden de geçerli ölçüm alınamıyor.\n\n";
  mesajIcerigi += "Güvenlik için ısıtıcı, nemlendirici ve nem alma cihazı KAPATILDI. Aydınlatma zaman çizelgesine göre çalışmaya devam ediyor.\n\n";
  mesajIcerigi += "Olası neden: I2C kablo bağlantısı (SDA/SCL), sensör besleme hattı veya ortak konnektör. ";
  mesajIcerigi += "Sensörler yeniden okunabildiğinde kontrol kendiliğinden devreye girer.";
  message.text.content = mesajIcerigi;

  Serial.println(F("Sensor ariza maili gonderiliyor..."));
  if (!smtp.connect(&session)) {
    smtp.closeSession();
    return false;
  }

  bool ok = MailClient.sendMail(&smtp, &message);
  if (!ok) {
    Serial.println("Sensor ariza maili gonderilemedi: " + smtp.errorReason());
  } else {
    Serial.println(F("Sensor ariza maili gonderildi!"));
  }
  smtp.closeSession();
  return ok;
}

// ==============================================================
//                    GÜNLÜK RAPOR E-POSTASI
// ==============================================================
bool GunlukRaporMailiAt(float sicaklik, float nem, float basinc, int isikYuzdesi) {
  if (!mailGonderilebilirMi(F("Gunluk rapor"))) return false;

  static ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = ayar.gondericiMail;
  session.login.password = ayar.uygulamaSifresi;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "İklim Kontrol Cihazı";
  message.sender.email = ayar.gondericiMail;
  message.addRecipient("Yönetici", ayar.aliciMail);
  message.subject = "BİLGİ: Günlük Sistem Durum Raporu";
  message.text.charSet = "utf-8";

  String mesajIcerigi = "Merhaba!\n\nSistem sorunsuz çalışmaya devam ediyor. İşte güncel durum raporu:\n\n";
  mesajIcerigi += "Ortam Sıcaklığı: " + Sayi(sicaklik) + " °C\n";
  mesajIcerigi += "Ortam Nemi: % " + Sayi(nem) + "\n";
  mesajIcerigi += "Hava Basıncı: " + Sayi(basinc) + " hPa\n";
  mesajIcerigi += "Işık Seviyesi: % " + String(isikYuzdesi) + "\n\n";
  // V4.1: Rapor, sensör arızası varken "her şey kontrol altında" dememeli
  if (sensorArizaRiski) {
    mesajIcerigi += "DİKKAT: En az bir sensör arızalı veya geçersiz değer okuyor";
    if (kontrolYedekSensorde) mesajIcerigi += " (kanopi değerleri BME280'den tahmin ediliyor)";
    mesajIcerigi += ". Sensör bağlantılarını kontrol edin.";
  } else {
    mesajIcerigi += "Bitki büyütme odasında her şey kontrol altında. İyi çalışmalar dileriz.";
  }

  message.text.content = mesajIcerigi;

  Serial.println(F("Gunluk rapor maili gonderiliyor..."));
  if (!smtp.connect(&session)) {
    smtp.closeSession();
    return false;
  }

  bool ok = MailClient.sendMail(&smtp, &message);
  if (ok) {
    Serial.println(F("Gunluk rapor basariyla gonderildi!"));
  } else {
    Serial.println("Rapor gonderilemedi: " + smtp.errorReason());
  }
  smtp.closeSession();
  return ok;
}

// ==============================================================
//   V4.3: THINGSPEAK UZERINDEN IMZALI UZAKTAN AYAR (KOMUT KANALI)
// ==============================================================
// Akis: uygulama -> ThingSpeak "Komut" kanali field1 -> cihaz 2 dk'da bir son 5 kaydi okur.
// Komut bicimi (tek alan, <= 250 karakter):
//   v1|<cihazId>|<sira>|<sonKullanmaUTC>|<k=v,k=v,...>|<HMAC-SHA256 hex>
// Imza, son '|' isaretine kadar olan metnin HMAC-SHA256'sidir. Anahtar 32 bayt, yalnizca yerel
// agda (/api/uzak-eslestir, oturum + anahtar denetimli) uretilip uygulamaya verilir; internete
// hic cikmaz. ThingSpeak Write Key sizsa bile gecerli imza uretilemez.
// Korumalar: imza (sabit zamanli karsilastirma), sira numarasi (> son uygulanan; tekrar
// gondermeye karsi, EEPROM'da kalici), son kullanma (UTC, en fazla 20 dk ileri; saat gecersizse
// komut reddedilir), cihaz kimligi, yalnizca otomasyon alanlari (SayisalAyarlariUygula sinirlari).
// Ag/sifre/API anahtari/e-posta uzaktan DEGISTIRILEMEZ.
// (zamanlama sabitleri ve durum degiskenleri UZAK_ADRESI tanimiyla birlikte dosyanin basinda)

// Kisa alan adi -> SayisalAyarlariUygula'daki uzun ad. Komut alani 255 karaktere sigsin diye kisa.
static const char* const KOMUT_KISA[KOMUT_MAKS_ALAN] = { "tg", "tn", "th", "ng", "nn", "nh", "sm", "gb", "gs", "le", "lh", "ge" };
static const char* const KOMUT_UZUN[KOMUT_MAKS_ALAN] = {
  "sicaklikHedefGunduz", "sicaklikHedefGece", "sicaklikHisterezis",
  "nemHedefGunduz", "nemHedefGece", "nemHisterezis", "seraModu",
  "gunduzBaslamaSaati", "geceBaslamaSaati", "ldrEsik", "ldrHisterezis", "termalGradyanEsik" };
static long komutDeger[KOMUT_MAKS_ALAN];
static bool komutVar[KOMUT_MAKS_ALAN];

String CihazKimligi() {
  char b[9];
  snprintf(b, sizeof(b), "%08X", (unsigned)ESP.getChipId());
  return String(b);
}

static bool UzakKomutKaynagi(const char* ad, long& deger) {
  for (uint8_t i = 0; i < KOMUT_MAKS_ALAN; i++) {
    if (komutVar[i] && strcmp(ad, KOMUT_UZUN[i]) == 0) { deger = komutDeger[i]; return true; }
  }
  return false;
}

static int HexDeger(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// "k=v,k=v" -> komutDeger/komutVar. Bilinmeyen alan, tekrar eden alan veya sayi olmayan deger
// varsa TUM komut reddedilir (kismi uygulama yok).
static bool KomutYukunuAyristir(const String& yuk) {
  for (uint8_t i = 0; i < KOMUT_MAKS_ALAN; i++) komutVar[i] = false;
  if (yuk.length() == 0) return false;
  int bas = 0;
  while (bas < (int)yuk.length()) {
    int virgul = yuk.indexOf(',', bas);
    if (virgul < 0) virgul = yuk.length();
    String parca = yuk.substring(bas, virgul);
    int esit = parca.indexOf('=');
    if (esit <= 0 || esit == (int)parca.length() - 1) return false;
    String k = parca.substring(0, esit), v = parca.substring(esit + 1);
    for (unsigned int j = 0; j < v.length(); j++) {
      if (!(isdigit((unsigned char)v[j]) || (j == 0 && v[j] == '-'))) return false;
    }
    if (v.length() > 4) return false;
    bool bulundu = false;
    for (uint8_t i = 0; i < KOMUT_MAKS_ALAN; i++) {
      if (k == KOMUT_KISA[i]) {
        if (komutVar[i]) return false;  // ayni alan iki kez
        komutVar[i] = true;
        komutDeger[i] = v.toInt();
        bulundu = true;
        break;
      }
    }
    if (!bulundu) return false;
    bas = virgul + 1;
  }
  return true;
}

// Donus: 0 = bu cihaz icin degil / zaten islenmis (sessizce gec), 1 = uygulandi, 2 = reddedildi
// V4.4 bicimi: v2|cihazId|yuva|sira|sonKullanmaUTC|k=v,...|imza  (p[0..5] = alti '|' konumu)
static uint8_t KomutIsle(const String& komut) {
  if (komut.length() < 10 || komut.length() > 250) return 0;
  int p[6];
  int bas = 0;
  for (uint8_t i = 0; i < 6; i++) {
    p[i] = komut.indexOf('|', bas);
    if (p[i] < 0) return 0;
    bas = p[i] + 1;
  }
  if (komut.indexOf('|', p[5] + 1) >= 0) return 0;
  if (komut.substring(0, p[0]) != "v2") return 0;
  if (komut.substring(p[0] + 1, p[1]) != CihazKimligi()) return 0;  // baska odanin komutu
  long yuvaNo = komut.substring(p[1] + 1, p[2]).toInt();
  if (yuvaNo < 1 || yuvaNo > UZAK_TELEFON_MAKS) return 0;
  UzakTelefon& t = uzak.tel[yuvaNo - 1];
  uint32_t sira = strtoul(komut.substring(p[2] + 1, p[3]).c_str(), nullptr, 10);
  if (sira == 0) return 0;
  if (!t.dolu) {
    // Bu yuva silinmis: telefona "yeniden eslestir" denebilsin diye bildirilir, hicbir sey uygulanmaz
    sonKomutTel = (uint8_t)yuvaNo; sonKomutSira = sira; sonKomutSonuc = "eslesme";
    return 2;
  }
  if (sira <= t.sonSira) return 0;  // bu telefonun eski / zaten uygulanmis komutu (her turda yeniden okunur)

  sonKomutTel = (uint8_t)yuvaNo;
  sonKomutSira = sira;
  // Imza: 64 hex = 32 bayt
  String imzaHex = komut.substring(p[5] + 1);
  if (imzaHex.length() != 64) { sonKomutSonuc = "bicim"; return 2; }
  uint8_t gelen[32], hesap[32];
  for (uint8_t i = 0; i < 32; i++) {
    int y = HexDeger(imzaHex[2 * i]), d = HexDeger(imzaHex[2 * i + 1]);
    if (y < 0 || d < 0) { sonKomutSonuc = "bicim"; return 2; }
    gelen[i] = (uint8_t)((y << 4) | d);
  }
  String mesaj = komut.substring(0, p[5]);
  experimental::crypto::SHA256::hmac(mesaj.c_str(), mesaj.length(), t.gizli, sizeof(t.gizli), hesap, sizeof(hesap));
  uint8_t fark = 0;
  for (uint8_t i = 0; i < 32; i++) fark |= (uint8_t)(gelen[i] ^ hesap[i]);  // sabit zamanli
  if (fark != 0) {
    Serial.println(F("UZAK KOMUT REDDEDILDI: imza gecersiz."));
    sonKomutSonuc = "imza";
    return 2;
  }

  // Son kullanma (UTC). Saat gecersizse sure denetlenemez -> guvenlik geregi red.
  if (!saatGecerli) { sonKomutSonuc = "saat"; return 2; }
  if (UzakSuresiDoldu(t)) {
    // V4.5: ogretmenin belirledigi eslesme suresi bitti (imza dogru olsa da komut uygulanmaz)
    Serial.printf("UZAK KOMUT REDDEDILDI: telefon %ld (%s) eslesme suresi dolmus.\n", yuvaNo, t.ad);
    sonKomutSonuc = "bitti";
    return 2;
  }
  uint32_t simdiUtc = now.unixtime() - SAAT_DILIMI_SN;
  uint32_t son = strtoul(komut.substring(p[3] + 1, p[4]).c_str(), nullptr, 10);
  if (son < simdiUtc || son - simdiUtc > KOMUT_MAKS_ILERI_SN) {
    Serial.println(F("UZAK KOMUT REDDEDILDI: suresi dolmus veya gecersiz zaman."));
    sonKomutSonuc = "sure";
    return 2;
  }

  if (!KomutYukunuAyristir(komut.substring(p[4] + 1, p[5]))) { sonKomutSonuc = "alan"; return 2; }

  SayisalAyarlariUygula(UzakKomutKaynagi);
  AyarlariDogrula();
  EepromYaz();
  t.sonSira = sira;
  UzakYaz();
  sonKomutSonuc = "ack";
  Serial.printf("UZAK KOMUT UYGULANDI: telefon %ld (%s), sira=%lu\n", yuvaNo, t.ad, (unsigned long)sira);
  return 1;
}

// Komut kanalinin son KOMUT_OKUMA_SAYISI kaydini okur (HTTP/1.0: parcali aktarim yok). Bloklama en fazla ~5 sn.
void UzakKomutlariKontrolEt() {
  if (UzakTelefonSayisi() == 0 || uzak.komutKanali == 0) return;
  if (KomutKanaliVeriKanaliMi(uzak.komutKanali)) {  // V4.7.1: veri kanalinda komut yok, bosuna HTTP istegi yapilmaz
    komutArtArdaHata = 0;  // V4.7.6: okuma yapilmiyor; eski hata sayaci gecersiz
    return;
  }
  if (ayar.apMode || WiFi.status() != WL_CONNECTED) return;

  WiFiClient istemci;
  istemci.setTimeout(4000);
  if (!istemci.connect("api.thingspeak.com", 80)) {
    Serial.println(F("Komut kanali: sunucuya baglanilamadi."));
    if (komutArtArdaHata < 255) komutArtArdaHata++;  // V4.7.6: hizli modda geri cekilme icin sayilir
    return;
  }
  String yol = "/channels/" + String(uzak.komutKanali) + "/fields/1.json?results=" + String(KOMUT_OKUMA_SAYISI);
  if (strlen(uzak.komutOkumaAnahtari) > 0) yol += "&api_key=" + String(uzak.komutOkumaAnahtari);
  istemci.print(String("GET ") + yol + " HTTP/1.0\r\nHost: api.thingspeak.com\r\nConnection: close\r\n\r\n");

  // V4.7: Yanit akarken islenir: durum satiri denetlenir, basliklar ve kanal bilgisi atlanir, yalnizca
  // "feeds" dizisi biriktirilir. Eskiden tum yanit 6000 bayta kadar biriktiriliyordu; kanal aciklamasi
  // uzunsa dizinin sonundaki EN YENI komutlar kesilip hic islenmiyordu. " 200 " de govde dahil her
  // yerde araniyordu; artik yalnizca durum satirinda.
  String yanit;
  yanit.reserve(1024);
  bool durumOkundu = false, durumTamam = false, feedsBulundu = false;
  unsigned long bas = millis();
  while ((istemci.connected() || istemci.available()) && millis() - bas < 5000) {
    while (istemci.available()) {
      char c = (char)istemci.read();
      if (feedsBulundu) {
        if (yanit.length() < 6000) yanit += c;
        continue;
      }
      yanit += c;
      if (!durumOkundu) {
        if (c == '\n' || yanit.length() > 200) {
          durumOkundu = true;
          durumTamam = c == '\n' && yanit.indexOf(" 200 ") >= 0;
          if (!durumTamam) break;
          yanit = "";
        }
        continue;
      }
      if (yanit.endsWith("\"feeds\":")) {
        feedsBulundu = true;
        yanit = "";
      } else if (yanit.length() > 64) {
        yanit.remove(0, yanit.length() - 16);  // isaret parcalar arasinda bolunebilir: son 16 bayt korunur
      }
    }
    if (durumOkundu && !durumTamam) break;
    delay(1);
  }
  istemci.stop();

  if (!durumTamam) {
    Serial.println(F("Komut kanali: HTTP 200 alinamadi (kanal no / read key?)."));
    if (komutArtArdaHata < 255) komutArtArdaHata++;  // V4.7.6
    return;
  }
  komutArtArdaHata = 0;  // V4.7.6: HTTP 200 alindi; hizli araliklara donulebilir
  if (!feedsBulundu) return;

  // ThingSpeak kayitlari eskiden yeniye siralar; sira numarasi denetimi sirayla uygular.
  // V4.7: bu turda sonuc ureten her komut "|ack:<yuva>-<sira>" / "|red:<yuva>-<sira>:<sebep>" olarak
  // biriktirilir (en fazla KOMUT_OKUMA_SAYISI kayit -> durum alaninin 255 karakter sinirinin altinda).
  String yeniSonuc;
  const char* anahtar = "\"field1\":\"";
  int i = yanit.indexOf(anahtar);
  while (i >= 0) {
    int b = i + strlen(anahtar);
    int s = yanit.indexOf('"', b);
    if (s < 0) break;
    if (KomutIsle(yanit.substring(b, s)) != 0) {
      yeniSonuc += strcmp(sonKomutSonuc, "ack") == 0 ? F("|ack:") : F("|red:");
      yeniSonuc += String(sonKomutTel) + "-" + String(sonKomutSira);
      if (strcmp(sonKomutSonuc, "ack") != 0) {
        yeniSonuc += ':';
        yeniSonuc += sonKomutSonuc;
      }
    }
    i = yanit.indexOf(anahtar, s);
  }
  // Reddedilen komut kanalda durdukca ayni sonuc her turda yeniden uretilir. Yalnizca YENI bir sonuc
  // metni degistirir ve gonderimi one alir; aksi halde kanala her 2 dk'da fazladan kayit yazilir ve
  // bir onceki turun onayi (ack) uygulama gormeden durum alanindan silinirdi.
  if (UzakSonucYeniMi(yeniSonuc, uzakSonucMetni)) {
    uzakSonucMetni = yeniSonuc;
    uzakSonucGonderilecek = true;
  }
}

// V4.7: "yeni" icinde "eski"de bulunmayan en az bir "|..." sonucu var mi?
static bool UzakSonucYeniMi(const String& yeni, const String& eski) {
  int bas = 0;
  while (bas < (int)yeni.length()) {
    int son = yeni.indexOf('|', bas + 1);
    if (son < 0) son = yeni.length();
    String parca = yeni.substring(bas, son);
    if (eski.indexOf(parca + "|") < 0 && !eski.endsWith(parca)) return true;
    bas = son;
  }
  return false;
}

// V4.7: Silinen yuvanin (telNo; 0 = tumu) bekleyen sonuclarini durum metninden cikarir
static void UzakSonucTemizle(uint8_t telNo) {
  if (telNo == 0) {
    uzakSonucMetni = "";
    uzakSonucGonderilecek = false;
    return;
  }
  String kalan;
  String ack = "ack:" + String(telNo) + "-", red = "red:" + String(telNo) + "-";
  int bas = 0;
  while (bas < (int)uzakSonucMetni.length()) {
    int son = uzakSonucMetni.indexOf('|', bas + 1);
    if (son < 0) son = uzakSonucMetni.length();
    String parca = uzakSonucMetni.substring(bas, son);  // "|ack:1-5" bicimi
    if (!parca.startsWith("|" + ack) && !parca.startsWith("|" + red)) kalan += parca;
    bas = son;
  }
  uzakSonucMetni = kalan;
}

// V4.7.1: Komut kanali, ThingSpeak veri kanaliyla (ayar.tsChannelid) ayni mi? Ayni ise cihaz komutlari
// sicaklik kayitlari arasinda arar ve uzaktan ayar hic calismaz. Veri kanali girilmemisse (0) denetlenemez.
static bool KomutKanaliVeriKanaliMi(uint32_t kanal) {
  return kanal != 0 && ayar.tsChannelid != 0 && kanal == ayar.tsChannelid;
}

// V4.7: Uygulamanin Kurulum Kimligi: 16 hex (telefon) veya "W" + 15 hex (tarayici). Gecersizse false.
static bool SahipKimligiAyristir(const String& s, char* hedef) {
  if (s.length() != UZAK_SAHIP_UZUNLUK) return false;
  for (uint8_t i = 0; i < UZAK_SAHIP_UZUNLUK; i++) {
    char c = (char)toupper((unsigned char)s[i]);
    bool hex = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
    if (!hex && !(i == 0 && c == 'W')) return false;
    hedef[i] = c;
  }
  return true;
}

// V4.7: Yeniden eslesmede yuva yalnizca sahibine verilir. Eskiden "tel" gonderen her istek o yuvayi
// aliyordu: suresi dolan yuva baska telefona verildikten sonra eski telefon yeniden eslesince yeni
// sahibinin anahtari eziliyor, o telefonun komutlari "imza" ile reddediliyordu.
// Sahibi bilinmeyen (V4.6 ve oncesinde eslesmis) yuvada yalnizca ayni ad kabul edilir.
static bool UzakYuvaSahibiMi(const UzakTelefon& t, const char* sahip, const String& ad) {
  bool kayitliSahipVar = false;
  for (uint8_t i = 0; i < UZAK_SAHIP_UZUNLUK; i++) {
    if (t.sahip[i] != '\0') { kayitliSahipVar = true; break; }
  }
  if (kayitliSahipVar) return sahip != nullptr && memcmp(t.sahip, sahip, UZAK_SAHIP_UZUNLUK) == 0;
  char adKopya[sizeof(t.ad)];
  Utf8Kopyala(adKopya, sizeof(adKopya), ad);
  return adKopya[0] != '\0' && strcmp(adKopya, t.ad) == 0;
}

// --- Eslestirme: yerel agdan, oturum + anahtar denetimli ---
void HandleApiUzakEslestir() {
  if (!ApiYetkiliMi()) return;
  // V4.7: istegi yapan telefonun kendi yuvasi (varsa) kanal denetiminden ONCE belirlenir
  char sahip[UZAK_SAHIP_UZUNLUK];
  bool sahipVar = SahipKimligiAyristir(server.arg("sahip"), sahip);
  String ad = server.arg("ad");
  ad.trim();
  int sahipYuva = -1;
  if (server.hasArg("tel")) {
    long n = server.arg("tel").toInt();
    if (n >= 1 && n <= UZAK_TELEFON_MAKS && uzak.tel[n - 1].dolu
        && UzakYuvaSahibiMi(uzak.tel[n - 1], sahipVar ? sahip : nullptr, ad)) sahipYuva = (int)n - 1;
  }
  if (sahipYuva < 0 && sahipVar) {
    // Uygulama verisi silinip "tel" kaybolduysa ayni kimligin yuvasi bulunur (yeni yuva harcanmaz)
    for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
      if (uzak.tel[i].dolu && memcmp(uzak.tel[i].sahip, sahip, UZAK_SAHIP_UZUNLUK) == 0) { sahipYuva = i; break; }
    }
  }
  if (server.hasArg("kanal")) {
    long k = server.arg("kanal").toInt();
    if (k < 0) k = 0;
    // V4.7.1: telefonun gonderdigi kanal cihazin veri kanaliysa eslestirme yapilmaz (komutlar hic okunamazdi)
    if (KomutKanaliVeriKanaliMi((uint32_t)k)) {
      String g = F("{\"ok\":false,\"hata\":\"kanal_veri\",\"kanal\":");
      g += String(ayar.tsChannelid);
      g += '}';
      ApiYanit(409, g);
      return;
    }
    // V4.5.1: Komut kanali TUM telefonlarin ortak ayaridir. Baska telefonlar eslesmisken farkli kanal
    // gonderen telefon onu ezemez (yanlis girilen kanal herkesin uzaktan ayarini sessizce bozuyordu).
    // Degistirmek gerekirse web sayfasindaki "Uzaktan Erisim" bolumu kullanilir.
    // V4.7.1: Cihazdaki kanal veri kanaliysa kesin yanlistir ve hicbir telefon icin calismaz; bu koruma
    // ona uygulanmaz, eslestirme duzeltebilir (eskiden hatayi telefondan duzeltmek mumkun degildi).
    uint8_t digerleri = 0;
    for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
      if (uzak.tel[i].dolu && (int)i != sahipYuva) digerleri++;  // V4.7: "tel" degil dogrulanmis yuva
    }
    if (digerleri > 0 && uzak.komutKanali != 0 && !KomutKanaliVeriKanaliMi(uzak.komutKanali)
        && (uint32_t)k != uzak.komutKanali) {
      String g = F("{\"ok\":false,\"hata\":\"kanal\",\"kanal\":");
      g += String(uzak.komutKanali);
      g += '}';
      ApiYanit(409, g);
      return;
    }
    uzak.komutKanali = (uint32_t)k;
  }
  if (server.hasArg("okumaAnahtari")) {
    String a = server.arg("okumaAnahtari");
    a.trim();
    a.toCharArray(uzak.komutOkumaAnahtari, sizeof(uzak.komutOkumaAnahtari));
  }
  // V4.4: Ayni telefon yeniden eslesiyorsa (PIN unutuldu vb.) kendi yuvasi kullanilir;
  // aksi halde ilk bos yuva. Bos yuva yoksa reddedilir: baska telefonun anahtari ASLA ezilmez
  // (ezmek icin once web sayfasindan veya o telefondan silinmeli).
  // V4.7: "kendi yuvasi" artik sahiplik denetiminden gecmis yuvadir (sahipYuva, yukarida).
  int yuva = sahipYuva;
  if (yuva < 0) {
    for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
      if (!uzak.tel[i].dolu) { yuva = i; break; }
    }
  }
  if (yuva < 0) {
    // V4.5: bos yuva yoksa suresi dolmus en eski sureli yuva yeniden kullanilir
    for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) {
      if (UzakSuresiDoldu(uzak.tel[i]) && (yuva < 0 || uzak.tel[i].bitisUtc < uzak.tel[yuva].bitisUtc)) yuva = i;
    }
  }
  if (yuva < 0) {
    ApiHata(409, F("dolu"));
    return;
  }
  // V4.5: sureDk > 0 ise sureli eslesme; bitis CIHAZIN saatiyle hesaplanir
  long sureDk = server.arg("sureDk").toInt();
  if (sureDk < 0) sureDk = 0;
  if ((unsigned long)sureDk > UZAK_SURE_MAKS_DK) sureDk = UZAK_SURE_MAKS_DK;
  if (sureDk > 0 && UzakSimdiUtc() == 0) {
    ApiHata(409, F("saat"));  // saat bilinmeden sureli eslesme yapilamaz
    return;
  }
  UzakTelefon& t = uzak.tel[yuva];
  if (ad.length() == 0) ad = "Telefon " + String(yuva + 1);
  Utf8Kopyala(t.ad, sizeof(t.ad), ad);
  for (uint8_t i = 0; i < sizeof(t.gizli); i += 4) {
    uint32_t r = ESP.random();  // donanim RNG
    memcpy(&t.gizli[i], &r, 4);
  }
  t.dolu = 1;
  t.sonSira = 0;  // yeni anahtarla eski imzalar zaten gecersiz
  t.bitisUtc = sureDk > 0 ? UzakSimdiUtc() + (uint32_t)sureDk * 60UL : 0;
  // V4.7: yuva sahibi (eski uygulama kimlik gondermezse bilinmiyor olarak kalir)
  if (sahipVar) memcpy(t.sahip, sahip, UZAK_SAHIP_UZUNLUK);
  else memset(t.sahip, 0, UZAK_SAHIP_UZUNLUK);
  UzakYaz();
  sonKomutTel = 0;
  sonKomutSira = 0;
  sonKomutSonuc = "";
  UzakSonucTemizle(yuva + 1);  // V4.7: yalnizca bu yuvanin eski sonuclari (diger telefonlarin onayi kalir)
  Serial.printf("Uzaktan erisim: telefon %d (%s) eslestirildi.\n", yuva + 1, t.ad);

  String g = F("{\"ok\":true,\"cihazId\":\"");
  g += CihazKimligi();
  g += F("\",\"tel\":");
  g += String(yuva + 1);
  g += F(",\"sonSira\":0,\"maks\":");
  g += String(UZAK_TELEFON_MAKS);
  g += F(",\"bitisUtc\":");
  g += String(t.bitisUtc);
  g += F(",\"utc\":");
  g += String(UzakSimdiUtc());
  g += F(",\"kanal\":");
  g += String(uzak.komutKanali);
  g += F(",\"anahtar\":\"");
  static const char hex[] = "0123456789abcdef";
  for (uint8_t i = 0; i < sizeof(t.gizli); i++) {
    g += hex[t.gizli[i] >> 4];
    g += hex[t.gizli[i] & 0x0F];
  }
  g += F("\"}");
  ApiYanit(200, g);
}

// V4.4: Uygulamanin kendi yuvasini silmesi (yerel ag, oturum + anahtar denetimli)
void HandleApiUzakSil() {
  if (!ApiYetkiliMi()) return;
  long n = server.arg("tel").toInt();
  if (n < 1 || n > UZAK_TELEFON_MAKS) { ApiHata(400, F("yuva")); return; }
  UzakTelefonSil((uint8_t)(n - 1));
  ApiYanit(200, F("{\"ok\":true}"));
}

void UzakTelefonSil(uint8_t yuva) {
  if (yuva >= UZAK_TELEFON_MAKS) return;
  memset(&uzak.tel[yuva], 0, sizeof(uzak.tel[yuva]));
  UzakYaz();
  if (sonKomutTel == yuva + 1) { sonKomutTel = 0; sonKomutSira = 0; sonKomutSonuc = ""; }
  UzakSonucTemizle(yuva + 1);  // V4.7
  Serial.printf("Uzaktan erisim: telefon %d silindi (komutlari artik gecersiz).\n", yuva + 1);
}

void UzakErisimiSifirla() {
  for (uint8_t i = 0; i < UZAK_TELEFON_MAKS; i++) memset(&uzak.tel[i], 0, sizeof(uzak.tel[i]));
  UzakYaz();
  sonKomutTel = 0;
  sonKomutSira = 0;
  sonKomutSonuc = "";
  UzakSonucTemizle(0);  // V4.7
  Serial.println(F("Uzaktan erisim sifirlandi (tum telefonlarin komutlari artik gecersiz)."));
}

// UTF-8 karakteri ortadan bolmeden en fazla (boyut-1) bayt kopyalar; kontrol karakterleri atilir.
void Utf8Kopyala(char* hedef, size_t boyut, const String& kaynak) {
  String s;
  for (unsigned int i = 0; i < kaynak.length(); i++) {
    uint8_t c = (uint8_t)kaynak[i];
    if (c >= 0x20 && c != 0x7F) s += (char)c;
  }
  size_t n = s.length();
  if (n > boyut - 1) {
    n = boyut - 1;
    while (n > 0 && (((uint8_t)s[n]) & 0xC0) == 0x80) n--;  // yarim kalan cok baytli karakteri at
  }
  memcpy(hedef, s.c_str(), n);
  hedef[n] = '\0';
}
