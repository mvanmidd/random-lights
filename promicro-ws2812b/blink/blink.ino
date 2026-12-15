// Bring-up sketch: blinks the Pro Micro's RX LED and prints a heartbeat over serial.
// Use it to check the upload pipeline without the LED strip involved.

const int RX_LED = 17;  // active-low on Pro Micro

void setup() {
  pinMode(RX_LED, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static unsigned long n = 0;
  digitalWrite(RX_LED, LOW);
  delay(250);
  digitalWrite(RX_LED, HIGH);
  delay(250);
  Serial.print("heartbeat ");
  Serial.println(n++);
}
