// ESP32 (DOIT DevKit V1): sends a random message to the STM32 once per second.
// Two message types only: a word from the list, or "ID=<n> VAL=<random number>".
//
// WIRING (only 2 wires):
//   ESP32 pin labelled "TX2" (GPIO17)  ->  STM32 PA3 (USART2 RX)
//   ESP32 GND                          ->  STM32 GND
//   Do NOT use the pins labelled TX0 / RX0 / TX / RX. Those are the USB pins.
//
// Settings: 115200 baud, 8N1 (same as the STM32)
//
// How you can see it working:
//   - the blue on-board LED (GPIO2) blinks every time a message is sent
//   - the Serial Monitor (115200) prints every message that was sent
 
#define LED_PIN 2
 
const char *words[] = {
  "HELLO FROM ESP32", "TEMP OK", "DISTANCE 250 MM",
  "SENSOR READY", "ALERT HIGH", "STM32 TEST"
};
const int WORDS = sizeof(words) / sizeof(words[0]);
 
char tx_buf[64];
uint32_t counter = 0;
 
void setup() {
  Serial.begin(115200);                        // USB -> Serial Monitor (debug only)
  Serial2.begin(115200, SERIAL_8N1, 16, 17);   // RX2 = GPIO16, TX2 = GPIO17 -> STM32
  pinMode(LED_PIN, OUTPUT);
  randomSeed(esp_random());
  Serial.println("ESP32 sender started");
}
 
void loop() {
  int n = 0;
 
  if (random(0, 2) == 0) {                     // type 1: random word from the list
    n = snprintf(tx_buf, sizeof(tx_buf), "%s\n", words[random(0, WORDS)]);
  } else {                                     // type 2: counter + random value
    n = snprintf(tx_buf, sizeof(tx_buf), "ID=%lu VAL=%ld\n", (unsigned long)counter++, random(0, 1000));
  }
 
  Serial2.write('\n');                         // empty line first: lets the STM32 start clean
  Serial2.write((const uint8_t *)tx_buf, n);   // the message, ends with '\n'
  Serial2.flush();                             // wait until everything has left the pin
 
  digitalWrite(LED_PIN, HIGH);                 // blink = "I just sent something"
  Serial.print("sent: ");
  Serial.write((const uint8_t *)tx_buf, n);
  delay(100);
  digitalWrite(LED_PIN, LOW);
 
  delay(900);                                  // total about 1 message per second
}
 