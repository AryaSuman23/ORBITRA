
#include <WiFi.h>

void setup() {
  Serial.begin(115200);

  // Initialize Wi-Fi in Station mode
  WiFi.mode(WIFI_STA);

  delay(1000);

  // Read ESP32 MAC address
  String macAddress = WiFi.macAddress();

  Serial.println("================================");
  Serial.println("     ORBITRA'26 - ESP32");
  Serial.println("       MAC ADDRESS");
  Serial.println("================================");

  Serial.print("Receiver MAC Address: ");
  Serial.println(macAddress);

  Serial.println("================================");
}

void loop() {
  // MAC address is printed once during setup
}
