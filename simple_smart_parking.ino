
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ================= PIN CONFIGURATION =================

#define IR_PIN       27
#define TRIG_PIN     5
#define ECHO_PIN     18
#define DHT_PIN      4
#define SERVO_PIN    13

// ================= OLED CONFIGURATION =================

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// ================= SENSOR CONFIGURATION =================

#define DHTTYPE DHT22

DHT dht(DHT_PIN, DHTTYPE);
Servo gateServo;

// IR module: LOW = object detected
#define IR_DETECTED LOW

// ================= VARIABLES =================

float distance = 0;
float temperature = 0;
float humidity = 0;

bool carDetected = false;
bool gateOpen = false;
bool irArmed = true;

unsigned long gateTimer = 0;
unsigned long lastDHTRead = 0;
unsigned long lastDistanceRead = 0;
unsigned long lastOLEDUpdate = 0;

const unsigned long GATE_DURATION = 5000;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long DISTANCE_INTERVAL = 250;
const unsigned long OLED_INTERVAL = 300;

// ================= SETUP =================

void setup() {

  Serial.begin(115200);

  pinMode(IR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize DHT22
  dht.begin();

  // Initialize Servo
  gateServo.setPeriodHertz(50);
  gateServo.attach(SERVO_PIN, 500, 2400);

  gateServo.write(0);

  // Initialize OLED
  Wire.begin(21, 22);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        0x3C)) {

    Serial.println("OLED not found!");
    while (true) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(10, 20);
  display.println("SMART PARKING");
  display.setCursor(25, 35);
  display.println("SYSTEM READY");
  display.display();

  delay(1500);

}

// ================= INFRARED & SERVO =================

void parkingGateControl() {

  carDetected = (digitalRead(IR_PIN) == IR_DETECTED);

  // Detect a new vehicle
  if (carDetected && irArmed) {

    gateServo.write(90);

    gateOpen = true;
    irArmed = false;

    gateTimer = millis();

    Serial.println("Vehicle detected");
    Serial.println("Gate OPEN");

  }

  // Close gate after 5 seconds
  if (gateOpen &&
      millis() - gateTimer >= GATE_DURATION) {

    gateServo.write(0);

    gateOpen = false;

    Serial.println("Gate CLOSED");

  }

  // Rearm after vehicle leaves IR detection area
  if (!carDetected) {
    irArmed = true;
  }

}

// ================= ULTRASONIC =================

void readUltrasonic() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    ECHO_PIN,
    HIGH,
    25000
  );

  if (duration == 0) {
    distance = -1;
  }
  else {
    distance = duration * 0.0343 / 2.0;
  }

}

// ================= DHT22 =================

void readDHT() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h)) {

    temperature = t;
    humidity = h;

  }

}

// ================= OLED DISPLAY =================

void updateOLED() {

  display.clearDisplay();

  // Title
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("SMART PARKING SYSTEM");

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // Distance
  display.setCursor(0, 14);
  display.print("Distance: ");

  if (distance < 0) {
    display.println("--");
  }
  else {
    display.print(distance, 1);
    display.println(" cm");
  }

  // Parking warning
  display.setCursor(0, 25);

  if (distance >= 0 && distance <= 5) {

    display.println("!!! STOP !!!");

  }
  else if (distance > 5) {

    display.println("Status: SAFE");

  }
  else {

    display.println("Status: NO ECHO");

  }

  // Vehicle detection
  display.setCursor(0, 36);
  display.print("Car: ");

  if (carDetected) {
    display.println("DETECTED");
  }
  else {
    display.println("NOT DETECTED");
  }

  // Gate status
  display.setCursor(0, 46);
  display.print("Gate: ");

  if (gateOpen) {
    display.println("OPEN");
  }
  else {
    display.println("CLOSED");
  }

  // Temperature and humidity
  display.setCursor(0, 56);

  display.print(temperature, 1);
  display.print("C ");

  display.print(humidity, 0);
  display.print("%");

  display.display();

}

// ================= MAIN LOOP =================

void loop() {

  unsigned long currentMillis = millis();

  // 1. Parking gate control
  parkingGateControl();

  // 2. Read ultrasonic
  if (currentMillis - lastDistanceRead >=
      DISTANCE_INTERVAL) {

    lastDistanceRead = currentMillis;

    readUltrasonic();

  }

  // 3. Read DHT22
  if (currentMillis - lastDHTRead >=
      DHT_INTERVAL) {

    lastDHTRead = currentMillis;

    readDHT();

  }

  // 4. Update OLED
  if (currentMillis - lastOLEDUpdate >=
      OLED_INTERVAL) {

    lastOLEDUpdate = currentMillis;

    updateOLED();

  }

}
