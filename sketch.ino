#include <IRremote.h>
#include <Servo.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define IR_RECEIVE_PIN 2
#define LED_PIN 12
#define SERVO_PIN 9
#define DHT_PIN 7
#define BUZZER_PIN 4

#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);
Servo myServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Replace with your IR remote codes
#define LED_BUTTON    0xCF30FF00
#define FAN_BUTTON    0xE718FF00
#define BUZZER_BUTTON 0x857AFF00

// Threshold
#define TEMP_LIMIT 24.0
#define ALARM_LIMIT 30.0

bool ledState = false;
bool fanState = false;
bool buzzerState = false;
bool manualOverride = false;

// Timers
unsigned long lastDHTRead = 0;
unsigned long lastLCDUpdate = 0;
float temp = 0.0;

void setup() {
  Serial.begin(9600);
  Serial.println("===== Smart Home Automation =====");

  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Home Ready");
  delay(2000);
}

void loop() {
  // === IR Remote Control ===
  if (IrReceiver.decode()) {
    unsigned long code = IrReceiver.decodedIRData.decodedRawData;

    if (code == LED_BUTTON) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
      Serial.println(ledState ? "Light ON" : "Light OFF");
    }

    if (code == FAN_BUTTON) {
      fanState = !fanState;
      manualOverride = true;
      if (fanState) Serial.println("Fan ON (Manual)");
      else {
        myServo.write(0);
        Serial.println("Fan OFF (Manual)");
      }
    }

    if (code == BUZZER_BUTTON) {
      buzzerState = !buzzerState;
      digitalWrite(BUZZER_PIN, buzzerState);
      Serial.println(buzzerState ? "Buzzer ON" : "Buzzer OFF");
    }

    IrReceiver.resume();
  }

  // === Temperature Control (every 2 sec) ===
  if (millis() - lastDHTRead >= 2000) {
    lastDHTRead = millis();
    float newTemp = dht.readTemperature();
    if (!isnan(newTemp)) {
      temp = newTemp; // store latest valid reading
      Serial.print("Temperature: ");
      Serial.print(temp);
      Serial.println(" C");

      // Auto Fan if no manual override
      if (!manualOverride) {
        if (temp > TEMP_LIMIT) {
          fanState = true;
          Serial.println("Auto: Fan ON");
        } else {
          fanState = false;
          myServo.write(0);
          Serial.println("Auto: Fan OFF");
        }
      }

      // Auto Alarm if very hot
      if (temp > ALARM_LIMIT) {
        digitalWrite(BUZZER_PIN, HIGH);
        Serial.println("ALARM: High Temperature!");
      } else if (!buzzerState) {
        digitalWrite(BUZZER_PIN, LOW);
      }
    }
  }

  // === LCD Update (every 2 sec) ===
  if (millis() - lastLCDUpdate >= 2000) {
    lastLCDUpdate = millis();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temp);
    lcd.print("C ");

    lcd.setCursor(0, 1);
    lcd.print("L:");
    lcd.print(ledState ? "ON " : "OFF");
    lcd.print(" F:");
    lcd.print(fanState ? "ON " : "OFF");
    lcd.print(" B:");
    lcd.print(digitalRead(BUZZER_PIN) ? "ON" : "OFF");
  }

  // === Fan (Servo Motion) ===
  if (fanState) {
    for (int pos = 0; pos <= 180; pos += 10) {
      myServo.write(pos);
      delay(15);
    }
    for (int pos = 180; pos >= 0; pos -= 10) {
      myServo.write(pos);
      delay(15);
    }
  }
}
