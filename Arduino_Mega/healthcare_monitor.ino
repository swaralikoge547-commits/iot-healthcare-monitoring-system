#include <Wire.h>
#include <LiquidCrystal.h>
#include <LiquidCrystal_I2C.h>

// ============================================================================
// CONFIGURATION FLAGS
// ============================================================================

#define SIMULATE_ECG_FAULT true
#define HAS_EXTERNAL_TEMP_SENSOR true

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

// 1. 16-Pin Parallel LCD (RS, E, D4, D5, D6, D7)
LiquidCrystal lcdParallel(2, 3, 4, 5, 6, 7);

// 2. I2C 16x2 LCD
// Change address to 0x3F if your LCD does not display anything.
LiquidCrystal_I2C lcdI2C(0x27, 16, 2);

// 3. Sensors
const int LM35_ROOM_PIN = A0;
const int POT_PIN = A1;
const int TEMP_BODY_PIN = A2;
const int PULSE_PIN = A3;
const int ECG_PIN = A4;

const int ECG_LO_PLUS = 22;
const int ECG_LO_MINUS = 23;

// 4. Buzzer and switches
const int BUZZER_PIN = 8;

const int SW1_TEMP_PIN = 9;
const int SW2_PULSE_PIN = 10;
const int SW3_ECG_PIN = 11;
const int SW4_WIFI_PIN = 12;

// ============================================================================
// SYSTEM STATE & SENSOR VARIABLES
// ============================================================================

enum SystemMode {
  MODE_DASHBOARD,
  MODE_TEMP,
  MODE_PULSE,
  MODE_ECG,
  MODE_WIFI
};

SystemMode currentMode = MODE_DASHBOARD;

float roomTempC = 0.0;
float bodyTempC = 0.0;
int potVal = 0;

// Pulse sensor processing
const int PULSE_THRESHOLD = 550;

bool pulseDetected = false;
unsigned long lastBeatTime = 0;

int bpmReadings[4] = {0, 0, 0, 0};
int bpmIndex = 0;
int heartRateBPM = 0;
int rawPulseVal = 0;

// ============================================================================
// ECG SIMULATION & FAULT STATE
// ============================================================================

const int ecgWaveform[] = {
  512, 514, 520, 528, 522, 512, 510, 495,
  465, 690, 840, 410, 470, 512, 515, 522,
  538, 555, 560, 548, 530, 518, 512, 512, 512
};

const int ECG_WAVE_LEN =
  sizeof(ecgWaveform) / sizeof(ecgWaveform[0]);

int ecgWaveIdx = 0;
int ecgValue = 512;

enum EcgState {
  ECG_OK,
  ECG_UNSTABLE,
  ECG_FAULT
};

EcgState ecgStatus = ECG_OK;

unsigned long ecgModeStartTime = 0;
bool ecgFaultBeeped = false;

// ============================================================================
// SWITCH DEBOUNCING
// ============================================================================

const int switchPins[4] = {
  SW1_TEMP_PIN,
  SW2_PULSE_PIN,
  SW3_ECG_PIN,
  SW4_WIFI_PIN
};

bool lastSwitchRead[4] = {HIGH, HIGH, HIGH, HIGH};
bool switchState[4] = {HIGH, HIGH, HIGH, HIGH};

unsigned long lastDebounce[4] = {0, 0, 0, 0};

const unsigned long DEBOUNCE_MS = 50;

// ============================================================================
// NON-BLOCKING TIMERS
// ============================================================================

unsigned long lastTempReadMs = 0;
unsigned long lastPulseReadMs = 0;
unsigned long lastEcgStepMs = 0;
unsigned long lastDisplayMs = 0;
unsigned long lastEspPushMs = 0;

String espStatusText = "ESP32 Standby  ";

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================

float readAveragedLM35(int pin);
void readAnalogSensors();
void samplePulseSensor(unsigned long now);
void updateECG(unsigned long now);
void handleSwitches(unsigned long now);
void onSwitchPressed(int idx, unsigned long now);
void sendTelemetryToESP32();
void readESP32Ack();
void updateParallelLCD();
void updateI2CLCD();
void triggerBuzzer(int durationMs);

// ============================================================================
// SETUP
// ============================================================================

