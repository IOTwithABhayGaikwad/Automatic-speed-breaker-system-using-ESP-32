#define BLYNK_TEMPLATE_ID "TMPL3VRzSYFbt"
#define BLYNK_TEMPLATE_NAME "Speed Breaker System"
#define BLYNK_AUTH_TOKEN "1NlAd3o7RAvRJwA58Jf1Bc8JGFR19GP4"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

// WiFi
char ssid[] = "ABHAY21";
char pass[] = "9022568883";

// Pins
#define IR1 25
#define IR2 26
#define SERVO_PIN 27
#define LED_PIN 2

// Settings
float distanceBetweenSensors = 0.30;
float speedLimit = 10.0; // as you asked

Servo myServo;

// Timing
unsigned long t1 = 0;
bool waitingForSecond = false;

// Edge detection
bool lastS1 = LOW;
bool lastS2 = LOW;

// State machine
enum State {IDLE, BLINK, RAISE, HOLD, LOWER};
State state = IDLE;

unsigned long stateStart = 0;
unsigned long lastBlink = 0;
unsigned long lastServoMove = 0;

int servoPos = 0;
bool ledState = false;

void setup() {
  Serial.begin(115200);

  pinMode(IR1, INPUT);
  pinMode(IR2, INPUT);
  pinMode(LED_PIN, OUTPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  // WiFi + Blynk
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
  }

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {

  Blynk.run();

  int s1 = digitalRead(IR1);
  int s2 = digitalRead(IR2);

  // -------- IR1 Trigger --------
  if (s1 == HIGH && lastS1 == LOW && state == IDLE) {
    t1 = millis();
    waitingForSecond = true;
  }

  // -------- IR2 Trigger → SPEED --------
  if (s2 == HIGH && lastS2 == LOW && waitingForSecond) {

    unsigned long t2 = millis();
    float timeSec = (t2 - t1) / 1000.0;

    if (timeSec > 0.02) {

      float speed = (distanceBetweenSensors / timeSec) * 3.6;

      Serial.print("Speed: ");
      Serial.println(speed);

      // Send to Blynk
      Blynk.virtualWrite(V0, speed);

      if (speed > speedLimit) {

        Serial.println("OVERSPEED");
        Blynk.virtualWrite(V1, 1);

        state = BLINK;
        stateStart = millis();
        servoPos = 0;
      } else {
        Blynk.virtualWrite(V1, 0);
      }
    }

    waitingForSecond = false;
  }

  lastS1 = s1;
  lastS2 = s2;

  // -------- ACTION --------
  switch (state) {

    case IDLE:
      break;

    // 🔴 LED BLINK 5 sec
    case BLINK:
      if (millis() - stateStart <= 5000) {

        if (millis() - lastBlink > 200) {
          ledState = !ledState;
          digitalWrite(LED_PIN, ledState);
          lastBlink = millis();
        }

      } else {
        digitalWrite(LED_PIN, LOW);
        state = RAISE;
      }
      break;

    // 🟢 SERVO UP SLOW
    case RAISE:
      if (servoPos < 90 && millis() - lastServoMove > 15) {
        servoPos++;
        myServo.write(servoPos);
        lastServoMove = millis();
      } 
      else if (servoPos >= 90) {
        state = HOLD;
        stateStart = millis();
      }
      break;

    // ⏳ HOLD
    case HOLD:
      if (millis() - stateStart >= 3000) {
        state = LOWER;
      }
      break;

    // 🔽 SERVO DOWN SLOW
    case LOWER:
      if (servoPos > 0 && millis() - lastServoMove > 15) {
        servoPos--;
        myServo.write(servoPos);
        lastServoMove = millis();
      } 
      else if (servoPos <= 0) {
        state = IDLE;
      }
      break;
  }
}