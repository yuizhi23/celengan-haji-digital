#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =======================================================
// PENGATURAN UTAMA
// true  = Mode Kalibrasi (cek sensor & ambil nilai RGB di Serial Monitor)
// false = Mode Celengan Normal (deteksi nominal + tampil di LCD)
// =======================================================
#define MODE_KALIBRASI true

// Ubah ke HIGH jika modul sensor IR kamu aktif saat HIGH
#define IR_AKTIF LOW

// Alamat I2C LCD 16x2 (jika LCD kosong, ganti 0x27 -> 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =======================================================
// PINOUT TETAP (TIDAK DIUBAH)
// =======================================================
const int PIN_IR  = 2;
const int PIN_S0  = 4;
const int PIN_S1  = 5;
const int PIN_S2  = 6;
const int PIN_S3  = 7;
const int PIN_OUT = 8;
const int PIN_BUZ = 9;

// =======================================================
// DATA TABUNGAN & PESAN LCD
// =======================================================
long totalTabungan = 0;
int indexPesan = 0;

const int JUMLAH_PESAN = 6;
const char* pesanBaris1[JUMLAH_PESAN] = {
  "Alhamdulillah",
  "Labbaikallahumma",
  "Bismillah lancar",
  "Sedikit-sedikit",
  "Allah mudahkan",
  "Istiqomah ya!"
};
const char* pesanBaris2[JUMLAH_PESAN] = {
  "Telah menabung!",
  "Labbaik...",
  "Menuju Baitullah",
  "Jadi ke Makkah!",
  "Niat suci haji",
  "Tamu Allah nanti"
};

// =======================================================
// DATA KALIBRASI WARNA UANG
// GANTI angka R, G, B di bawah ini dengan hasil dari MODE_KALIBRASI
// =======================================================
struct SampelUang {
  long nominal;
  int r;
  int g;
  int b;
};

SampelUang daftarUang[] = {
  {1000,    88,  91,  89},
  {2000,   122, 121, 113},
  {5000,   118, 123, 119},
  {10000,  108, 114, 108},
  {20000,  119, 126, 119},
  {50000,   88,  91,  88},
  {100000, 104, 108, 102}
};
const int JUMLAH_PECAHAN = sizeof(daftarUang) / sizeof(daftarUang[0]);

// Toleransi kecocokan warna (semakin kecil = semakin ketat)
// Naikkan perlahan (misal 6.0 -> 8.0) jika uang asli sering ditolak
const float BATAS_JARAK = 6.0;

// =======================================================
// FUNGSI SENSOR WARNA (TCS3200)
// =======================================================
int bacaWarna(bool s2, bool s3) {
  digitalWrite(PIN_S2, s2);
  digitalWrite(PIN_S3, s3);
  delay(15);
  pulseIn(PIN_OUT, LOW, 50000); // Buang 1 pembacaan awal agar stabil
  return pulseIn(PIN_OUT, LOW, 50000);
}

bool bacaRGB(int &r, int &g, int &b) {
  long sumR = 0, sumG = 0, sumB = 0;
  const int JUMLAH_SAMPEL = 5;

  for (int i = 0; i < JUMLAH_SAMPEL; i++) {
    int vr = bacaWarna(LOW, LOW);   // Red
    int vg = bacaWarna(HIGH, HIGH); // Green
    int vb = bacaWarna(LOW, HIGH);  // Blue

    if (vr == 0 || vg == 0 || vb == 0) {
      return false;
    }

    sumR += vr;
    sumG += vg;
    sumB += vb;
  }

  r = sumR / JUMLAH_SAMPEL;
  g = sumG / JUMLAH_SAMPEL;
  b = sumB / JUMLAH_SAMPEL;
  return true;
}

long tebakNominal(int r, int g, int b) {
  float total = r + g + b;
  if (total <= 0) return 0;

  float rn = (r * 100.0) / total;
  float gn = (g * 100.0) / total;
  float bn = (b * 100.0) / total;

  long nominalTerdekat = 0;
  float jarakTerkecil = 999999.0;

  for (int i = 0; i < JUMLAH_PECAHAN; i++) {
    float t = daftarUang[i].r + daftarUang[i].g + daftarUang[i].b;
    if (t <= 0) continue;

    float sr = (daftarUang[i].r * 100.0) / t;
    float sg = (daftarUang[i].g * 100.0) / t;
    float sb = (daftarUang[i].b * 100.0) / t;

    float dr = rn - sr;
    float dg = gn - sg;
    float db = bn - sb;
    float jarak = sqrt(dr * dr + dg * dg + db * db);

    if (jarak < jarakTerkecil) {
      jarakTerkecil = jarak;
      nominalTerdekat = daftarUang[i].nominal;
    }
  }

  Serial.print("Terdekat = Rp");
  Serial.print(nominalTerdekat);
  Serial.print(" | Jarak = ");
  Serial.println(jarakTerkecil, 2);

  if (jarakTerkecil <= BATAS_JARAK) {
    return nominalTerdekat;
  }
  return 0;
}