void setup() {

  Serial.begin(115200);

  // Serial2: TX2 = Pin 16, RX2 = Pin 17
  Serial2.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  for (int i = 0; i < 4; i++) {
    pinMode(switchPins[i], INPUT_PULLUP);
  }

  pinMode(ECG_LO_PLUS, INPUT);
  pinMode(ECG_LO_MINUS, INPUT);

  // Initialize parallel LCD
  lcdParallel.begin(16, 2);
  lcdParallel.clear();

  lcdParallel.setCursor(0, 0);
  lcdParallel.print("MEGA MASTER NODE");

  lcdParallel.setCursor(0, 1);
  lcdParallel.print("16-Pin LCD Ready");

  // Initialize I2C LCD
  lcdI2C.init();
  lcdI2C.backlight();
  lcdI2C.clear();

  lcdI2C.setCursor(0, 0);
  lcdI2C.print("Health Monitor ");

  lcdI2C.setCursor(0, 1);
  lcdI2C.print("I2C LCD Ready    ");

  triggerBuzzer(80);
  delay(80);
  triggerBuzzer(80);

  delay(1200);

  lcdParallel.clear();
  lcdI2C.clear();

  ecgModeStartTime = millis();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {

  unsigned long now = millis();

  // 1. Sample pulse sensor every 10ms
  if (now - lastPulseReadMs >= 10) {
    lastPulseReadMs = now;
    samplePulseSensor(now);
  }

  // 2. Update ECG every 35ms
  if (now - lastEcgStepMs >= 35) {
    lastEcgStepMs = now;
    updateECG(now);
  }

  // 3. Read temperature sensors every 500ms
  if (now - lastTempReadMs >= 500) {
    lastTempReadMs = now;
    readAnalogSensors();
  }

  // 4. Handle switches
  handleSwitches(now);

  // 5. Check ESP32 acknowledgement
  readESP32Ack();

  // 6. Refresh displays every 300ms
  if (now - lastDisplayMs >= 300) {
    lastDisplayMs = now;

    updateParallelLCD();
    updateI2CLCD();
  }

  // 7. Send telemetry every 5 seconds
  if (now - lastEspPushMs >= 5000) {
    lastEspPushMs = now;
    sendTelemetryToESP32();
  }
}

// ============================================================================
// ANALOG SENSORS (LM35 AVERAGING + POT)
// ============================================================================

float readAveragedLM35(int pin) {

  long sum = 0;

  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
  }

  float avgRaw = sum / 10.0;
  float voltage = avgRaw * (5.0 / 1023.0);

  return voltage * 100.0;
}

void readAnalogSensors() {

  roomTempC = readAveragedLM35(LM35_ROOM_PIN);

  if (HAS_EXTERNAL_TEMP_SENSOR) {
    bodyTempC = readAveragedLM35(TEMP_BODY_PIN);
  } else {
    bodyTempC = roomTempC;
  }

  potVal = analogRead(POT_PIN);
}

// ============================================================================
// PULSE SENSOR (BPM DETECTION)
// ============================================================================

void samplePulseSensor(unsigned long now) {

  rawPulseVal = analogRead(PULSE_PIN);

  // Detect rising edge above threshold
  if (rawPulseVal > PULSE_THRESHOLD &&
      !pulseDetected &&
      (now - lastBeatTime > 300)) {

    pulseDetected = true;

    unsigned long ibi = now - lastBeatTime;
    lastBeatTime = now;

    if (ibi >= 350 && ibi <= 1500) {

      int instantBPM = 60000 / ibi;

      bpmReadings[bpmIndex] = instantBPM;
      bpmIndex = (bpmIndex + 1) % 4;

      int total = 0;
      int validCount = 0;

      for (int i = 0; i < 4; i++) {

        if (bpmReadings[i] > 0) {
          total += bpmReadings[i];
          validCount++;
        }
      }

      if (validCount > 0) {
        heartRateBPM = total / validCount;
      }
    }
  }

  if (rawPulseVal < PULSE_THRESHOLD - 30) {
    pulseDetected = false;
  }

  // Clear BPM if no heartbeat detected for 3.5 seconds
  if (now - lastBeatTime > 3500) {
    heartRateBPM = 0;
  }
}

// ============================================================================
// ECG LOGIC (SIMULATED WAVEFORM + FAULT DEMO)
// ============================================================================

