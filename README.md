# 💡 Lampu Otomatis Hemat Energi

Sistem kontrol lampu pintar berbasis sensor cahaya menggunakan **FreeRTOS** pada **ESP32-S3**. Lampu menyala otomatis saat gelap dan mati saat terang, dengan opsi kontrol manual.

## 🔗 Link Demo

[Simulasi Wokwi](https://wokwi.com/projects/449138347262212097)

---

## ✨ Fitur Utama

- ⚡ **Mode AUTO**: LED menyala otomatis saat cahaya < 2000 (gelap)
- 🎮 **Mode MANUAL**: Kontrol LED manual dengan tombol
- 📊 **OLED Display**: Menampilkan nilai sensor, status LED, mode, dan bar grafik
- 🔔 **Buzzer Alert**: Beep saat LED mati otomatis & feedback mode
- 🖥️ **Serial Monitor**: Logging cerdas hanya saat ada perubahan

---

## 🔌 Hardware Setup

| Komponen | Pin | Fungsi |
|----------|-----|--------|
| **LED** | GPIO 2 | Output lampu |
| **Potensiometer** | ADC1 (GPIO 1) | Simulasi sensor cahaya |
| **Push Button** | GPIO 15 | Toggle mode AUTO/MANUAL |
| **Buzzer** | GPIO 4 | Notifikasi audio |
| **OLED SSD1306** | I2C (SDA: 8, SCL: 9) | Display info sistem |

**Threshold Cahaya:** `2000` (nilai ADC 0-4095)

---

## 🧠 Arsitektur FreeRTOS

### Task & Prioritas

| Task | Priority | Stack | Core | Fungsi |
|------|----------|-------|------|--------|
| `taskReadSensor` | 2 | 4096 | 0 | Baca sensor setiap 500ms → Queue |
| `taskControlLight` | 2 | 4096 | 1 | Kontrol LED berdasarkan sensor |
| `taskHandleButton` | 3 | 4096 | 0 | Proses input tombol (ISR handler) |
| `taskBuzzerAlert` | 1 | 2048 | 1 | Bunyi buzzer saat LED mati auto |
| `taskUpdateDisplay` | 1 | 4096 | 0 | Update OLED setiap 400ms |
| `taskMonitor` | 1 | 4096 | 0 | Serial logging pintar |

