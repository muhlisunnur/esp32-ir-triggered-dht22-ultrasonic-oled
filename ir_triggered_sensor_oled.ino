#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

#define IR_PIN 27
#define IR_ACTIVE_STATE LOW   // Ubah ke HIGH jika output IR aktif HIGH saat ada objek

#define TRIG_PIN 5
#define ECHO_PIN 18

#define DHT_PIN 4
#define DHT_TYPE DHT22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);

float suhu = NAN;
float kelembapan = NAN;
float jarakCm = -1.0;
bool prevObjectDetected = false;
unsigned long lastDhtRead = 0;
const unsigned long DHT_MIN_INTERVAL = 2000; // DHT22 butuh jeda minimal ~2 detik

float bacaUltrasonikCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000); // Timeout 30 ms (~5 meter)
  if (durasi == 0) {
    return -1.0;
  }
  return (durasi * 0.0343f) / 2.0f;
}

void updateSensorData() {
  jarakCm = bacaUltrasonikCm();

  if (millis() - lastDhtRead >= DHT_MIN_INTERVAL || isnan(suhu)) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      suhu = t;
      kelembapan = h;
      lastDhtRead = millis();
    }
  }
}

void cetakSerialMonitor(bool objectDetected, const char* eventLabel) {
  Serial.print("[");
  Serial.print(millis() / 1000.0f, 1);
  Serial.print("s] ");
  Serial.print(eventLabel);
  Serial.print(" | IR: ");
  Serial.print(objectDetected ? "OBJEK TERDETEKSI" : "KOSONG");

  Serial.print(" | Suhu: ");
  if (isnan(suhu)) {
    Serial.print("--.- C");
  } else {
    Serial.print(suhu, 1);
    Serial.print(" C");
  }

  Serial.print(" | Kelembapan: ");
  if (isnan(kelembapan)) {
    Serial.print("--.- %");
  } else {
    Serial.print(kelembapan, 1);
    Serial.print(" %");
  }

  Serial.print(" | Jarak: ");
  if (jarakCm < 0) {
    Serial.println("Out of range");
  } else {
    Serial.print(jarakCm, 1);
    Serial.println(" cm");
  }
}

void renderOled(bool objectDetected) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.print("IR: ");
  display.println(objectDetected ? "OBJEK TERDETEKSI" : "KOSONG (HOLD)");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("Suhu : ");
  if (isnan(suhu)) {
    display.println("--.- C");
  } else {
    display.print(suhu, 1);
    display.println(" C");
  }

  display.setCursor(0, 28);
  display.print("Lembp: ");
  if (isnan(kelembapan)) {
    display.println("--.- %");
  } else {
    display.print(kelembapan, 1);
    display.println(" %");
  }

  display.setCursor(0, 40);
  display.print("Jarak: ");
  if (jarakCm < 0) {
    display.println("Out of range");
  } else {
    display.print(jarakCm, 1);
    display.println(" cm");
  }

  display.setCursor(0, 54);
  display.println(objectDetected ? "Status: Data Updated" : "Status: Data Tertahan");

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED gagal diinisialisasi");
    while (true) {
      delay(100);
    }
  }

  bool initialDetected = (digitalRead(IR_PIN) == IR_ACTIVE_STATE);
  updateSensorData();
  renderOled(initialDetected);
  cetakSerialMonitor(initialDetected, "INIT");
  prevObjectDetected = initialDetected;
}

void loop() {
  bool objectDetected = (digitalRead(IR_PIN) == IR_ACTIVE_STATE);

  if (objectDetected) {
    updateSensorData();
    renderOled(true);
    cetakSerialMonitor(true, "UPDATE");
  } else if (objectDetected != prevObjectDetected) {
    renderOled(false);
    cetakSerialMonitor(false, "HOLD");
  }

  prevObjectDetected = objectDetected;
  delay(100);
}