void updateECG(unsigned long now) {

#if SIMULATE_ECG_FAULT

  unsigned long elapsed = now - ecgModeStartTime;

  if (elapsed < 6000) {

    // Phase 1: Clean P-QRS-T waveform
    ecgStatus = ECG_OK;

    int jitter = random(-6, 7);

    ecgValue = ecgWaveform[ecgWaveIdx] + jitter;

    ecgWaveIdx = (ecgWaveIdx + 1) % ECG_WAVE_LEN;

    ecgFaultBeeped = false;

  } else if (elapsed < 10000) {

    // Phase 2: Noisy signal
    ecgStatus = ECG_UNSTABLE;

    int noise = random(-160, 160);

    ecgValue = constrain(
      ecgWaveform[ecgWaveIdx] + noise,
      0,
      1023
    );

    ecgWaveIdx = (ecgWaveIdx + 1) % ECG_WAVE_LEN;

  } else {

    // Phase 3: Signal lost / wiring fault
    ecgStatus = ECG_FAULT;

    ecgValue = (random(0, 10) > 8) ? 1023 : 0;

    if (currentMode == MODE_ECG && !ecgFaultBeeped) {
      triggerBuzzer(200);
      ecgFaultBeeped = true;
    }
  }

  // Send ECG values to Serial Plotter in ECG mode
  if (currentMode == MODE_ECG) {
    Serial.println(ecgValue);
  }

#else

  // Physical AD8232 ECG module read
  if (digitalRead(ECG_LO_PLUS) == 1 ||
      digitalRead(ECG_LO_MINUS) == 1) {

    ecgStatus = ECG_FAULT;
    ecgValue = 0;

  } else {

    ecgStatus = ECG_OK;
    ecgValue = analogRead(ECG_PIN);
  }

#endif
}

// ============================================================================
// SWITCH HANDLING
// ============================================================================

void handleSwitches(unsigned long now) {

  for (int i = 0; i < 4; i++) {

    bool reading = digitalRead(switchPins[i]);

    if (reading != lastSwitchRead[i]) {
      lastDebounce[i] = now;
    }

    if ((now - lastDebounce[i]) > DEBOUNCE_MS) {

      if (reading != switchState[i]) {

        switchState[i] = reading;

        if (switchState[i] == LOW) {
          onSwitchPressed(i, now);
        }
      }
    }

    lastSwitchRead[i] = reading;
  }
}

void onSwitchPressed(int idx, unsigned long now) {

  triggerBuzzer(60);

  switch (idx) {

    case 0:
      // SW1: Temperature mode
      currentMode = MODE_TEMP;
      Serial.println(F("[MODE] Temperature Detail"));
      break;

    case 1:
      // SW2: Pulse mode
      currentMode = MODE_PULSE;
      Serial.println(F("[MODE] Pulse Detail"));
      break;

    case 2:
      // SW3: ECG mode
      currentMode = MODE_ECG;
      ecgModeStartTime = now;
      ecgFaultBeeped = false;

      Serial.println(F("[MODE] ECG Monitoring Started"));
      break;

    case 3:
      // SW4: Send data to ESP32
      currentMode = MODE_WIFI;
      espStatusText = "Sending to ESP..";
      sendTelemetryToESP32();
      break;
  }
}

// ============================================================================
// ESP32 COMMUNICATION (SERIAL2)
// ============================================================================

void sendTelemetryToESP32() {

  const char* ecgTag =
    (ecgStatus == ECG_OK) ? "OK" :
    (ecgStatus == ECG_UNSTABLE) ? "NOISY" :
    "FAULT";

  // CSV packet format:
  // DATA,roomTemp,bodyTemp,bpm,ecgValue,ecgStatus

  Serial2.print("DATA,");
  Serial2.print(roomTempC, 1);
  Serial2.print(",");

  Serial2.print(bodyTempC, 1);
  Serial2.print(",");

  Serial2.print(heartRateBPM);
  Serial2.print(",");

  Serial2.print(ecgValue);
  Serial2.print(",");

  Serial2.println(ecgTag);

  Serial.print(F("[TX->ESP32] "));

  Serial.print(roomTempC, 1);
  Serial.print(F("C | "));

  Serial.print(bodyTempC, 1);
  Serial.print(F("C | "));

  Serial.print(heartRateBPM);
  Serial.print(F(" BPM | ECG: "));

  Serial.println(ecgTag);
}

