
#include <MBModbusRTUSlave.h>
#include <MPU6050.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <DHT.h>
#include <math.h>

// =====================================
// PIN DEFINITIONS
// =====================================

#define DHTPIN 4
#define DHTTYPE DHT11

#define RELAY_PIN 7

#define LIDAR_RX 2
#define LIDAR_TX 3

// =====================================
// SENSOR OBJECTS
// =====================================

DHT dht(DHTPIN, DHTTYPE);
MPU6050 mpu;

SoftwareSerial lidarSerial(LIDAR_RX, LIDAR_TX);

// =====================================
// MODBUS CONFIGURATION
// =====================================

const uint16_t REGISTER_COUNT = 10;

MBModbusRTUSlave modbus(1, &Serial, 0, REGISTER_COUNT);

// Register map:
// 0 = Temperature x 10
// 1 = Humidity x 10
// 2 = LiDAR distance (cm)
// 3 = MPU6050 Accel X + 32768
// 4 = Pump state (0 OFF, 1 ON)
// 5 = Water level (%)
// 6 = Tilt angle x 10
// 7 = LiDAR valid (0 invalid, 1 valid)
// 8 = DHT valid (0 invalid, 1 valid)

// =====================================
// SYSTEM SETTINGS
// =====================================

// CHANGE THIS to your actual tank height
const float TANK_HEIGHT_CM = 30.0;

// Automatic pump thresholds
const float LOW_LEVEL = 30.0;
const float HIGH_LEVEL = 90.0;

// Maximum allowed tank tilt
const float MAX_TILT = 15.0;

// Relay logic
// Change these if your relay is active-LOW
const int PUMP_ON = HIGH;
const int PUMP_OFF = LOW;

// =====================================
// VARIABLES
// =====================================

unsigned long previousMillis = 0;
const unsigned long interval = 500;

uint16_t lidarDistance = 0;
uint16_t lidarStrength = 0;

bool lidarValid = false;
bool dhtValid = false;
bool pumpState = false;

float temperature = 0;
float humidity = 0;
float waterLevel = 0;
float tiltAngle = 0;

// =====================================
// TF-LUNA READING
// =====================================

void readTFLuna() {

  static uint8_t frame[9];
  static uint8_t index = 0;

  while (lidarSerial.available()) {

    uint8_t data = lidarSerial.read();

    if (index == 0 && data != 0x59) {
      continue;
    }

    frame[index++] = data;

    if (index == 2 && frame[1] != 0x59) {
      index = 0;
      continue;
    }

    if (index == 9) {

      uint8_t checksum = 0;

      for (int i = 0; i < 8; i++) {
        checksum += frame[i];
      }

      if (checksum == frame[8]) {

        lidarDistance =
          frame[2] + (frame[3] << 8);

        lidarStrength =
          frame[4] + (frame[5] << 8);

        lidarValid = (
          lidarDistance > 0 &&
          lidarDistance <= TANK_HEIGHT_CM + 10
        );
      }

      index = 0;
    }
  }
}

// =====================================
// READ SENSORS
// =====================================

void readSensors() {

  // DHT11
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  dhtValid = !isnan(temp) && !isnan(hum);

  if (dhtValid) {
    temperature = temp;
    humidity = hum;
  }

  // MPU6050
  int16_t ax, ay, az;

  mpu.getAcceleration(&ax, &ay, &az);

  float x = ax;
  float y = ay;
  float z = az;

  tiltAngle =
    atan2(sqrt(x * x + y * y), abs(z))
    * 180.0 / PI;

  // Water level calculation
  if (lidarValid) {

    waterLevel =
      ((TANK_HEIGHT_CM - lidarDistance)
      / TANK_HEIGHT_CM) * 100.0;

    waterLevel = constrain(waterLevel, 0, 100);
  }

  // Update Modbus registers
  if (dhtValid) {
    modbus.writeRegister(0, (uint16_t)(temperature * 10));
    modbus.writeRegister(1, (uint16_t)(humidity * 10));
  }

  modbus.writeRegister(2, lidarDistance);

  modbus.writeRegister(
    3,
    (uint16_t)((long)ax + 32768L)
  );

  modbus.writeRegister(5, (uint16_t)waterLevel);

  modbus.writeRegister(
    6,
    (uint16_t)(tiltAngle * 10)
  );

  modbus.writeRegister(7, lidarValid ? 1 : 0);
  modbus.writeRegister(8, dhtValid ? 1 : 0);
}

// =====================================
// AUTOMATIC PUMP CONTROL
// =====================================

void controlPump() {

  // Safety condition 1:
  // Stop if LiDAR reading is invalid
  if (!lidarValid) {
    pumpState = false;
  }

  // Safety condition 2:
  // Stop if tank is tilted
  else if (tiltAngle > MAX_TILT) {
    pumpState = false;
  }

  else {

    // Start filling when water is low
    if (waterLevel <= LOW_LEVEL) {
      pumpState = true;
    }

    // Stop filling when tank is nearly full
    else if (waterLevel >= HIGH_LEVEL) {
      pumpState = false;
    }
  }

  digitalWrite(
    RELAY_PIN,
    pumpState ? PUMP_ON : PUMP_OFF
  );

  modbus.writeRegister(4, pumpState ? 1 : 0);
}

// =====================================
// SETUP
// =====================================

void setup() {

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, PUMP_OFF);

  Serial.begin(9600);
  modbus.begin(9600);

  dht.begin();

  lidarSerial.begin(115200);

  Wire.begin();
  mpu.initialize();

  for (int i = 0; i < REGISTER_COUNT; i++) {
    modbus.writeRegister(i, 0);
  }

  modbus.writeRegister(3, 32768);

  pumpState = false;
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Respond to Raspberry Pi Modbus requests
  modbus.readRegisters();

  // Read LiDAR continuously
  readTFLuna();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    readSensors();

    controlPump();
  }
}
