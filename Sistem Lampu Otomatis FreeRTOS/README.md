### Mekanisme Sinkronisasi

#### 1️⃣ **Queue** - Komunikasi Sensor → Kontrol
```cpp
xQueueSend(xLightQueue, &val, portMAX_DELAY);
xQueueReceive(xLightQueue, &val, portMAX_DELAY);
```
Sensor kirim data cahaya ke task kontrol tanpa blocking.

#### 2️⃣ **Mutex** - Proteksi Shared Variables
```cpp
xSemaphoreTake(xMutex, portMAX_DELAY);
lightLevel = val;
ledStatus = shouldOn;
manualOverride = !manualOverride;
xSemaphoreGive(xMutex);
```
Lindungi `lightLevel`, `ledStatus`, `manualOverride` dari race condition.

#### 3️⃣ **Binary Semaphore** - Trigger Buzzer
```cpp
xSemaphoreGive(xBuzzerSemaphore);  // Dari task kontrol
xSemaphoreTake(xBuzzerSemaphore, portMAX_DELAY);  // Di task buzzer
```
Buzzer hanya berbunyi saat LED **mati otomatis** (bukan manual).

#### 4️⃣ **Interrupt (ISR)** - Deteksi Tombol Cepat
```cpp
void IRAM_ATTR buttonISR() {
  if (now - last > 50) {  // Debouncing
    buttonPressed = true;
  }
}
```
ISR set flag → task proses logika (aman & responsif).

---

## 🔄 Cara Kerja Sistem

### Mode AUTO (Default)
```
Sensor < 2000 (GELAP) → LED NYALA
Sensor ≥ 2000 (TERANG) → LED MATI + Beep 1x
```

### Mode MANUAL
```
Tekan tombol → Beep 2x → Mode Manual aktif
LED toggle sesuai keinginan
Sensor tetap baca tapi tidak kontrol LED
```

### Kembali ke AUTO
```
Tekan tombol lagi → Beep 1x panjang → Mode Auto aktif
```

---

## 🚀 Testing di Wokwi

1. **Start Simulation**

2. **Test Mode AUTO:**
   - Putar **potensiometer kiri** (nilai rendah) → LED **NYALA**
   - Putar **potensiometer kanan** (nilai tinggi) → LED **MATI** + **Beep**

3. **Test Mode MANUAL:**
   - Tekan **tombol** → **Beep 2x** → Lihat OLED tulisan "MANUAL"
   - LED toggle sesuai status terakhir
   - Putar potensiometer → LED **tidak berubah**

4. **Kembali AUTO:**
   - Tekan **tombol** lagi → **Beep 1x panjang** → "AUTO" di OLED
   - LED kembali dikontrol sensor

5. **Serial Monitor:**
   - Buka Serial Monitor di Wokwi
   - Lihat log perubahan status (hanya muncul saat ada perubahan)

---

## 📊 Output Display OLED
```
 LAMPU HEMAT ENERGI

Cahaya : 1523
LED    : NYALA
Mode   : AUTO

████████████░░░░░░░░  (Bar grafik)
```

Saat **Mode MANUAL**:
```
Cahaya : 1523 (Man)
LED    : MATI
Mode   : MANUAL
```

---

## 🛠️ Instalasi & Setup

### Library yang Dibutuhkan
```cpp
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
```

### Langkah Instalasi
1. Install library melalui **Arduino Library Manager**:
   - Adafruit GFX Library
   - Adafruit SSD1306

2. Pilih board: **ESP32S3 Dev Module**

3. Upload code ke ESP32-S3

4. Buka **Serial Monitor** (115200 baud)

---

## 📝 Konfigurasi (Opsional)

Edit di bagian atas kode:
```cpp
#define LIGHT_THRESHOLD 2000    // Ubah threshold cahaya
#define BUZZER_FREQ     2500    // Ubah frekuensi buzzer (Hz)
```

---

## 🎯 Logika Program
```
┌─────────────────────────────────────────────┐
│          INISIALISASI SISTEM                │
│  (I2C, OLED, GPIO, ISR, Queue/Mutex/Sem)   │
└──────────────────┬──────────────────────────┘
                   │
         ┌─────────▼──────────┐
         │   taskReadSensor   │ (Core 0, Priority 2)
         │   Baca Potensiometer│
         │   Setiap 500ms     │
         └─────────┬──────────┘
                   │ xLightQueue
         ┌─────────▼──────────┐
         │  taskControlLight  │ (Core 1, Priority 2)
         │  Terima dari Queue │
         └─────────┬──────────┘
                   │
         ┌─────────▼──────────────────┐
         │  Cek Mode & Logika         │
         │  AUTO: val < 2000? LED ON  │
         │  MANUAL: User control      │
         └─────────┬──────────────────┘
                   │
      ┌────────────┼────────────┐
      │            │            │
      ▼            ▼            ▼
  [LED ON]    [LED OFF]   [Semaphore]
                           → Buzzer Beep
```

