#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Keypad.h>

//Pin Configuration
#define BUZZER 25
#define LOCK_BUTTON 26
#define LOCK 0
#define UNLOCK 1

//Password
String password = "1234";
String enteredPassword = "";

//Keypad COnfiguration
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {13, 14, 16, 17};
byte colPins[COLS] = {18, 19, 21, 22};
Keypad keypad = Keypad(makeKeymap(keys),rowPins,colPins,ROWS,COLS);

//ESP-NOW Configuration
// Broadcast address: sends to ESP32 boards on channel 1
uint8_t receiverAddress[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

typedef struct {
  uint8_t command;
} Message;
Message message;

//Buttons
int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

//Send Command
void sendCommand(uint8_t cmd) {
  message.command = cmd;
  esp_err_t result = esp_now_send(
    receiverAddress,
    (uint8_t *)&message,
    sizeof(message)
  );

  if (result == ESP_OK) {
    Serial.println("Command transmitted");
  }
  else {
    Serial.println("Transmission failed");
  }
}

//Setup
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  pinMode(LOCK_BUTTON, INPUT_PULLUP);
  // Initialize Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  // Set communication channel
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }
  // Add broadcast peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr,
         receiverAddress, 6);
  peerInfo.channel = 1;
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Peer addition failed");
    return;
  }
  Serial.println("Handy circuit ready");
}

//Main Loop
void loop() {
  char key = keypad.getKey();
  if (key) {
    Serial.print("Key pressed: ");
    Serial.println(key);
    //Enter Key
    if (key == '#') {
      if (enteredPassword == password) {
        Serial.println("Correct Password");
        sendCommand(UNLOCK);
      }
      else {
        Serial.println("Incorrect Password");
        // Short buzzer indication
        digitalWrite(BUZZER, HIGH);
        delay(100);
        digitalWrite(BUZZER, LOW);
      }
      enteredPassword = "";
    }
    //Clear Key
    else if (key == '*') {
      enteredPassword = "";
      Serial.println("Password cleared");
    }

    //Store Password
    else {
      if (enteredPassword.length() < 8) {
        enteredPassword += key;
      }
    }
  }

  //Lock Button
  int buttonState = digitalRead(LOCK_BUTTON);
  if (buttonState != lastButtonState) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > debounceDelay) {
    static int previousStableState = HIGH;
    if (buttonState == LOW &&
        previousStableState == HIGH) {
      Serial.println("Lock button pressed");
      sendCommand(LOCK);
    }
    previousStableState = buttonState;
  }
  lastButtonState = buttonState;
}
