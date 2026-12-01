// gunes.h - V4.8.0 gunes hesabi (gun dogumu/batimi, yukseklik, dogal isik katsayisi)
// Yalnizca standart C++ (stdint + math) kullanir; Arduino bagimliligi EKLEMEYIN.
// firmware/tests/gunes_test.sh bu dosyayi dogrudan bilgisayarda derler.
// Ayri baslik dosyasi olmasinin nedeni: Arduino IDE .ino icindeki fonksiyonlara otomatik prototip
// ekler ve prototipler struct tanimindan ONCE geldiginde derleme hatasi olur.
#ifndef GUNES_H
#define GUNES_H
#include <stdint.h>
#include <math.h>
// Yontem: NOAA gunes hesabi (kesirli yil + zaman denklemi), yaklasik +-1-2 dk dogruluk.
struct GunesSonuc {
  int gunDogumuDk;       // yerel saatle gun dogumu (dakika, 0..1439)
  int gunBatimiDk;       // yerel saatle gun batimi (dakika, 0..1439)
  float yukseklik;       // anlik gunes yukseklik acisi (derece, ufuk = 0)
  float oglenYukseklik;  // o gunun en yuksek gunes acisi (derece)
  bool gunduz;           // anlik: gun dogumu <= an < gun batimi (kutup gunlerinde gunduz/gece sabit)
  bool kutup;            // o gun gun dogumu/batimi yok
};

static int GunesYilGunu(int yil, int ay, int gun) {
  static const uint16_t kum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
  if (ay < 1) ay = 1;
  if (ay > 12) ay = 12;
  int n = (int)kum[ay - 1] + gun;
  if (ay > 2 && ((yil % 4 == 0 && yil % 100 != 0) || yil % 400 == 0)) n++;
  return n;
}

// deklinasyon (radyan) ve zaman denklemi (dakika); saatUtc: UTC saat (kesirli)
static void GunesDeklinasyon(int yilGunu, float saatUtc, float& deklinasyon, float& zamanDenklemi) {
  const float g = 2.0f * 3.14159265f / 365.0f * ((float)(yilGunu - 1) + (saatUtc - 12.0f) / 24.0f);
  zamanDenklemi = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g)
                             - 0.014615f * cosf(2.0f * g) - 0.040849f * sinf(2.0f * g));
  deklinasyon = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2.0f * g)
                + 0.000907f * sinf(2.0f * g) - 0.002697f * cosf(3.0f * g) + 0.00148f * sinf(3.0f * g);
}

static int GunesDakika1440(int d) {
  d %= 1440;
  if (d < 0) d += 1440;
  return d;
}

// enlem/boylam derece (dogu +), tzDk: yerel saatin UTC'den farki (dakika), yerelDakika: gun icindeki yerel dakika
static void GunesHesapla(float enlem, float boylam, int tzDk, int yilGunu, int yerelDakika, GunesSonuc& s) {
  const float R = 0.0174532925f;
  float decl, eq;

  // Gun dogumu/batimi: yerel ogle civarindaki deklinasyonla
  GunesDeklinasyon(yilGunu, 12.0f - (float)tzDk / 60.0f, decl, eq);
  const float c = cosf(90.833f * R) / (cosf(enlem * R) * cosf(decl)) - tanf(enlem * R) * tanf(decl);
  s.kutup = false;
  s.gunDogumuDk = 0;
  s.gunBatimiDk = 0;
  if (c > 1.0f) {            // gunes hic dogmaz (kutup gecesi)
    s.kutup = true;
    s.gunduz = false;
  } else if (c < -1.0f) {    // gunes hic batmaz
    s.kutup = true;
    s.gunduz = true;
  } else {
    const float ha = acosf(c) / R;
    const float dogUtc = 720.0f - 4.0f * (boylam + ha) - eq;
    const float batUtc = 720.0f - 4.0f * (boylam - ha) - eq;
    s.gunDogumuDk = GunesDakika1440((int)floorf(dogUtc + (float)tzDk + 0.5f));
    s.gunBatimiDk = GunesDakika1440((int)floorf(batUtc + (float)tzDk + 0.5f));
    if (s.gunDogumuDk <= s.gunBatimiDk) s.gunduz = (yerelDakika >= s.gunDogumuDk && yerelDakika < s.gunBatimiDk);
    else s.gunduz = (yerelDakika >= s.gunDogumuDk || yerelDakika < s.gunBatimiDk);
  }

  // Anlik yukseklik: o anin deklinasyonu ve gercek gunes saati
  GunesDeklinasyon(yilGunu, ((float)(yerelDakika - tzDk)) / 60.0f, decl, eq);
  const float tst = (float)yerelDakika + eq + 4.0f * boylam - (float)tzDk;  // gercek gunes saati (dk)
  const float saatAcisi = (tst / 4.0f - 180.0f) * R;
  float cosZ = sinf(enlem * R) * sinf(decl) + cosf(enlem * R) * cosf(decl) * cosf(saatAcisi);
  if (cosZ > 1.0f) cosZ = 1.0f;
  if (cosZ < -1.0f) cosZ = -1.0f;
  s.yukseklik = 90.0f - acosf(cosZ) / R;
  float fark = enlem - decl / R;
  if (fark < 0.0f) fark = -fark;
  s.oglenYukseklik = 90.0f - fark;
}

// Dogal isik egrisi katsayisi 0..1: sin(anlik yukseklik) / sin(o gunun ogle yuksekligi).
// Ufukta 0, yerel ogle vaktinde 1; boylece "ldrEsik" ogle vaktindeki aydinlik esigi olarak kalir ve
// sabah/aksam dogal olarak (beklenen) azalan isik icin takviye istenmez.
static float GunesIsikKatsayisi(const GunesSonuc& s) {
  const float R = 0.0174532925f;
  if (s.oglenYukseklik <= 0.0f || s.yukseklik <= 0.0f) return 0.0f;
  float k = sinf(s.yukseklik * R) / sinf(s.oglenYukseklik * R);
  if (k > 1.0f) k = 1.0f;
  if (k < 0.0f) k = 0.0f;
  return k;
}

#endif  // GUNES_H
