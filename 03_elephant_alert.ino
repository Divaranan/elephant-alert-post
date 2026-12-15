// Quantum+ IoT Kit - 03 Elephant Alert Post
// The board sends "M" to the AI page when the PIR sensor feels movement.
// The AI page (ai-pages/03_elephant_alert.html) sends:
//   E = elephant confirmed: red flashing + siren (stops by itself after 15 s)
//   P = person seen (short amber blink, no siren)     C = clear / stop alarm
// Link: USB cable (laptop) or Bluetooth LE "QPLUS-ELEPHANT" (Android phone / tablet running the AI page).
// Test without AI: Serial Monitor 115200 baud, type E, P, C. Wave your hand at the PIR: "M" appears.
// Libraries: Adafruit NeoPixel

#include <Adafruit_NeoPixel.h>

const int PIR = 33, RING = 5, BUZZER = 23, BUZZER_GND = 22;
const int LEDS = 12;   // <-- CHANGE: number of LEDs on your strip
const unsigned long ALARM_TIME = 15000;

Adafruit_NeoPixel ring(LEDS, RING, NEO_GRB + NEO_KHZ800);
bool alarmOn = false;
unsigned long alarmStart = 0, lastMotionMsg = 0, personUntil = 0;

// ---- Bluetooth LE link (Nordic UART) so an Android phone / tablet can run the AI page ----
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>
#define NUS_SERVICE "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
BLECharacteristic *bleTx;
volatile bool bleOn = false;
volatile char rxBuf[64];
volatile uint8_t rxHead = 0, rxTail = 0;

class BleServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer *s) { bleOn = true; }
  void onDisconnect(BLEServer *s) { bleOn = false; BLEDevice::startAdvertising(); }
};
class BleRxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) {
    auto v = c->getValue();
    for (size_t i = 0; i < v.length(); i++) {
      uint8_t n = (rxHead + 1) % 64;
      if (n != rxTail) { rxBuf[rxHead] = v[i]; rxHead = n; }
    }
  }
};

void bleBegin(const char *name) {
  BLEDevice::init(name);
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new BleServerCb());
  BLEService *nus = server->createService(NUS_SERVICE);
  bleTx = nus->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
  bleTx->addDescriptor(new BLE2902());
  BLECharacteristic *rx = nus->createCharacteristic(NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new BleRxCb());
  nus->start();
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(NUS_SERVICE);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
}

int bleRead() {                       // next character from the phone, or -1
  if (rxTail == rxHead) return -1;
  char c = rxBuf[rxTail];
  rxTail = (rxTail + 1) % 64;
  return c;
}

void say(const char *msg) {           // message to the AI page, by USB and Bluetooth
  Serial.println(msg);
  if (bleOn) { bleTx->setValue(msg); bleTx->notify(); }
}
// ------------------------------------------------------------------------------------------

void fill(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < LEDS; i++) ring.setPixelColor(i, ring.Color(r, g, b));
  ring.show();
}

void command(char c) {
  switch (toupper(c)) {
    case 'E': alarmOn = true; alarmStart = millis(); Serial.println("ALARM ON"); break;
    case 'C': alarmOn = false; digitalWrite(BUZZER, LOW); Serial.println("CLEAR"); break;
    case 'P': if (!alarmOn) personUntil = millis() + 1500; break;
  }
}

void setup() {
  Serial.begin(115200);
  bleBegin("QPLUS-ELEPHANT");
  pinMode(PIR, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(BUZZER_GND, OUTPUT);          // buzzer (-) leg is on D22, used as GND
  digitalWrite(BUZZER_GND, LOW);
  ring.begin();
  ring.setBrightness(90);
  fill(0, 0, 0);
  Serial.println("READY Elephant Alert - type E, P, C (PIR needs ~30 s to settle after power on)");
}

void loop() {
  while (Serial.available()) command(Serial.read());
  for (int c; (c = bleRead()) >= 0;) command(c);
  unsigned long now = millis();

  if (digitalRead(PIR) == HIGH && now - lastMotionMsg > 1000) {   // tell the AI page: something moved
    say("M");
    lastMotionMsg = now;
  }

  if (alarmOn && now - alarmStart > ALARM_TIME) command('C');

  if (alarmOn) {                                   // red flash + siren, 4 times a second
    bool on = (now / 250) % 2;
    if (on) fill(255, 0, 0); else fill(40, 0, 0);
    digitalWrite(BUZZER, on);
  } else if (now < personUntil) {                  // amber blink for a person
    if ((now / 150) % 2) fill(255, 120, 0); else fill(0, 0, 0);
  } else {                                         // watching: slow green "breathing" + one white spinner LED
    int level = 10 + 25 * (1 + sin(now / 700.0)) / 2;
    for (int i = 0; i < LEDS; i++) ring.setPixelColor(i, ring.Color(0, level, 0));
    ring.setPixelColor((now / 120) % LEDS, ring.Color(60, 60, 60));
    ring.show();
  }
  delay(10);
}
