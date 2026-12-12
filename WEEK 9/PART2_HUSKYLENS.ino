
#include <SoftwareSerial.h>
#include "HUSKYLENS.h"

HUSKYLENS huskylens;

// RX = D4, TX = D5
SoftwareSerial mySerial(4, 5);

// RGB LED pins
const int redPin = 9;
const int greenPin = 10;
const int bluePin = 11;

void setup()
{
  Serial.begin(115200);
  mySerial.begin(9600);

  // Set RGB LED pins as OUTPUT
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  // Turn off RGB LED initially
  digitalWrite(redPin, LOW);
  digitalWrite(greenPin, LOW);
  digitalWrite(bluePin, LOW);

  Serial.println("Starting HuskyLens...");

  while (!huskylens.begin(mySerial))
  {
    Serial.println("HuskyLens not connected!");
    delay(1000);
  }

  Serial.println("HuskyLens Connected!");
  Serial.println("Waiting for Color Detection...");
}

void loop()
{
  if (!huskylens.request())
  {
    Serial.println("Request failed!");
    delay(500);
    return;
  }

  bool colorDetected = false;

  while (huskylens.available())
  {
    HUSKYLENSResult result = huskylens.read();

    if (result.command == COMMAND_RETURN_BLOCK)
    {
      if (result.ID == 1 || result.ID == 2 || result.ID == 3)
      {
        colorDetected = true;

        Serial.println("--------------------");

        Serial.print("Detected Color ID: ");
        Serial.println(result.ID);

        if (result.ID == 1)
        {
          Serial.println("Color: RED");

          digitalWrite(redPin, HIGH);
          digitalWrite(greenPin, LOW);
          digitalWrite(bluePin, LOW);
        }
        else if (result.ID == 2)
        {
          Serial.println("Color: BLUE");

          digitalWrite(redPin, LOW);
          digitalWrite(greenPin, LOW);
          digitalWrite(bluePin, HIGH);
        }
        else if (result.ID == 3)
        {
          Serial.println("Color: GREEN");

          digitalWrite(redPin, LOW);
          digitalWrite(greenPin, HIGH);
          digitalWrite(bluePin, LOW);
        }

        Serial.print("X Coordinate: ");
        Serial.println(result.xCenter);

        Serial.print("Y Coordinate: ");
        Serial.println(result.yCenter);

        Serial.println("--------------------");
      }
    }
  }

  // Turn off RGB LED when no learned color is detected
  if (!colorDetected)
  {
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, LOW);
  }

  delay(200);
}
