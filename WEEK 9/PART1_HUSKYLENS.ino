
#include <SoftwareSerial.h>
#include "HUSKYLENS.h"

HUSKYLENS huskylens;

// RX = D4, TX = D5
SoftwareSerial mySerial(4, 5);

void setup()
{
  Serial.begin(115200);
  mySerial.begin(9600);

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

  while (huskylens.available())
  {
    HUSKYLENSResult result = huskylens.read();

    if (result.command == COMMAND_RETURN_BLOCK)
    {
      if (result.ID == 1 || result.ID == 2 || result.ID == 3)
      {
        Serial.println("--------------------");

        Serial.print("Detected Color ID: ");
        Serial.println(result.ID);

        if (result.ID == 1)
        {
          Serial.println("Color: RED");
        }
        else if (result.ID == 2)
        {
          Serial.println("Color: BLUE");
        }
        else if (result.ID == 3)
        {
          Serial.println("Color: GREEN");
        }

        Serial.print("X Coordinate: ");
        Serial.println(result.xCenter);

        Serial.print("Y Coordinate: ");
        Serial.println(result.yCenter);

        Serial.println("--------------------");
      }
    }
  }

  delay(200);
}
