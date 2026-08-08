# Kuzey'in Ses Laboratuvarı 🎤🐧

M5Stack Core2 (AWS EduKit) için **3–6 yaş** çocuklara sesin fiziğini oyunlaştırarak
öğreten bir ses laboratuvarı. Yükseklik (ses şiddeti), perde (kalın/ince), ritim,
nefes/süreklilik ve dinleme; hepsi mikrofon + ekran + 10× SK6812 LED ile.

- **M5Unified + doğrudan M5GFX** (ek UI kütüphanesi yok), bulut yok, konuşma tanıma yok.
- Tek `320×240` `M5Canvas` geri tampon, 16 kHz / 256 örnek mikrofon.
- Saf, host-test edilebilir DSP çekirdeği (`SoundLab`).
- Sadece pozitif geri bildirim; başarısızlıkta ceza yok.

---

## Modlar

| # | Mod | Öğretir | Kullanılan sinyal | Ödül |
|---|-----|---------|-------------------|------|
| 1 | **Yüksek/Alçak** | perde (kalın/ince) | `pitchHz` / `pitchBand` (ZCR) | hedefe ulaş → yıldız |
| 2 | **Nefes Balonu** | süreklilik/nefes | `holdMs` + `stability` | balonu doldur → yıldız |
| 3 | **Ritim Ustası** | ritim/zamanlama | `onset` / `lastOnsetMs` | tam isabet → yıldız |
| 4 | **Ses Ressamı** | yaratıcılık (serbest) | `pitchBand`→renk, `level`→fırça | skorsuz; IMU salla=temizle |
| 5 | **Büyüt-Küçült** | ince ses kontrolü | `level` → Kuzey ölçeği | hedefte kal → yıldız |
| 6 | **Analiz (Lab)** | gözlem | `bands[]` equalizer + `pitchHz` | serbest ölçer |

Her modda: sol üstte geri butonu, altta canlı `scope` + `vuMeter`.
Menüde `AYAR` (ebeveyn kilidi: **basılı tut**), `DEFTER` (başarılar), `KALIB` (kalibrasyon).

---

## Kalibrasyon / Tuning tablosu

Tüm eşikler tek blokta: `src/audio.h` → `struct SoundTuning`.
Kalibrasyon ekranı `quietLevel` ve `fullScaleRms` değerlerini **çalışırken** günceller.

| Eşik | Varsayılan | Neyi etkiler | Nasıl ayarla |
|------|-----------|--------------|--------------|
| `fullScaleRms` | 1600 | RMS→`level` ölçeği ("tam seviye") | Düşür → mikrofon daha duyarlı; VU daha kolay dolar |
| `loudLevel` | 0.55 | "YUKSEK" bandı eşiği | Yüksek ortamda artır |
| `quietLevel` | 0.16 | "SESSIZ" bandı eşiği | Gürültülü odada artır (yanlış tetik azalır) |
| `clapPeak` | 5500 | alkış/vuruş tepe eşiği | Küçük eller için düşür |
| `clapRefractMs` | 220 | ard arda alkış min. aralığı | Artır → çift-sayımı önler |
| `pitchLoHz` | 320 | altı = **kalın** (band 0) | Çocuk sesine göre kaydır |
| `pitchHiHz` | 750 | üstü = **ince** (band 2) | Çocuk sesine göre kaydır |
| `pitchHystHz` | 60 | perde bandı histerezisi | Artır → band titremesi azalır |
| `pitchMinLevel` | 0.20 | altında perde ölçülmez (`pitchHz=0`) | Gürültüde artır |
| `holdBandMin` | 0.22 | "tutuluyor" sayılan en düşük seviye | Nefes oyununu kolaylaştır: düşür |
| `stabilityStdK` | 6.0 | `stability = 1 − std·K` | Artır → daha katı "sabit ses" |
| `bandHz[NB]` | 250/500/1k/2k/4k | equalizer bin merkezleri | Görsel spektrum bantları |
| `bandScale` | 2200 | bin genliği böleni (0..1 kırpma) | Düşür → çubuklar daha kolay dolar |
| `calNoiseK` | 2.5 | `quietLevel = taban + K·std` | Artır → sessizlik eşiği daha yüksek |
| `calHeadroom` | 6.0 | `fullScaleRms = taban·headroom` | Artır → yüksek ses için daha çok pay |
| `roomNoisyRms` | 900 | "gürültülü oda" etiketi eşiği | Ortama göre ayarla |

**Kalibrasyon akışı:** `SESSIZ OL` (2 sn geri sayım) → ~1.2 sn ortam ölçümü →
`quietLevel`/`fullScaleRms` otomatik ayarlanır → sonuç ("Oda: sessiz/gürültülü").

---

## Kurulum ve çalıştırma

```bash
# Cihaza derle & yükle
pio run -t upload        # env: m5stack-core2 (espressif32@^6.9.0, arduino)

# Host'ta DSP testleri (donanımsız)
g++ -std=c++17 -O2 -Wall -Wextra -I src test/test_audio.cpp src/audio.cpp -o /tmp/ta && /tmp/ta
```

`platformio.ini`: `framework = arduino`, `platform = espressif32@^6.9.0`,
`lib_deps = m5stack/M5Unified, adafruit/Adafruit NeoPixel`.

---

## Mimari

```
main.cpp        ekran durum makinesi + menü/ayar/kalibrasyon/defter + SoundGame dispatch
 └─ game.h      SoundGame arayüzü + GameCtx + ortak çizim (gameChrome/bandLabel/starCounter)
     └─ games.* 6 mod (PitchGame, BreathGame, RhythmGame, PainterGame, SizeGame, LabGame)
audio.*         SAF DSP çekirdeği (SoundLab): seviye/alkış + perde/spektrum/stability/onset/kalibrasyon
progress.*      NVS (Preferences) kalıcı yıldız + rozet + ayarlar
theme.h         8-bit palet + çizim yardımcıları
leds.*          10× SK6812 sürücüsü
kuzey.*         pixel karakter + ifadeler
reward.h        opsiyonel ödül jingle'ı (güvenli mic↔hoparlör I2S geçişi)
```

`SoundLab::process(buf, n, now_ms)` saftır (M5/Serial içermez, `now_ms` dışarıdan
enjekte edilir), böylece `test/test_audio.cpp` host'ta çalışır.