// =======================================================
// FUNGSI LCD & BUZZER
// =======================================================
void tampilPesanLCD(const char* baris1, const char* baris2) {
  #if !MODE_KALIBRASI
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(baris1);
    lcd.setCursor(0, 1);
    lcd.print(baris2);
  #endif
}

void tampilSaldo() {
  #if !MODE_KALIBRASI
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Tabungan Haji");
    lcd.setCursor(0, 1);
    lcd.print("Rp ");
    lcd.print(totalTabungan);
  #endif
}

void bunyiSukses() {
  tone(PIN_BUZ, 1200, 120);
  delay(150);
  tone(PIN_BUZ, 1600, 180);
  delay(200);
}

void bunyiGagal() {
  tone(PIN_BUZ, 400, 250);
  delay(280);
}

// =======================================================
// SETUP & LOOP UTAMA
// =======================================================
void setup() {
  Serial.begin(9600);

  pinMode(PIN_IR, INPUT);
  pinMode(PIN_S0, OUTPUT);
  pinMode(PIN_S1, OUTPUT);
  pinMode(PIN_S2, OUTPUT);
  pinMode(PIN_S3, OUTPUT);
  pinMode(PIN_OUT, INPUT);
  pinMode(PIN_BUZ, OUTPUT);

  // Skala frekuensi TCS3200 = 20%
  digitalWrite(PIN_S0, HIGH);
  digitalWrite(PIN_S1, LOW);

  #if MODE_KALIBRASI
    Serial.println("=========================================");
    Serial.println("      MODE KALIBRASI TCS3200 AKTIF       ");
    Serial.println("=========================================");
    Serial.println("Tahan uang 1-2 cm di depan sensor IR & TCS3200...");
  #else
    lcd.init();
    lcd.backlight();
    tampilPesanLCD("Tabungan Haji", "Bismillah...");
    delay(2000);
    tampilSaldo();
  #endif
}

void loop() {
  if (digitalRead(PIN_IR) != IR_AKTIF) {
    return;
  }

  delay(200); // Tunggu posisi uang stabil

  int r = 0, g = 0, b = 0;
  if (!bacaRGB(r, g, b)) {
    Serial.println("ERROR: Sensor warna = 0 (cek pin OE ke GND, OUT, atau kabel)");
    bunyiGagal();
    tampilPesanLCD("Cek sensor warna", "Sinyal masih 0");
    delay(1500);
    tampilSaldo();
    return;
  }

  #if MODE_KALIBRASI
    float total = r + g + b;
    Serial.print("R:"); Serial.print(r);
    Serial.print(" G:"); Serial.print(g);
    Serial.print(" B:"); Serial.print(b);
    Serial.print(" | Persen(");
    Serial.print((r * 100.0) / total, 1); Serial.print("%, ");
    Serial.print((g * 100.0) / total, 1); Serial.print("%, ");
    Serial.print((b * 100.0) / total, 1); Serial.print("%)");
    Serial.print(" -> {NOMINAL, ");
    Serial.print(r); Serial.print(", ");
    Serial.print(g); Serial.print(", ");
    Serial.print(b); Serial.println("},");

    if (abs(r - g) <= 3 && abs(g - b) <= 3) {
      Serial.println("  [!] Peringatan: R, G, B hampir sama! Cek kabel S2/S3, jarak 1-2cm, dan cahaya luar.");
    }
    bunyiSukses();
  #else
    Serial.print("R="); Serial.print(r);
    Serial.print(" G="); Serial.print(g);
    Serial.print(" B="); Serial.println(b);

    long nominal = tebakNominal(r, g, b);

    if (nominal > 0) {
      totalTabungan += nominal;
      bunyiSukses();

      tampilPesanLCD(pesanBaris1[indexPesan], pesanBaris2[indexPesan]);
      indexPesan = (indexPesan + 1) % JUMLAH_PESAN;
      delay(2200);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Masuk:");
      lcd.setCursor(0, 1);
      lcd.print("+Rp ");
      lcd.print(nominal);
      delay(1500);

      tampilSaldo();
    } else {
      bunyiGagal();
      tampilPesanLCD("Coba rapikan", "uangnya ya...");
      delay(1500);
      tampilSaldo();
    }
  #endif

  // Tunggu sampai uang lewat/diambil dari depan IR
  while (digitalRead(PIN_IR) == IR_AKTIF) {
    delay(50);
  }
  delay(400);
}
