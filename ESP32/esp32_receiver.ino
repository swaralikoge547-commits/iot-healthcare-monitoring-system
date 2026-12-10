#include <WiFi.h>
#include <HTTPClient.h>

// ============================================================================
// CONFIGURATION
// ============================================================================

// Set false to test Mega <-> ESP32 communication without Wi-Fi.
// Set true after entering your Wi-Fi credentials.
#define ENABLE_WIFI false

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ThingSpeak Write API Key
// Keep "NONE" for serial communication testing.
const String THINGSPEAK_API_KEY = "NONE";

// ESP32 UART2 pins
// Mega TX2 (D16) -> ESP32 RX2 (GPIO 16)
// Mega RX2 (D17) <- ESP32 TX2 (GPIO 17)

const int RX2_PIN = 16;
const int TX2_PIN = 17;

// ============================================================================
// TELEMETRY VARIABLES
// ============================================================================

float roomTempC = 0.0;
float bodyTempC = 0.0;

int heartRateBPM = 0;
int ecgValue = 0;

String ecgStatus = "UNKNOWN";

unsigned long lastWifiRetryMs = 0;

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================

void processMegaPacket(const String& packet);
void connectToWiFi();
bool uploadTelemetry();

// ============================================================================
// SETUP
// ============================================================================

void setup() {

  Serial.begin(115200);

  // Initialize Serial2 at 9600 baud to match Arduino Mega
  Serial2.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);
  Serial2.setTimeout(100);

  Serial.println(F("\n[ESP32] Secondary Telemetry Node Booting..."));

#if ENABLE_WIFI

  connectToWiFi();

#else

  Serial.println(
    F("[ESP32] Offline Serial Test Mode (ENABLE_WIFI = false)")
  );

  Serial2.println("ESP32 Test Ready");

#endif
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {

  // 1. Listen for incoming CSV packets from Arduino Mega

  if (Serial2.available() > 0) {

    String incoming = Serial2.readStringUntil('\n');
    incoming.trim();

    if (incoming.length() > 0) {
      processMegaPacket(incoming);
    }
  }

  // 2. Auto-reconnect Wi-Fi every 10 seconds if disconnected

#if ENABLE_WIFI

  if (WiFi.status() != WL_CONNECTED &&
      (millis() - lastWifiRetryMs >= 10000)) {

    lastWifiRetryMs = millis();

    Serial.println(F("[ESP32] Wi-Fi dropped. Reconnecting..."));

    WiFi.reconnect();
  }

#endif
}

// ============================================================================
// CSV PARSING & RESPONSE LOGIC
// Format: DATA,roomTemp,bodyTemp,bpm,ecgVal,ecgStatus
// ============================================================================

void processMegaPacket(const String& packet) {

  Serial.print(F("[RX<-MEGA] "));
  Serial.println(packet);

  if (!packet.startsWith("DATA,")) {

    Serial.println(F("[ESP32] Ignored unrecognized packet."));
    return;
  }

  int c1 = packet.indexOf(',');
  int c2 = packet.indexOf(',', c1 + 1);
  int c3 = packet.indexOf(',', c2 + 1);
  int c4 = packet.indexOf(',', c3 + 1);
  int c5 = packet.indexOf(',', c4 + 1);

  if (c1 < 0 || c2 < 0 || c3 < 0 || c4 < 0 || c5 < 0) {

    Serial.println(F("[ESP32] Malformed CSV packet."));

    Serial2.println("ERR: Bad Packet ");

    return;
  }

  // Extract values from CSV packet

  roomTempC = packet.substring(c1 + 1, c2).toFloat();

  bodyTempC = packet.substring(c2 + 1, c3).toFloat();

  heartRateBPM = packet.substring(c3 + 1, c4).toInt();

  ecgValue = packet.substring(c4 + 1, c5).toInt();

  ecgStatus = packet.substring(c5 + 1);

  // Display received values on Serial Monitor

  Serial.println(F("----- Parsed Vitals -----"));

  Serial.print(F("Room Temp : "));
  Serial.print(roomTempC, 1);
  Serial.println(F(" C"));

  Serial.print(F("Body Temp : "));
  Serial.print(bodyTempC, 1);
  Serial.println(F(" C"));

  Serial.print(F("Heart Rate: "));
  Serial.print(heartRateBPM);
  Serial.println(F(" BPM"));

  Serial.print(F("ECG Raw    : "));
  Serial.println(ecgValue);

  Serial.print(F("ECG Status: "));
  Serial.println(ecgStatus);

  Serial.println(F("-------------------------"));

  // Push to cloud or acknowledge in offline test mode

  if (uploadTelemetry()) {

    Serial2.println("UPLOAD_OK");

    Serial.println(F("[TX->MEGA] UPLOAD_OK"));
  }
}

// ============================================================================
// WI-FI CONNECTION
// ============================================================================

void connectToWiFi() {

  Serial.print(F("[ESP32] Connecting to Wi-Fi: "));
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED &&
         (millis() - startAttempt < 10000)) {

    delay(250);

    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.print(F("[ESP32] Connected! IP: "));
    Serial.println(WiFi.localIP());

    Serial2.println("WiFi Connected ");

  } else {

    Serial.println(
      F("[ESP32] Wi-Fi timeout. Will retry in loop.")
    );

    Serial2.println("WiFi Offline    ");
  }
}

// ============================================================================
// TELEMETRY UPLOAD
// ============================================================================

bool uploadTelemetry() {

#if !ENABLE_WIFI

  // Offline serial test mode
  // Confirms packet receipt directly

  return true;

#else

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println(F("[ESP32] Upload skipped: Wi-Fi offline."));

    Serial2.println("WiFi Offline    ");

    return false;
  }

  // If no ThingSpeak key is configured,
  // acknowledge Wi-Fi link readiness.

  if (THINGSPEAK_API_KEY == "NONE" ||
      THINGSPEAK_API_KEY.length() < 8) {

    return true;
  }

  // Encode ECG status numerically:
  // 1 = OK, 2 = NOISY, 0 = FAULT

  int ecgCode =
    (ecgStatus == "OK") ? 1 :
    (ecgStatus == "NOISY" ? 2 : 0);

  String url =
    "http://api.thingspeak.com/update?api_key=" +
    THINGSPEAK_API_KEY +

    "&field1=" + String(roomTempC, 1) +
    "&field2=" + String(bodyTempC, 1) +
    "&field3=" + String(heartRateBPM) +
    "&field4=" + String(ecgValue) +
    "&field5=" + String(ecgCode);

  HTTPClient http;

  http.begin(url);

  int httpCode = http.GET();

  http.end();

  if (httpCode == 200) {

    Serial.println(F("[ESP32] ThingSpeak HTTP 200 OK"));

    return true;

  } else {

    Serial.print(F("[ESP32] HTTP Error: "));
    Serial.println(httpCode);

    Serial2.println("Cloud Err:" + String(httpCode));

    return false;
  }

#endif
}
