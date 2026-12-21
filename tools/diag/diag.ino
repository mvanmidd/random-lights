// Diagnostic for the Feather M0 strip setup (flash the device firmware again afterwards).
// Flash: ./flash.sh tools/diag
// - Pin 12 (strip data) toggles high/low every 2s, as does the red LED, so a meter on
//   pin 12 or the strip's DIN pad should alternate ~3.3V / 0V in step with the LED.
// - Every 2s prints VBAT min/avg/max over ~thousands of samples: a connected battery
//   gives a spread of a few mV; the charger hunting with no battery gives hundreds.

#define LIGHTS_BOARD FEATHER_M0  // for flash.sh

const int DATA_PIN = 12, LED = 13, VBAT_PIN = A7;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(LED, OUTPUT);
}

void loop() {
  static bool high = false;
  high = !high;
  digitalWrite(DATA_PIN, high);
  digitalWrite(LED, high);

  uint16_t lo = 4095, hi = 0;
  uint32_t sum = 0, n = 0;
  for (unsigned long t = millis(); millis() - t < 2000; n++) {
    uint16_t v = analogRead(VBAT_PIN);
    lo = min(lo, v);
    hi = max(hi, v);
    sum += v;
  }
  const float SCALE = 2 * 3.3 / 4096;
  Serial.print("pin12 ");
  Serial.print(high ? "HIGH" : "LOW ");
  Serial.print("  VBAT min ");
  Serial.print(lo * SCALE, 3);
  Serial.print("  avg ");
  Serial.print(sum / (float)n * SCALE, 3);
  Serial.print("  max ");
  Serial.print(hi * SCALE, 3);
  Serial.print("  (");
  Serial.print(n);
  Serial.println(" samples)");
}
