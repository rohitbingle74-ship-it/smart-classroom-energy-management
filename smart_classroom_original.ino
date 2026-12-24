#include <DHT.h>

// -------- Pin Definitions (match to your perfboard wiring) --------
#define IR_ENTRY_PIN   32   // Left IR sensor (Entry)
#define IR_EXIT_PIN    33   // Right IR sensor (Exit)
#define DHT_PIN        27   // Blue DHT11 data pin
#define LIGHT_LED_PIN  26   // Red LED (Classroom Light)
#define FAN_PIN        25   // Transistor/MOSFET gate/base driving the 12V fan

// -------- Sensor & Control Settings --------
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// Most IR sensor modules output LOW when an object/person is detected
const int IR_DETECTED = LOW;

// Temperature threshold to turn the fan ON (in Celsius)
const float TEMP_THRESHOLD = 28.0;

int personCount = 0;
unsigned long lastTriggerTime = 0;
const unsigned long DEBOUNCE_MS = 800; // Prevents double-counting one person

void setup() {
  Serial.begin(115200);

  pinMode(IR_ENTRY_PIN, INPUT);
  pinMode(IR_EXIT_PIN, INPUT);
  pinMode(LIGHT_LED_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);

  digitalWrite(LIGHT_LED_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);

  dht.begin();
  Serial.println("Smart Classroom System Ready");
}

void loop() {
  unsigned long now = millis();

  // 1. Bidirectional IR Occupancy Counting
  if (now - lastTriggerTime > DEBOUNCE_MS) {
    if (digitalRead(IR_ENTRY_PIN) == IR_DETECTED) {
      personCount++;
      lastTriggerTime = now;
      Serial.print("Person Entered | Count: ");
      Serial.println(personCount);
      delay(300); // Small wait to clear sensor
    } 
    else if (digitalRead(IR_EXIT_PIN) == IR_DETECTED) {
      if (personCount > 0) personCount--;
      lastTriggerTime = now;
      Serial.print("Person Exited  | Count: ");
      Serial.println(personCount);
      delay(300);
    }
  }

  // 2. Read Temperature from DHT11
  float tempC = dht.readTemperature();
  if (isnan(tempC)) {
    Serial.println("DHT11 read error");
    delay(500);
    return;
  }

  // 3. Control Light (LED) and Fan based on occupancy & temperature
  if (personCount > 0) {
    digitalWrite(LIGHT_LED_PIN, HIGH);  // Turn classroom light ON

    if (tempC >= TEMP_THRESHOLD) {
      digitalWrite(FAN_PIN, HIGH);      // Turn fan ON if warm
    } else {
      digitalWrite(FAN_PIN, LOW);       // Turn fan OFF if cool
    }
  } else {
    // Classroom is empty: switch everything OFF to save power
    digitalWrite(LIGHT_LED_PIN, LOW);
    digitalWrite(FAN_PIN, LOW);
  }

  // 4. Debug Output
  Serial.print("Count: "); Serial.print(personCount);
  Serial.print(" | Temp: "); Serial.print(tempC, 1);
  Serial.print(" C | Light: "); Serial.print(personCount > 0 ? "ON" : "OFF");
  Serial.print(" | Fan: "); Serial.println((personCount > 0 && tempC >= TEMP_THRESHOLD) ? "ON" : "OFF");

  delay(200);
}
