// Pengukur Gaya Tekan — sensor FSR402 + OLED SSD1306 + ESP32
//
// Cara kerja:
//   Sensor FSR402 adalah resistor yang hambatannya turun saat ditekan.
//   FSR dipasang seri dengan resistor 10k sebagai pembagi tegangan:
//   3V3 -> FSR402 -> titik ADC -> resistor 10k -> GND.
//   ESP32 membaca tegangan di titik ADC, menghitung hambatan FSR,
//   lalu memperkirakan gaya tekan (pendekatan panduan Adafruit FSR:
//   gaya (Newton) = konduktansi (mikroSiemens) / 80).
//   Hasil tampil di OLED 128x64 (gram + Newton + bar) dan Serial Monitor.
//
// Wiring:
//   FSR402  : kaki 1 -> 3V3, kaki 2 -> GPIO34 (ADC) + resistor 10k ke GND
//   OLED SSD1306 I2C (0x3C): SDA -> GPIO21, SCL -> GPIO22,
//             VCC -> 3V3, GND -> GND
//   LED hijau: GPIO2 -> resistor 220 ohm -> GND (menyala bila gaya >= 200 g)
//
// Library yang dipakai (sudah terinstal di ~/Arduino/libraries):
//   Adafruit_SSD1306, Adafruit_GFX, Adafruit_BusIO, Adafruit_Unified_Sensor
// Board: ESP32 Dev Module (ESP32 core 4.0.0).

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- konfigurasi pin ----------------
const int PIN_FSR_ADC = 34;    // ADC1, hanya input (tanpa pull-up/down)
const int PIN_LED = 2;         // LED hijau, aktif HIGH
const int PIN_OLED_SDA = 21;   // bus I2C OLED
const int PIN_OLED_SCL = 22;   // bus I2C OLED

// ---------------- konfigurasi layar ----------------
const int OLED_LEBAR = 128;    // lebar OLED, piksel
const int OLED_TINGGI = 64;    // tinggi OLED, piksel
const int OLED_RESET = -1;     // OLED berbagi pin reset dengan ESP32
const uint8_t ALAMAT_OLED = 0x3C;  // alamat I2C SSD1306

// ---------------- konfigurasi pengukuran ----------------
const float TEGANGAN_REFERENSI = 3.3;   // tegangan catu ADC, volt
const int ADC_MAKSIMAL = 4095;          // resolusi ADC ESP32 12 bit
const float RESISTOR_PEMBAGI = 10000.0; // resistor ke GND, ohm
const int JUMLAH_SAMPEL = 10;           // sampel ADC yang dirata-rata
const int JEDA_SAMPEL_MS = 5;           // jeda antar sampel, ms
const int JEDA_LOOP_MS = 100;           // jeda antar pembacaan, ms

// Pendekatan gaya (panduan Adafruit FSR):
//   konduktansi (mikroSiemens) = 1.000.000 / hambatan FSR (ohm)
//   gaya (Newton) = konduktansi / 80
const float PEMBAGI_KONDUKTANSI = 80.0;  // faktor pendekatan Adafruit
const float GRAM_PER_NEWTON = 101.97;    // 1 N = 101,97 gram-gaya
const float GAYA_MAKSIMAL_GRAM = 1000.0; // skala penuh bar di layar, gram
const float AMBANG_LED_GRAM = 200.0;     // LED menyala di atas gaya ini, gram
const int ADC_MINIMUM_VALID = 5;         // di bawah ini dianggap tidak ditekan

Adafruit_SSD1306 layar(OLED_LEBAR, OLED_TINGGI, &Wire, OLED_RESET);

// ---------------- baca ADC (rata-rata beberapa sampel) ----------------
int bacaAdcRataRata() {
  long total = 0;
  for (int i = 0; i < JUMLAH_SAMPEL; i++) {
    total += analogRead(PIN_FSR_ADC);
    delay(JEDA_SAMPEL_MS);
  }
  return (int)(total / JUMLAH_SAMPEL);
}

// ---------------- hitung hambatan FSR dari tegangan ADC ----------------
// Pembagi tegangan: V_adc = 3,3 V * R_pembagi / (R_fsr + R_pembagi)
// sehingga R_fsr = R_pembagi * (3,3 - V_adc) / V_adc
float hitungHambatanFsr(int nilaiAdc) {
  float teganganAdc = (float)nilaiAdc * TEGANGAN_REFERENSI / ADC_MAKSIMAL;
  if (teganganAdc <= 0.0) {
    return -1.0;  // tidak ditekan: hambatan nyaris tak terhingga
  }
  return RESISTOR_PEMBAGI * (TEGANGAN_REFERENSI - teganganAdc) / teganganAdc;
}

// ---------------- hitung gaya tekan dalam gram ----------------
float hitungGayaGram(float hambatanFsr) {
  if (hambatanFsr <= 0.0) {
    return 0.0;
  }
  float konduktansiMikroS = 1000000.0 / hambatanFsr;
  float gayaNewton = konduktansiMikroS / PEMBAGI_KONDUKTANSI;
  return gayaNewton * GRAM_PER_NEWTON;
}

// ---------------- tampilkan hasil di OLED ----------------
void tampilkanHasil(float gayaGram, float gayaNewton) {
  int lebarBar = (int)(gayaGram / GAYA_MAKSIMAL_GRAM * (OLED_LEBAR - 4));
  if (lebarBar < 0) {
    lebarBar = 0;
  }
  if (lebarBar > OLED_LEBAR - 4) {
    lebarBar = OLED_LEBAR - 4;
  }

  layar.clearDisplay();
  layar.setTextColor(SSD1306_WHITE);

  layar.setTextSize(1);
  layar.setCursor(0, 0);
  layar.print("GAYA TEKAN");

  layar.setTextSize(3);
  layar.setCursor(0, 14);
  layar.print((int)gayaGram);
  layar.setTextSize(1);
  layar.print(" g");

  layar.setTextSize(1);
  layar.setCursor(0, 42);
  layar.print(gayaNewton, 2);
  layar.print(" N");

  // Bar gaya 0-1000 g
  layar.drawRect(0, 54, OLED_LEBAR, 8, SSD1306_WHITE);
  layar.fillRect(2, 56, lebarBar, 4, SSD1306_WHITE);

  layar.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (!layar.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("OLED tidak ditemukan, periksa wiring I2C!");
    while (true) {
      delay(1000);
    }
  }
  layar.clearDisplay();
  layar.setTextSize(1);
  layar.setTextColor(SSD1306_WHITE);
  layar.setCursor(0, 20);
  layar.println("Pengukur Gaya");
  layar.println("FSR402 + OLED");
  layar.display();
  delay(1500);

  Serial.println("Pengukur gaya tekan FSR402 siap.");
}

void loop() {
  int nilaiAdc = bacaAdcRataRata();

  float gayaGram = 0.0;
  float gayaNewton = 0.0;
  if (nilaiAdc >= ADC_MINIMUM_VALID) {
    float hambatanFsr = hitungHambatanFsr(nilaiAdc);
    gayaGram = hitungGayaGram(hambatanFsr);
    gayaNewton = gayaGram / GRAM_PER_NEWTON;
  }

  digitalWrite(PIN_LED, gayaGram >= AMBANG_LED_GRAM ? HIGH : LOW);
  tampilkanHasil(gayaGram, gayaNewton);

  Serial.print("ADC=");
  Serial.print(nilaiAdc);
  Serial.print(" gaya=");
  Serial.print(gayaGram, 1);
  Serial.print(" g (");
  Serial.print(gayaNewton, 2);
  Serial.println(" N)");

  delay(JEDA_LOOP_MS);
}
