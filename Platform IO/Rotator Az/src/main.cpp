#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "secrets.h"
#include <Wire.h>
#include <FastAccelStepper.h>

FastAccelStepperEngine engine;
FastAccelStepper *stepper = nullptr;

WiFiServer server(4533);
WiFiClient client;

double azCurrent = 0;
double azTarget = 0;
double elCurrent = 0;
double elTarget = 0;

const float motorStepsPerRev = 200; // ?
const float microsteps = 8.0; // ?
const float gearRatio = 77.0 / 16.0;
const float stepsPerDeg = motorStepsPerRev * microsteps * gearRatio / 360.0;


int lineLen = 0;
char lineBuffer[64];

float readAS5600() {
  Wire.beginTransmission(0x36);
  Wire.write(0x0C);
  Wire.endTransmission(false);
  Wire.requestFrom(0x36, (uint8_t)2);

  uint16_t high = Wire.read();
  uint16_t low = Wire.read();
  uint16_t raw = ((high << 8) | low) & 0x0FFF;

  float degrees = raw * 360.0 / 4096.0;
  return degrees;
}

void setupWifi() {
  WiFi.begin(WiFi_SSID, WiFi_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected");
  Serial.println(WiFi.localIP());

  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  MDNS.begin("rotator");

  server.begin();
}

void setupTMC() {
  engine.init();
  stepper = engine.stepperConnectToPin(15);

  if (!stepper) {
    Serial.println("stepper failed to init");
    return;
  }

  stepper->setDirectionPin(16);
  stepper->setEnablePin(7);
  stepper->setAutoEnable(true);

  stepper->setSpeedInHz(2000);
  stepper->setAcceleration(4000);

  stepper->setCurrentPosition(0);
}

void moveToAz(double az) {
  if (!stepper) {
    return;
  }

  if (!stepper->isRunning()) {
    azCurrent = readAS5600();
    stepper->setCurrentPosition((int32_t)(azCurrent * stepsPerDeg));
  }

  int32_t targetSteps = (int32_t)(az * stepsPerDeg);
  stepper->moveTo(targetSteps);
}

void handleLineBuffer(char *line) {
  // respond with current position
  if (line[0] == 'p') {
    // Serial.println("Gpredict requested current position");
    client.printf("%.2f\n%.2f\n", azCurrent, elCurrent);
  }


  // new target positions requested
  else if (line[0] == 'P') {

    if (sscanf(line+1, "%lf %lf", &azTarget, &elTarget) == 2) {
      elCurrent = elTarget;
      // Serial.printf("Gpredict requested %.2f %.2f\n", azTarget, elTarget);
      if (stepper) {
        moveToAz(azTarget);
      }

      client.print("RPRT 0\n");
    }
    else {
      // sscanf failed and couldn't read numbers
      client.print("RPRT -1\n");
    }
  }

  // Stop
  else if (line[0] == 'S') {
    client.print("RPRT 0\n");
  }
}

void loopWifi() {


  if (!client || !client.connected()) {
    client = server.available();
    if (client) {
      Serial.println("Client connected!");
    }
  }

  while (client && client.available()) {
    char c = client.read();

    if (c == '\n') {
      // end of command
      // terminate the string and handle it
      lineBuffer[lineLen] = '\0';

      if (lineLen > 0) {
        // run parsing function
        handleLineBuffer(lineBuffer);
      }

      // reset lineLen
      lineLen = 0;
    }
    else if (lineLen < (int)sizeof(lineBuffer) - 1) {
      // keep collecting letters
      lineBuffer[lineLen] = c;
      lineLen++;
    }
  }

  // client.print("RPRT 0\n");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(41, 42);

  setupTMC();
  setupWifi();

  azTarget = readAS5600();
}

void loop() {
  loopWifi();
  azCurrent = readAS5600();
  Serial.printf("%.1f %.1f\n", azCurrent, azTarget);
}
