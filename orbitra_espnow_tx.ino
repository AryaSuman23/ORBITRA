#include <ESP8266WiFi.h>
#include <espnow.h>
#include <user_interface.h>
#include <Wire.h>
#include <math.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>

#define WIFI_CHANNEL 1

#define MPU_ADDR 0x68
#define ACCEL_SCALE 16384.0
#define GYRO_SCALE 131.0

// MPU6500: SDA = D6, SCL = D1
#define MPU_SDA D6
#define MPU_SCL D1

// BMP280: SDA = D2, SCL = D3
#define BMP_SDA D2
#define BMP_SCL D3

// DHT11: DATA = D4
#define DHTPIN D4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// GPS TX -> ESP8266 D5 (GPIO14)
TinyGPSPlus gps;
SoftwareSerial gpsSerial(D5, -1);

// BMP280
Adafruit_BMP280 bmp;
bool bmpReady = false;

uint8_t receiverMAC[] = {
  0x24, 0xD7, 0xEB, 0xCD, 0x36, 0xE4
};

struct SensorPacket {
  uint32_t packetNo;
  float temperature;
  float humidity;

  float ax;
  float ay;
  float az;
  float totalAcc;

  float gx;
  float gy;
  float gz;

  float roll;
  float pitch;

  double latitude;
  double longitude;
  float altitude;
  float speed;
  uint32_t satellites;
  uint8_t gpsFix;

  // BMP280 telemetry
  float bmpTemperature;
  float pressure;
  float bmpAltitude;
};

SensorPacket data;
uint32_t packetCount = 0;

float roll = 0.0;
float pitch = 0.0;
unsigned long lastTime;

void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

byte readRegister(byte reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, (uint8_t)1);

  if (Wire.available()) {
    return Wire.read();
  }

  return 0xFF;
}

bool readMPU(int16_t &ax, int16_t &ay, int16_t &az,
             int16_t &gx, int16_t &gy, int16_t &gz) {

  // Select MPU I2C pins
  Wire.begin(MPU_SDA, MPU_SCL);
  Wire.setClock(100000);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  uint8_t received = Wire.requestFrom(MPU_ADDR, (uint8_t)14);

  if (received < 14) {
    while (Wire.available()) {
      Wire.read();
    }
    return false;
  }

  ax = (int16_t)((Wire.read() << 8) | Wire.read());
  ay = (int16_t)((Wire.read() << 8) | Wire.read());
  az = (int16_t)((Wire.read() << 8) | Wire.read());

  Wire.read();
  Wire.read();

  gx = (int16_t)((Wire.read() << 8) | Wire.read());
  gy = (int16_t)((Wire.read() << 8) | Wire.read());
  gz = (int16_t)((Wire.read() << 8) | Wire.read());

  return true;
}

void readBMP280() {
  if (!bmpReady) {
    data.bmpTemperature = 0.0;
    data.pressure = 0.0;
    data.bmpAltitude = 0.0;
    return;
  }

  // Select BMP I2C pins
  Wire.begin(BMP_SDA, BMP_SCL);
  Wire.setClock(100000);

  data.bmpTemperature = bmp.readTemperature();
  data.pressure = bmp.readPressure() / 100.0F;
  data.bmpAltitude = bmp.readAltitude(1013.25F);
}

void onSent(uint8_t *mac, uint8_t status) {
  Serial.println(status == 0
    ? "Packet sent successfully"
    : "Packet send failed");
}

