#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define ADC_PIN       34
#define ADC_REF_V     3.3f
#define ADC_RES       4095.0f
#define R1            52000.0f
#define R2            9800.0f
#define DIVIDER_RATIO (R2 / (R1 + R2))
#define SAMPLES       20

// ── CALIBRATION TABLE ──────────────────────────────────────────
// Add as many points as you have. More points = better accuracy.
// Format: { raw_displayed_voltage, true_real_voltage }
// Sorted by raw_displayed ascending.
struct CalPoint { float raw_v; float true_v; };

const CalPoint calTable[] = {
  { 0.00f,  0.00f  },   // anchor: 0 in = 0 out
  { 1.53f,  2.68f  },   // your measurement 1
  { 6.12f,  7.78f  },   // your measurement 2
  { 9.66f,  11.73f },   // your measurement 3
  { 9.95f,  12.00f },   // soft ceiling (adjust if you measure higher)
};
const int CAL_POINTS = sizeof(calTable) / sizeof(calTable[0]);

// Interpolate true voltage from raw (uncalibrated) voltage
float calibrate(float raw_v) {
  // Below lowest point
  if (raw_v <= calTable[0].raw_v) return calTable[0].true_v;
  // Above highest point
  if (raw_v >= calTable[CAL_POINTS - 1].raw_v)
    return calTable[CAL_POINTS - 1].true_v;

  // Find surrounding segment
  for (int i = 1; i < CAL_POINTS; i++) {
    if (raw_v <= calTable[i].raw_v) {
      float t = (raw_v - calTable[i-1].raw_v) /
                (calTable[i].raw_v - calTable[i-1].raw_v);
      return calTable[i-1].true_v + t * (calTable[i].true_v - calTable[i-1].true_v);
    }
  }
  return raw_v; // fallback
}
// ───────────────────────────────────────────────────────────────

float readRawVoltage() {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(ADC_PIN);
    delay(2);
  }
  float adcAvg = sum / (float)SAMPLES;
  float v_adc  = (adcAvg / ADC_RES) * ADC_REF_V;
  return v_adc / DIVIDER_RATIO;   // uncalibrated input voltage
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found!");
    while (true);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  float rawV  = readRawVoltage();
  float trueV = calibrate(rawV);      // ← corrected voltage

  Serial.print("Raw: "); Serial.print(rawV, 2);
  Serial.print(" V  →  True: "); Serial.print(trueV, 2);
  Serial.println(" V");

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(18, 2);
  display.println("Voltage Meter");
  display.drawLine(0, 13, 128, 13, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(8, 20);
  display.print(trueV, 2);
  display.println(" V");

  display.setTextSize(1);
  display.setCursor(8, 46);
  display.print("Raw: ");
  display.print(rawV, 2);
  display.println(" V");

  display.setCursor(8, 56);
  display.print("Range: 0 - 20 V");

  display.display();
  delay(500);
