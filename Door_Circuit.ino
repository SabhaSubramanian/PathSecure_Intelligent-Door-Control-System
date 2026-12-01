#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

//Pin Configurations
#define RELAY_PIN 23
#define RELAY_UNLOCK LOW
#define RELAY_LOCK   HIGH
#define LOCK 0
#define UNLOCK 1

//Message Structure
typedef struct {
  uint8_t command;
} Message;

Message receivedMessage;

//Relay Control
void lockDoor() {
  digitalWrite(RELAY_PIN, RELAY_LOCK);
  Serial.println("DOOR LOCKED");
}

void unlockDoor() {
  digitalWrite(RELAY_PIN, RELAY_UNLOCK);
  Serial.println("DOOR UNLOCKED");
}

//ESP_NOW Receive Callback
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {

  if (len != sizeof(Message)) {
    return;
  }
  memcpy(&receivedMessage, incomingData, sizeof(receivedMessage));
  if (receivedMessage.command == UNLOCK) {
    unlockDoor();
  }
  else if (receivedMessage.command == LOCK) {
    lockDoor();
  }
}

//Setup
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  // Initially keep the door locked
  lockDoor();
  // Initialize Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  // Use the same channel as handy circuit
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }
  // Register receive callback
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("Door circuit ready");
}

//Main Loop
void loop() {

}