void setup() {
  Serial.begin(115200);

  // Initialize DHT11 on D4
  dht.begin();
  delay(2000);

  // GPS initialization
  gpsSerial.begin(9600);

  Serial.println();
  Serial.println("NEO-6M GPS initialized");
  Serial.println("Waiting for GPS data...");

  // Initialize MPU6500 on D6, D1
  Wire.begin(MPU_SDA, MPU_SCL);
  Wire.setClock(100000);

  Serial.println();
  Serial.println("MPU sensor starting...");

  byte who = readRegister(0x75);

  Serial.print("WHO_AM_I = 0x");
  Serial.println(who, HEX);

  if (who != 0x70) {
    Serial.println("MPU6500 not detected!");
    while (1) {
      delay(1000);
    }
  }

  writeRegister(0x6B, 0x00);
  writeRegister(0x1C, 0x00);
  writeRegister(0x1B, 0x00);

  delay(100);

  Serial.println("MPU6500 initialized!");

  // Initialize BMP280 on D2, D3
  Wire.begin(BMP_SDA, BMP_SCL);
  Wire.setClock(100000);

  Serial.println();
  Serial.println("BMP280 sensor starting...");

  if (bmp.begin(0x76)) {
    bmpReady = true;
  } else if (bmp.begin(0x77)) {
    bmpReady = true;
  }

  if (bmpReady) {
    bmp.setSampling(
      Adafruit_BMP280::MODE_NORMAL,
      Adafruit_BMP280::SAMPLING_X2,
      Adafruit_BMP280::SAMPLING_X16,
      Adafruit_BMP280::FILTER_X16,
      Adafruit_BMP280::STANDBY_MS_500
    );

    Serial.println("BMP280 initialized successfully!");
  } else {
    Serial.println("WARNING: BMP280 not detected!");
    Serial.println("Continuing without BMP280 readings.");
  }

  // Re-select MPU pins before the main loop starts
  Wire.begin(MPU_SDA, MPU_SCL);
  Wire.setClock(100000);

  lastTime = millis();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  wifi_set_channel(WIFI_CHANNEL);

  Serial.print("Transmitter MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(onSent);

  if (esp_now_add_peer(receiverMAC, ESP_NOW_ROLE_SLAVE,
                       WIFI_CHANNEL, nullptr, 0) != 0) {
    Serial.println("Failed to add receiver peer");
    return;
  }

  Serial.println("DHT11 + MPU6500 + BMP280 + GPS + ESP-NOW transmitter ready");
}

void loop() {
  // Read GPS data continuously
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  int16_t axRaw, ayRaw, azRaw;
  int16_t gxRaw, gyRaw, gzRaw;

  if (!readMPU(axRaw, ayRaw, azRaw, gxRaw, gyRaw, gzRaw)) {
    Serial.println("MPU sensor read failed");
    delay(2000);
    return;
  }

  float ax = axRaw / ACCEL_SCALE;
  float ay = ayRaw / ACCEL_SCALE;
  float az = azRaw / ACCEL_SCALE;

  float gx = gxRaw / GYRO_SCALE;
  float gy = gyRaw / GYRO_SCALE;
  float gz = gzRaw / GYRO_SCALE;

  float totalAcc = sqrt(ax * ax + ay * ay + az * az);

  float accelRoll = atan2(ay, az) * 180.0 / PI;

  float accelPitch = atan2(
    -ax,
    sqrt(ay * ay + az * az)
  ) * 180.0 / PI;

  unsigned long currentTime = millis();
  float dt = (currentTime - lastTime) / 1000.0;
  lastTime = currentTime;

  roll += gx * dt;
  pitch += gy * dt;

  float alpha = 0.98;

  roll = alpha * roll + (1.0 - alpha) * accelRoll;
  pitch = alpha * pitch + (1.0 - alpha) * accelPitch;

  data.packetNo = ++packetCount;

  // Read actual DHT11 temperature and humidity
  float dhtTemperature = dht.readTemperature();
  float dhtHumidity = dht.readHumidity();

  if (!isnan(dhtTemperature) && !isnan(dhtHumidity)) {
    data.temperature = dhtTemperature;
    data.humidity = dhtHumidity;
  }

  // MPU telemetry
  data.ax = ax;
  data.ay = ay;
  data.az = az;
  data.totalAcc = totalAcc;

  data.gx = gx;
  data.gy = gy;
  data.gz = gz;

  data.roll = roll;
  data.pitch = pitch;

  // BMP280 telemetry
  readBMP280();

  // GPS telemetry
  data.gpsFix = gps.location.isValid() ? 1 : 0;
  data.latitude = gps.location.isValid() ? gps.location.lat() : 0.0;
  data.longitude = gps.location.isValid() ? gps.location.lng() : 0.0;
  data.altitude = gps.altitude.isValid() ? gps.altitude.meters() : 0.0;
  data.speed = gps.speed.isValid() ? gps.speed.kmph() : 0.0;
  data.satellites = gps.satellites.isValid() ? gps.satellites.value() : 0;

  // Send telemetry over ESP-NOW
  uint8_t result = esp_now_send(
    receiverMAC,
    (uint8_t *)&data,
    sizeof(data)
  );

  // Serial output
  Serial.print("Packet #");
  Serial.print(data.packetNo);

  Serial.print(" | Temperature: ");
  Serial.print(data.temperature);
  Serial.print(" C | Humidity: ");
  Serial.print(data.humidity);
  Serial.print(" %");

  Serial.print(" | Acc X: ");
  Serial.print(data.ax, 3);
  Serial.print(" Y: ");
  Serial.print(data.ay, 3);
  Serial.print(" Z: ");
  Serial.print(data.az, 3);
  Serial.print(" | Total Acc: ");
  Serial.print(data.totalAcc, 3);

  Serial.print(" | Gyro X: ");
  Serial.print(data.gx, 2);
  Serial.print(" Y: ");
  Serial.print(data.gy, 2);
  Serial.print(" Z: ");
  Serial.print(data.gz, 2);

  Serial.print(" | Roll: ");
  Serial.print(data.roll, 2);
  Serial.print(" Pitch: ");
  Serial.print(data.pitch, 2);

  Serial.print(" | BMP Temperature: ");
  Serial.print(data.bmpTemperature, 2);
  Serial.print(" C | Pressure: ");
  Serial.print(data.pressure, 2);
  Serial.print(" hPa | BMP Altitude: ");
  Serial.print(data.bmpAltitude, 2);
  Serial.print(" m");

  Serial.print(" | GPS Fix: ");
  Serial.print(data.gpsFix);

  if (data.gpsFix) {
    Serial.print(" | Latitude: ");
    Serial.print(data.latitude, 6);

    Serial.print(" | Longitude: ");
    Serial.print(data.longitude, 6);

    Serial.print(" | GPS Altitude: ");
    Serial.print(data.altitude, 2);
    Serial.print(" m");

    Serial.print(" | Speed: ");
    Serial.print(data.speed, 2);
    Serial.print(" km/h");
  } else {
    Serial.print(" | Waiting for GPS fix");
  }

  Serial.print(" | Satellites: ");
  Serial.print(data.satellites);

  Serial.print(" | Queue result: ");
  Serial.println(result == 0 ? "OK" : "ERROR");

  delay(2000);
}
