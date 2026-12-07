#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "secrets.h"

WiFiServer server(4533);
WiFiClient client;

double azCurrent = 0;
double elCurrent = 0;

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

void handleLineBuffer(char *line) {
  // respond with current position
  if (line[0] == 'p') {
    // Serial.println("Gpredict requested current position");
    client.printf("%.2f\n%.2f\n", azCurrent, elCurrent);
  }


  // new target positions requested
  else if (line[0] == 'P') {
    double azTarget;
    double elTarget;

    if (sscanf(line+1, "%lf %lf", &azTarget, &elTarget) == 2) {
      azCurrent = azTarget;
      elCurrent = elTarget;
      Serial.printf("Gpredict requested %.2f %.2f\n", azTarget, elTarget);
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
  int lineLen = 0;
  char lineBuffer[64];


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

  setupWifi();
}

void loop() {
  loopWifi();
}