void readESP32Ack() {

  if (Serial2.available() > 0) {

    String reply = Serial2.readStringUntil('\n');
    reply.trim();

    if (reply == "UPLOAD_OK") {

      espStatusText = "Cloud Sync: OK ";

      triggerBuzzer(50);
      delay(40);
      triggerBuzzer(100);

    } else if (reply.length() > 0) {

      espStatusText = reply.substring(0, 16);
    }
  }
}

// ============================================================================
// DUAL DISPLAY MANAGEMENT
// ============================================================================

// Display 1: Parallel LCD - Core vitals dashboard

void updateParallelLCD() {

  lcdParallel.setCursor(0, 0);

  lcdParallel.print("R:");
  lcdParallel.print(roomTempC, 1);
  lcdParallel.print("C B:");
  lcdParallel.print(bodyTempC, 1);
  lcdParallel.print("C ");

  lcdParallel.setCursor(0, 1);

  lcdParallel.print("BPM:");

  if (heartRateBPM > 0) {
    lcdParallel.print(heartRateBPM);
    lcdParallel.print("     ");
  } else {
    lcdParallel.print("--- ");
  }

  lcdParallel.setCursor(9, 1);

  if (ecgStatus == ECG_OK) {
    lcdParallel.print("ECG:OK ");
  }
  else if (ecgStatus == ECG_UNSTABLE) {
    lcdParallel.print("ECG:ERR");
  }
  else {
    lcdParallel.print("ECG:FLT");
  }
}

// Display 2: I2C LCD - Mode-specific information

void updateI2CLCD() {

  switch (currentMode) {

    case MODE_DASHBOARD:

      lcdI2C.setCursor(0, 0);
      lcdI2C.print("MEGA MAIN ACTIVE");

      lcdI2C.setCursor(0, 1);
      lcdI2C.print("Press SW1 - SW4 ");

      break;

    case MODE_TEMP:

      lcdI2C.setCursor(0, 0);
      lcdI2C.print("IO LM35: ");
      lcdI2C.print(roomTempC, 1);
      lcdI2C.print((char)223);
      lcdI2C.print("C ");

      lcdI2C.setCursor(0, 1);
      lcdI2C.print("Body T : ");
      lcdI2C.print(bodyTempC, 1);
      lcdI2C.print((char)223);
      lcdI2C.print("C ");

      break;

    case MODE_PULSE:

      lcdI2C.setCursor(0, 0);
      lcdI2C.print("Pulse Raw: ");
      lcdI2C.print(rawPulseVal);
      lcdI2C.print("    ");

      lcdI2C.setCursor(0, 1);
      lcdI2C.print("Heart: ");

      if (heartRateBPM > 0) {
        lcdI2C.print(heartRateBPM);
        lcdI2C.print(" BPM    ");
      } else {
        lcdI2C.print("Place Fgr");
      }

      break;

    case MODE_ECG:

      if (ecgStatus == ECG_OK) {

        lcdI2C.setCursor(0, 0);
        lcdI2C.print("ECG: ACTIVE (OK)");

        lcdI2C.setCursor(0, 1);
        lcdI2C.print("Signal: ");
        lcdI2C.print(ecgValue);
        lcdI2C.print(" mV   ");

      } else if (ecgStatus == ECG_UNSTABLE) {

        lcdI2C.setCursor(0, 0);
        lcdI2C.print("ECG: NOISY SIG! ");

        lcdI2C.setCursor(0, 1);
        lcdI2C.print("Check Leads: ");
        lcdI2C.print(ecgValue);
        lcdI2C.print(" ");

      } else {

        lcdI2C.setCursor(0, 0);
        lcdI2C.print("ECG: SIGNAL LOST");

        lcdI2C.setCursor(0, 1);
        lcdI2C.print("Wiring/HW Fault ");
      }

      break;

    case MODE_WIFI:

      lcdI2C.setCursor(0, 0);
      lcdI2C.print("ESP32 Secondary ");

      lcdI2C.setCursor(0, 1);
      lcdI2C.print(espStatusText);
      lcdI2C.print("                ");

      break;
  }
}

// ============================================================================
// BUZZER FUNCTION
// ============================================================================

void triggerBuzzer(int durationMs) {

  digitalWrite(BUZZER_PIN, HIGH);
  delay(durationMs);
  digitalWrite(BUZZER_PIN, LOW);
}
