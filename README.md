# Celengan Haji Digital (Arduino + Web Preview)

Proyek celengan digital berbasis **Arduino Uno** menggunakan sensor IR, sensor warna **TCS3200**, layar **LCD 16×2 I2C**, dan **Buzzer**, dilengkapi dengan halaman web interaktif untuk simulasi dan preview.

## Live Preview
- **Web Simulator:** https://celengan-haji-preview.vercel.app

## Struktur File
- `celengan_haji/celengan_haji.ino` — Kode Arduino yang sudah dirapikan (mendukung Mode Kalibrasi & Mode Celengan Normal).
- `index.html` — Preview & simulator web interaktif (LCD 16×2, Serial Monitor 9600 baud, progress tabungan haji, riwayat transaksi).

## Pinout Arduino Uno
| Komponen | Pin Arduino |
| --- | --- |
| Sensor IR | `D2` |
| TCS3200 `S0` | `D4` |
| TCS3200 `S1` | `D5` |
| TCS3200 `S2` | `D6` |
| TCS3200 `S3` | `D7` |
| TCS3200 `OUT` | `D8` |
| TCS3200 `OE` (jika ada) | `GND` |
| Buzzer | `D9` |
| LCD 16×2 I2C (`0x27`) | `SDA (A4)` / `SCL (A5)` |

## Cara Kalibrasi & Pakai
1. Buka `celengan_haji/celengan_haji.ino` di **Arduino IDE**.
2. Pastikan `#define MODE_KALIBRASI true`, lalu upload ke Arduino.
3. Buka **Serial Monitor (9600 baud)**, tahan tiap pecahan uang 1–2 cm di depan sensor (di ruang gelap/tertutup), lalu salin nilai `{NOMINAL, R, G, B}` ke array `daftarUang[]`.
4. Ubah `#define MODE_KALIBRASI false` lalu upload ulang untuk menjalankan mode celengan normal dengan LCD.
