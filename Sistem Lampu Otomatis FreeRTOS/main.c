#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==================== PIN ====================
#define LED_PIN       2
#define POT_PIN       1
#define BUTTON_PIN    15
#define BUZZER_PIN    4
#define I2C_SDA       8
#define I2C_SCL       9

// OLED
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
// ==================== KONFIG ====================
#define LIGHT_THRESHOLD 2000
#define BUZZER_FREQ     2500

// RTOS
SemaphoreHandle_t xMutex;
SemaphoreHandle_t xBuzzerSemaphore;
QueueHandle_t    xLightQueue;

// Shared state (dilindungi mutex)
volatile int     lightLevel = 0;
volatile bool    ledStatus = false;
volatile bool    manualOverride = false;
volatile bool    buttonPressed = false;

// Untuk deteksi perubahan (biar tidak spam Serial)
bool lastLedStatus = false;
bool lastManualMode = false;

void beep(int count = 1, int duration = 150, int pause = 100) {
  for (int i = 0; i < count; i++) {
    tone(BUZZER_PIN, BUZZER_FREQ, duration);
    delay(duration + pause);
  }
  noTone(BUZZER_PIN);
}

void IRAM_ATTR buttonISR() {
  static unsigned long last = 0;
  unsigned long now = millis();
  if (now - last > 50) {
    buttonPressed = true;
    last = now;
  }
}

// ==================== TASKS ====================
void taskReadSensor(void *pv) {
  for (;;) {
    int val = analogRead(POT_PIN);
    xQueueSend(xLightQueue, &val, portMAX_DELAY);
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

void taskControlLight(void *pv) {
  int val;
  for (;;) {
    if (xQueueReceive(xLightQueue, &val, portMAX_DELAY) == pdPASS) {
      xSemaphoreTake(xMutex, portMAX_DELAY);
      lightLevel = val;

      if (!manualOverride) {
        bool shouldOn = (val < LIGHT_THRESHOLD);
        if (shouldOn != ledStatus) {
          ledStatus = shouldOn;
          digitalWrite(LED_PIN, ledStatus);
          if (!ledStatus) {
            xSemaphoreGive(xBuzzerSemaphore);  // beep saat lampu mati otomatis
          }
        }
      }
      xSemaphoreGive(xMutex);
    }
  }
}

void taskHandleButton(void *pv) {
  for (;;) {
    if (buttonPressed) {
      buttonPressed = false;

      xSemaphoreTake(xMutex, portMAX_DELAY);
      manualOverride = !manualOverride;

      if (manualOverride) {
        ledStatus = !ledStatus;
        digitalWrite(LED_PIN, ledStatus);
        beep(2, 120, 100);
      } else {
        beep(1, 400, 0);
      }
      xSemaphoreGive(xMutex);
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

void taskBuzzerAlert(void *pv) {
  for (;;) {
    if (xSemaphoreTake(xBuzzerSemaphore, portMAX_DELAY) == pdTRUE) {
      tone(BUZZER_PIN, BUZZER_FREQ, 200);
      vTaskDelay(250 / portTICK_PERIOD_MS);
      noTone(BUZZER_PIN);
    }
  }
}

void taskUpdateDisplay(void *pv) {
  for (;;) {
    xSemaphoreTake(xMutex, portMAX_DELAY);
    int lvl = lightLevel;
    bool man = manualOverride;
    bool led = ledStatus;
    xSemaphoreGive(xMutex);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);
    display.println(F(" LAMPU HEMAT ENERGI"));
    display.println();
    display.print(F("Cahaya : ")); display.print(lvl);
    display.println(man ? F(" (Man)") : F(""));
    display.print(F("LED    : ")); display.println(led ? F("NYALA") : F("MATI "));
    display.print(F("Mode   : ")); display.println(man ? F("MANUAL") : F("AUTO  "));

    int bar = map(lvl, 0, 4095, 0, 128);
    display.drawRect(0, 54, 128, 10, SSD1306_WHITE);
    display.fillRect(0, 54, bar, 10, SSD1306_WHITE);
    display.display();

    vTaskDelay(400 / portTICK_PERIOD_MS);
  }
}

// TASK BARU: Serial Monitor rapi & cerdas
void taskMonitor(void *pv) {
  for (;;) {
    xSemaphoreTake(xMutex, portMAX_DELAY);
    bool currLed = ledStatus;
    bool currMan = manualOverride;
    int  lvl     = lightLevel;
    xSemaphoreGive(xMutex);

    // Hanya cetak jika ada perubahan penting
    if (currLed != lastLedStatus || currMan != lastManualMode) {
      Serial.printf("\n[%6lu] ", millis());

      if (currMan) {
        Serial.print("Tombol MANUAL | LED: ");
        Serial.print(currLed ? "NYALA  " : "MATI  ");
      } else {
        Serial.print("Mode AUTO    | Cahaya: ");
        Serial.print(lvl);
        if (lvl < LIGHT_THRESHOLD)
          Serial.print(" (GELAP)  → LED NYALA");
        else
          Serial.print(" (TERANG) → LED MATI ");
      }
      Serial.println();
      lastLedStatus = currLed;
      lastManualMode = currMan;
    }

    vTaskDelay(200 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("\n\n");
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║     LAMPU OTOMATIS HEMAT ENERGI      ║");
  Serial.println("║         ESP32-S3 + OLED + BUZZER     ║");
  Serial.println("╚══════════════════════════════════════╝");
  Serial.println("Logika: Beep = lampu akan MATI (sudah terang)\n");

  Wire.begin(I2C_SDA, I2C_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED gagal terdeteksi!"));
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(15,20);
  display.print(F("Siap!"));
  display.display();

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

  xMutex           = xSemaphoreCreateMutex();
  xBuzzerSemaphore = xSemaphoreCreateBinary();
  xLightQueue      = xQueueCreate(10, sizeof(int));

  xTaskCreatePinnedToCore(taskReadSensor,    "Sensor",   4096, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(taskHandleButton,  "Button",   4096, NULL, 3, NULL, 0);
  xTaskCreatePinnedToCore(taskUpdateDisplay, "Display",  4096, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(taskMonitor,       "Monitor",  4096, NULL, 1, NULL, 0);  // BARU
  xTaskCreatePinnedToCore(taskControlLight,  "Control",       4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(taskBuzzerAlert,   "Buzzer",   2048, NULL, 1, NULL, 1);

  beep(3, 80, 100);
  Serial.println("[START] Sistem siap!\n");
}

void loop() {
  vTaskDelay(1000);
}