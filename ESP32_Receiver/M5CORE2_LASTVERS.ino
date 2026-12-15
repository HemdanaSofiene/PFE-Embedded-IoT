#define LGFX_M5STACK_CORE2
#define M5_CORE2

#include <M5Unified.h>
#include <WiFi.h>
#include <esp_now.h>
#include "esp_wifi.h"

// --- MAC ADDRESSES ---
static uint8_t node1Mac[] = {0x8C, 0xAA, 0xB5, 0x09, 0x00, 0x15};
static uint8_t node2Mac[] = {0x08, 0xF9, 0xE0, 0x6B, 0x36, 0x0B};

// --- Data Structures ---
struct struct_message {
  float water_content_pct;
  float battery_voltage;
};

struct control_message {
  bool start;
};

// --- Global State ---
static struct_message data1 = {0, 0};
static struct_message data2 = {0, 0};
static bool valid1 = false;
static bool valid2 = false;
volatile bool newDataReceived = false;

// =============================
//        UI DISPLAY
// =============================
void drawUI() {
  Serial.println(" drawUI() called");
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);

  // Header
  M5.Display.setCursor(10, 10);
  M5.Display.println("Soil Monitor");

  // Node 1
  M5.Display.setCursor(10, 40);
  M5.Display.print("Node 1: ");
  if (valid1) {
    char buf[40];
    snprintf(buf, sizeof(buf), "%.1f%% | %.2fV", data1.water_content_pct, data1.battery_voltage);
    M5.Display.print(buf);
  } else {
    M5.Display.print("Waiting...");
  }

  // Node 2
  M5.Display.setCursor(10, 70);
  M5.Display.print("Node 2: ");
  if (valid2) {
    char buf[40];
    snprintf(buf, sizeof(buf), "%.1f%% | %.2fV", data2.water_content_pct, data2.battery_voltage);
    M5.Display.print(buf);
  } else {
    M5.Display.print("Waiting...");
  }

  // Buttons
  M5.Display.fillRoundRect(20, 120, 120, 40, 8, TFT_DARKGREEN);
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.drawCentreString("Start N1", 80, 130, 2);

  M5.Display.fillRoundRect(180, 120, 120, 40, 8, TFT_DARKGREEN);
  M5.Display.drawCentreString("Start N2", 240, 130, 2);

  Serial.println(" drawUI() finished");
}

// =============================
//       ESP-NOW CALLBACK
// =============================
void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  Serial.printf(" Received ESP-NOW packet (%d bytes)\n", len);

  if (len == sizeof(struct_message)) {
    struct_message msg;
    memcpy(&msg, data, sizeof(msg));
    Serial.printf(" Parsed Data: Water=%.1f%% | Battery=%.2fV\n", msg.water_content_pct, msg.battery_voltage);

    // Print MAC of sender
    Serial.print("Sender MAC: ");
    for (int i = 0; i < 6; i++) {
      Serial.printf("%02X", info->src_addr[i]);
      if (i < 5) Serial.print(":");
    }
    Serial.println();

    if (memcmp(info->src_addr, node1Mac, 6) == 0) {
      data1 = msg;
      valid1 = true;
      Serial.println(" Assigned to Node 1");
    } else if (memcmp(info->src_addr, node2Mac, 6) == 0) {
      data2 = msg;
      valid2 = true;
      Serial.println(" Assigned to Node 2");
    } else {
      Serial.println(" Unknown sender");
    }

    newDataReceived = true;
  } else {
    Serial.println(" Received data is too small!");
  }
}

// =============================
//         SEND COMMAND
// =============================
void sendCommand(const uint8_t* mac) {
  control_message cmd = {.start = true};
  esp_err_t result = esp_now_send(mac, (uint8_t*)&cmd, sizeof(cmd));
  if (result == ESP_OK) {
    Serial.println(" Send Status: Success ");
  } else {
    Serial.printf(" Error sending command: %d\n", result);
  }
}

void setup() {
  M5.begin();
  M5.Display.setRotation(1);
  Serial.begin(115200);
  delay(100);

  WiFi.mode(WIFI_STA);

  // Print MAC address of Core2
  uint8_t mac[6];
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  Serial.printf(" M5Core2 MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  // ESP-NOW INIT
  if (esp_now_init() != ESP_OK) {
    Serial.println(" ESP-NOW init failed!");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  // Add Node 1
  esp_now_peer_info_t peerInfo = {};
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  memcpy(peerInfo.peer_addr, node1Mac, 6);
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println(" Failed to add Node 1");
  }

  // Add Node 2
  memcpy(peerInfo.peer_addr, node2Mac, 6);
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println(" Failed to add Node 2");
  }

  drawUI();
}

void loop() {
  M5.update();

  if (newDataReceived) {
    drawUI();
    newDataReceived = false;
  }

  if (M5.Touch.getCount()) {
    auto p = M5.Touch.getDetail(0);
    if (p.wasPressed()) {
      Serial.printf("Touch at x=%d y=%d\n", p.x, p.y);
      if (p.x > 20 && p.x < 140 && p.y > 120 && p.y < 160) {
        Serial.println(" Requesting measurement from Node 1");
        sendCommand(node1Mac);
      } else if (p.x > 180 && p.x < 300 && p.y > 120 && p.y < 160) {
        Serial.println(" Requesting measurement from Node 2");
        sendCommand(node2Mac);
      }
    }
  }

  delay(50);
}
