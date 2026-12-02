#include <DHT.h>
#include <SoftwareSerial.h>

#define DHTPIN 7
#define DHTTYPE DHT11

const int ledPin = 8;

SoftwareSerial BT(10, 11);
DHT dht(DHTPIN, DHTTYPE);

String command = "";

unsigned long previousMillis = 0;
const unsigned long interval = 2000;

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  dht.begin();

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  BT.println("Bluetooth System Ready!");
  BT.println("Send LED ON or LED OFF");
}

void loop() {

  // Receive Bluetooth commands
  while (BT.available()) {
    char receivedChar = BT.read();

    // Accept newline, carriage return, or process command
    // when a complete command has been received.
    if (receivedChar == '\n' || receivedChar == '\r') {
      processCommand();
    }
    else {
      command += receivedChar;

      // Avoid collecting unwanted characters indefinitely.
      if (command.length() > 30) {
        command = "";
      }

      // Process immediately when the command matches.
      String testCommand = command;
      testCommand.trim();
      testCommand.toUpperCase();

      if (testCommand == "LED ON" || testCommand == "LED OFF") {
        processCommand();
      }
    }
  }

  // Send DHT11 readings every 2 seconds
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      BT.println("DHT11 reading failed!");
    }
    else {
      BT.print("Temperature: ");
      BT.print(temperature);
      BT.print(" C | Humidity: ");
      BT.print(humidity);
      BT.println(" %");
    }
  }
}

void processCommand() {
  command.trim();
  command.toUpperCase();

  if (command == "LED ON") {
    digitalWrite(ledPin, HIGH);
    BT.println("LED is ON");
  }
  else if (command == "LED OFF") {
    digitalWrite(ledPin, LOW);
    BT.println("LED is OFF");
  }
  else if (command.length() > 0) {
    BT.print("Invalid command received: [");
    BT.print(command);
    BT.println("]");
  }

  command = "";
}