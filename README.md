# Pengukur Gaya Tekan — FSR402 + OLED SSD1306 + ESP32

Tidak tahu seberapa kuat tekanan jarimu? Alat kecil ini mengukurnya.
Sensor FSR402 berubah hambatannya saat ditekan; ESP32 membaca tegangan
lewat ADC, menghitung gaya tekan, dan menampilkannya di layar OLED
dalam gram dan Newton — lengkap dengan bar gaya dan LED yang menyala
saat tekanan melewati 200 gram.

Video penjelasan (60 detik):
https://www.youtube.com/shorts/MNHXiepVUII

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| FSR402 | Sensor gaya tekan (resistif) |
| Resistor 10 kΩ | Pembagi tegangan FSR402 |
| OLED SSD1306 128x64 I2C (0x3C) | Tampil gaya (gram + Newton + bar) |
| LED hijau + resistor 220 Ω | Menyala bila gaya ≥ 200 g |
| Adaptor USB 5V 2A | Catu daya |

## Wiring

| Dari | Ke |
|---|---|
| FSR402 kaki 1 | 3V3 ESP32 |
| FSR402 kaki 2 | GPIO34 (ADC) + resistor 10 kΩ ke GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| OLED VCC | 3V3 ESP32 |
| OLED GND | GND |
| LED hijau (anoda) | GPIO2 |
| LED hijau (katoda) | Resistor 220 Ω ke GND |
| Adaptor 5V | VIN ESP32 |
| Adaptor GND | GND |

## Cara kerja

FSR402 dipasang seri dengan resistor 10 kΩ sebagai pembagi tegangan:
3V3 → FSR402 → titik ADC → resistor 10 kΩ → GND. Tanpa tekanan,
hambatan FSR402 sangat besar (megaohm) sehingga tegangan di titik ADC
mendekati nol. Saat ditekan, hambatannya turun (sampai ratusan ohm pada
tekanan kuat) dan tegangan ADC naik.

ESP32 membaca ADC 10 kali lalu dirata-rata, menghitung hambatan FSR
dari tegangan terbaca, lalu memperkirakan gaya dengan pendekatan
panduan Adafruit FSR: gaya (Newton) = konduktansi (mikroSiemens) / 80,
kemudian diubah ke gram (1 N = 101,97 gram). Hasil tampil di OLED:
angka gram besar, nilai Newton, dan bar 0–1000 gram. LED hijau menyala
bila gaya mencapai 200 gram atau lebih.

Catatan: angka gaya ini pendekatan kasar (karakteristik FSR402 tidak
linier dan berubah antar unit). Untuk angka pasti, bandingkan dengan
timbangan dan sesuaikan faktor `PEMBAGI_KONDUKTANSI` di sketch.

## Konfigurasi

Semua pengaturan ada di bagian atas sketch
`PengukurGayaTekanFSR402/PengukurGayaTekanFSR402.ino`:

| Konstanta | Nilai | Keterangan |
|---|---|---|
| `PIN_FSR_ADC` | GPIO34 | Input ADC FSR402 |
| `PIN_LED` | GPIO2 | LED hijau, aktif HIGH |
| `PIN_OLED_SDA` / `PIN_OLED_SCL` | GPIO21 / GPIO22 | Bus I2C OLED |
| `ALAMAT_OLED` | 0x3C | Alamat I2C SSD1306 |
| `RESISTOR_PEMBAGI` | 10.000 Ω | Resistor ke GND |
| `JUMLAH_SAMPEL` | 10 | Sampel ADC yang dirata-rata |
| `GAYA_MAKSIMAL_GRAM` | 1000 g | Skala penuh bar di layar |
| `AMBANG_LED_GRAM` | 200 g | LED menyala di atas gaya ini |

## Hasil compile (terverifikasi)

- Board: ESP32 Dev Module (ESP32 core 4.0.0)
- Arduino CLI 1.6.0, compile 28 Nov 2026
- Sketch: 333.601 byte (25% dari 1.310.720 byte)
- RAM (global): 24.856 byte (7% dari 327.680 byte)
- Library: Adafruit_SSD1306 2.5.17, Adafruit_GFX 1.13.0,
  Adafruit_BusIO 1.17.4, Adafruit_Unified_Sensor 1.1.15
  (tersedia di folder `libraries/`)

## Skema

![Skema](schematic.png)

## Lisensi

MIT — lihat file `LICENSE`.
