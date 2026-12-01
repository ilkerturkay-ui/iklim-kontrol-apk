// Bilgisayarda derlenen test: GUNES-BLOK (firmware .ino icinden ayiklanir). Kullanim: firmware/tests/gunes_test.sh
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../BitkiBuyutmeV4_8_0/gunes.h"

int main(int argc, char** argv) {
  // Cikti: sehir enlem boylam yil ay gun -> gun dogumu/batimi (HH:MM, UTC+3), ogle yuksekligi
  if (argc == 6) {
    float la = atof(argv[1]), lo = atof(argv[2]);
    int y = atoi(argv[3]), m = atoi(argv[4]), d = atoi(argv[5]);
    GunesSonuc s;
    GunesHesapla(la, lo, 180, GunesYilGunu(y, m, d), 720, s);
    printf("%02d:%02d %02d:%02d %.2f\n", s.gunDogumuDk / 60, s.gunDogumuDk % 60, s.gunBatimiDk / 60, s.gunBatimiDk % 60, s.oglenYukseklik);
    return 0;
  }
  // Gun ici egri (Kirsehir, 1 Aralik): dakika, yukseklik, katsayi, gunduz
  GunesSonuc s;
  int yg = GunesYilGunu(2026, 12, 1);
  for (int dk = 0; dk < 1440; dk += 30) {
    GunesHesapla(39.14f, 34.17f, 180, yg, dk, s);
    printf("%02d:%02d elev=%6.1f k=%.2f gunduz=%d\n", dk / 60, dk % 60, s.yukseklik, GunesIsikKatsayisi(s), s.gunduz);
  }
  return 0;
}
