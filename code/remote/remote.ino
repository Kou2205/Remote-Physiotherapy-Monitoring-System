#include <Wire.h>
#include <MPU6050.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define FLEX_PIN    34
#define LED_PIN     25
#define BUZZER_PIN  26

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
MPU6050 mpu;

float bendAngle = 0;
float rotationAngle = 0;

float zeroRoll = 0;
float zeroPitch = 0;
bool calibrated = false;

void setup() {

  Serial.begin(115200);

  Wire.begin(21, 22);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(10, 20);
  display.println("READY");
  display.display();

  delay(2000);

  mpu.initialize();

  Serial.println("System Started");
}

void loop() {

  // MPU6050
  int16_t ax, ay, az;
  int16_t gx, gy, gz;

  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float roll = atan2((float)ay, (float)az) * 180.0 / PI;

  float pitch = atan2(
                  -(float)ax,
                  sqrt((float)ay * ay + (float)az * az)
                ) * 180.0 / PI;

  if (!calibrated) {
    zeroRoll = roll;
    zeroPitch = pitch;
    calibrated = true;
  }

  rotationAngle = abs(roll - zeroRoll);
  bendAngle = abs(pitch - zeroPitch);

  bendAngle = constrain(bendAngle * 2.0, 0, 180);
  rotationAngle = constrain(rotationAngle, 0, 180);

  // FLEX SENSOR
  int flexValue = analogRead(FLEX_PIN);

  // Temporary angle calculation
  int flexAngle = map(flexValue, 0, 4095, 0, 180);
  flexAngle = constrain(flexAngle, 0, 180);

  // ALERT
  bool alert = false;

  if (flexAngle > 90 ||
      bendAngle > 90 ||
      rotationAngle > 45) {
    alert = true;
  }

  if (alert) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // SERIAL OUTPUT
  Serial.print("Flex Raw: ");
  Serial.print(flexValue);

  Serial.print("  Flex Angle: ");
  Serial.print(flexAngle);

  Serial.print("  Bend: ");
  Serial.print((int)bendAngle);

  Serial.print("  Rotation: ");
  Serial.println((int)rotationAngle);

  // OLED
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Physio Monitor");

  display.drawLine(0, 10, 127, 10, WHITE);

  display.setCursor(0, 18);
  display.print("Raw:");
  display.print(flexValue);

  display.setCursor(0, 32);
  display.print("F:");
  display.print(flexAngle);

  display.setCursor(64, 32);
  display.print("B:");
  display.print((int)bendAngle);

  display.setCursor(0, 48);
  display.print("R:");
  display.print((int)rotationAngle);

  if (alert) {
    display.setCursor(64, 48);
    display.print("ALERT");
  }

  display.display();

  delay(100);
}