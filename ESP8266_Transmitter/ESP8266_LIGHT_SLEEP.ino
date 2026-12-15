// ESP8266 soil moisture node (CS615) - on-demand measurement via ESP-NOW
// Matches the Core2 receiver: receives {bool start}, replies {water_content_pct, battery_voltage}

#include <ESP8266WiFi.h>
#include <espnow.h>

// ---------- CONFIGURATION ----------
#define CS615_OUTPUT_PIN 5      // D1: sensor square-wave output
#define USE_ENABLE_PIN   0      // set to 1 if D2 (GPIO4) switches the sensor power/enable
#define ENABLE_PIN       4      // D2
#define USE_REAL_VCC     1      // 1 = read supply voltage (A0 must be left unconnected)
                                // 0 = battery_voltage is sent as 0.0

#define WARMUP_MS        300    // sensor settling time after power-on
#define SAMPLES          10     // number of periods to average
#define TIMEOUT_MS       1500   // give up if no valid pulses in this time
#define PERIOD_MIN_US    300
#define PERIOD_MAX_US    5000
#define WIFI_CHANNEL     1      // must match the Core2 (default STA channel is 1)

// MAC address of the M5Stack Core2 (print it from the Core2 Serial output)
uint8_t receiverMac[] = { 0xB0, 0xB2, 0x1C, 0x50, 0xF2, 0x44 };

#if USE_REAL_VCC
ADC_MODE(ADC_VCC);
#endif

// ---------- DATA STRUCTURES (must match the Core2) ----------
typedef struct __attribute__((packed)) {
  bool start;
} control_message;

typedef struct __attribute__((packed)) {
  float water_content_pct;
  float battery_voltage;
} struct_message;

struct_message dataToSend;

// ---------- STATE ----------
volatile unsigned long lastEdge = 0;
volatile unsigned long periodUs = 0;
volatile bool newPeriod = false;
volatile bool measureRequested = false;

// ---------- ISR: runs on every rising edge ----------
void IRAM_ATTR onEdge() {
  unsigned long now = micros();
  unsigned long p = now - lastEdge;
  lastEdge = now;                         // always update, so one bad pulse can't lock us out
  if (p >= PERIOD_MIN_US && p <= PERIOD_MAX_US) {
    periodUs = p;
    newPeriod = true;
  }
}

// ---------- ESP-NOW callbacks ----------
void OnDataRecv(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (len < sizeof(control_message)) return;
  if (data[0]) measureRequested = true;   // only set a flag; do the work in loop()
}

void OnDataSent(uint8_t *mac, uint8_t status) {
  Serial.println(status == 0 ? "Send status: Success" : "Send status: Failed");
}

// ---------- Helpers ----------
float readBatteryVoltage() {
#if USE_REAL_VCC
  return ESP.getVcc() / 1000.0;
#else
  return 0.0;
#endif
}

// Returns average period in ms, or -1 if no valid signal
float measureTauMs() {
#if USE_ENABLE_PIN
  digitalWrite(ENABLE_PIN, HIGH);
#endif
  delay(WARMUP_MS);

  noInterrupts();
  newPeriod = false;
  interrupts();

  float sum = 0;
  int n = 0;
  unsigned long t0 = millis();

  while (n < SAMPLES && (millis() - t0) < TIMEOUT_MS) {
    if (newPeriod) {
      noInterrupts();
      unsigned long p = periodUs;
      newPeriod = false;
      interrupts();
      sum += p;
      n++;
    }
    delay(1);
  }

#if USE_ENABLE_PIN
  digitalWrite(ENABLE_PIN, LOW);
#endif

  if (n == 0) return -1.0;
  return (sum / n) / 1000.0;
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(CS615_OUTPUT_PIN, INPUT);
#if USE_ENABLE_PIN
  pinMode(ENABLE_PIN, OUTPUT);
  digitalWrite(ENABLE_PIN, LOW);
#endif

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  wifi_set_channel(WIFI_CHANNEL);
  Serial.print("Node MAC: ");
  Serial.println(WiFi.macAddress());      // put this MAC in node1Mac / node2Mac on the Core2

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW init failed");
    ESP.restart();
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(OnDataRecv);
  esp_now_register_send_cb(OnDataSent);

  if (esp_now_add_peer(receiverMac, ESP_NOW_ROLE_COMBO, WIFI_CHANNEL, NULL, 0) != 0) {
    Serial.println("Failed to add peer");
    ESP.restart();
  }

  attachInterrupt(digitalPinToInterrupt(CS615_OUTPUT_PIN), onEdge, RISING);
  Serial.println("Node ready. Waiting for start command...");
}

void loop() {
  if (!measureRequested) {
    delay(20);
    return;
  }
  measureRequested = false;
  Serial.println("Start command received, measuring...");

  float tau_ms = measureTauMs();

  if (tau_ms < 0) {
    Serial.println("No valid signal from sensor");
    dataToSend.water_content_pct = -1.0;  // error marker shown on the Core2
  } else {
    // Verify these coefficients against your CS615 calibration sheet
    float theta_v = -0.207 + 0.097 * tau_ms + 0.288 * tau_ms * tau_ms;
    dataToSend.water_content_pct = constrain(theta_v * 100.0, 0.0, 100.0);
    Serial.printf("tau = %.3f ms -> %.1f %%\n", tau_ms, dataToSend.water_content_pct);
  }

  dataToSend.battery_voltage = readBatteryVoltage();
  esp_now_send(receiverMac, (uint8_t *)&dataToSend, sizeof(dataToSend));
}