// #include "OLEDDisplayFonts.h"
#include <Adafruit_MPU6050.h>
#include <Arduino.h>
#include <SSD1306Wire.h>
#include <cmath>

#define SAMPLES 50
#define G_THRESHOLD 10
#define P_THRESHOLD 0.75
#define HZ 20
#define READINGS 10

SSD1306Wire display(0x3c, SDA, SCL);
Adafruit_MPU6050 mpu;
float off_x = 0, off_y = 0, off_z = 0;
bool readings[HZ] = {0};
int idx = 0;
String messages[] = {
    "It is certain.",
    "It is decidedly so.",
    "Without a doubt.",
    "Yes definitely.",
    "You may rely on it.",
    "As I see it, yes.",
    "Most likely.",
    "Outlook good.",
    "Yes.",
    "Signs point to yes.",
    "Reply hazy, try again.",
    "Ask again later.",
    "Better not tell you now.",
    "Cannot predict now.",
    "Concentrate and ask again.",
    "Don't count on it.",
    "My reply is no.",
    "My sources say no.",
    "Outlook not so good.",
    "Very doubtful.",
};

void setup() {
  pinMode(BUILTIN_LED, OUTPUT);

  // wait for serial to initialize
  Serial.begin(115200);
  while (!Serial)
    delay(10);

  // initialize display and mpu
  display.init();
  display.setFont(ArialMT_Plain_16);

  if (!mpu.begin()) {
    for (;;) {
      digitalWrite(BUILTIN_LED, !digitalRead(BUILTIN_LED));
      delay(500);
    }
  }

  // take average mpu reading
  sensors_event_t a, g, t;
  for (int i = 0; i < SAMPLES; i++) {
    mpu.getEvent(&a, &g, &t);
    off_x += a.acceleration.x;
    off_y += a.acceleration.y;
    off_z += a.acceleration.z;
    delay(5);
  }
  off_x /= SAMPLES;
  off_y /= SAMPLES;
  off_z /= SAMPLES;
}

void loop() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  // calculate acceleration magnitude
  float a_x = a.acceleration.x - off_x, a_y = a.acceleration.y - off_y,
        a_z = a.acceleration.z - off_z;
  float mag = sqrtf(a_x * a_x + a_y * a_y + a_z * a_z);

  // write to bounded buffer
  readings[idx] = mag > G_THRESHOLD;
  idx = (idx + 1) % READINGS;

  // check if readings meet P_THRESHOLD
  float total = 0;
  for (int offset = 0; offset < READINGS; offset++) {
    total += readings[(idx + offset) % READINGS];
  }
  bool active = total / READINGS > P_THRESHOLD;
  // digitalWrite(BUILTIN_LED, active);

  if (active) {
    // reset readings
    std::fill(std::begin(readings), std::end(readings), 0);

    display.clear();
    display.drawString(0, 0, "???");
    display.display();
    delay(1000 + random(2000));

    String message = messages[random(20)];
    display.clear();
    display.drawStringMaxWidth(0, 0, 128, message);
    display.display();
    delay(4000);
  }

  display.clear();
  display.display();

  delay(1000 / HZ);
}
