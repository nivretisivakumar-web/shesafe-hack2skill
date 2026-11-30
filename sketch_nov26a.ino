#include <WiFi.h>
#include <HTTPClient.h>
#include <Adafruit_Fingerprint.h>

// ==========================================
// 1. FILL IN YOUR 4 DETAILS HERE BEFORE UPLOAD
// ==========================================
const char* ssid = "Niva";
const char* password = "niva15728";
String botToken = "9295707047:AAFnZS-cfZ498_7EwD7ikeBQPBoixFj90Ow";   // From @BotFather
String chatID = "9121484960";       // From @userinfobot
String locationLink = "https://google.com";

// ==========================================
// 2. HARDWARE PINS
// ==========================================
#define BUZZER_PIN 25
#define LED_PIN 2       // Built-in blue LED on ESP32 board
#define RX2_PIN 16      // Yellow wire from AS608
#define TX2_PIN 17      // Green wire from AS608

HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
bool sosActive = false;

void sendTelegram(String text) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "https://telegram.org" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + text;
    http.begin(url);
    int httpResponseCode = http.GET();
    Serial.print("Telegram HTTP Response: ");
    Serial.println(httpResponseCode);
    http.end();
  } else {
    Serial.println("WiFi offline - Telegram skipped, local alarm active.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  // Initialize Fingerprint Sensor on GPIO 16 & 17
  mySerial.begin(57600, SERIAL_8N1, RX2_PIN, TX2_PIN);
  finger.begin(57600);
  delay(100);

  if (finger.verifyPassword()) {
    Serial.println("Fingerprint sensor ready!");
  } else {
    Serial.println("Sensor error! Check wiring on GPIO 16 & 17.");
  }

  // Connect to Phone Hotspot (2.4 GHz)
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected! SheSafe Ready.");
  } else {
    Serial.println("\nWiFi offline (Local Alarm still works).");
  }
}

void loop() {
  int id = getFingerprintID();
  if (id > 0) {
    sosActive = !sosActive; // Toggle SOS ON / OFF

    if (sosActive) {
      Serial.println("SOS ACTIVATED!");
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(LED_PIN, HIGH);
      sendTelegram("SOS%20ALERT!%20Emergency%20triggered%20from%20SheSafe%20keychain.%20Live%20Location:%20" + locationLink);
    } else {
      Serial.println("SOS CANCELLED!");
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_PIN, LOW);
      sendTelegram("SAFE%20UPDATE:%20Previous%20SheSafe%20SOS%20alert%20was%20cancelled%20by%20user.");
    }
    delay(3000); // Prevents accidental double-trigger
  }
  delay(100);
}

int getFingerprintID() {
  if (finger.getImage() != FINGERPRINT_OK) return -1;
  if (finger.image2Tz() != FINGERPRINT_OK) return -1;
  if (finger.fingerFastSearch() != FINGERPRINT_OK) return -1;
  return finger.fingerID;
}