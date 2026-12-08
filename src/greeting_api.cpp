#include <Arduino.h>
#include <WiFiS3.h>
#include <ArduinoJson.h>
#include "greeting_api.h"
#include "api_secrets.h"

static const char *HOST = "liveabodegreeter.com";
static int HTTPS_PORT = 443;
static long TIMEOUT_MS = 5000;

static WiFiSSLClient client; // needed becuase vercel doesn't allow straight http

// template values
static const Greeting GREETING_FAILED = {GREETING_ERROR, 0, 0, ""};
static const Greeting NOBODY_SELECTED = {GREETING_NONE, 0, 0, ""};

Greeting fetchGreeting()
{
    if (!client.connect(HOST, HTTPS_PORT)) {
        Serial.println("Greeting API: connection failed");
        return GREETING_FAILED;
    }

    // Request
    client.print("GET /api/greeting HTTP/1.0\r\n");
    client.print("Host: ");
    client.print(HOST);
    client.print("\r\n");
    client.print("device-token: " LAG_DEVICE_TOKEN "\r\n");
    client.print("Connection: close\r\n\r\n");

    client.setTimeout(TIMEOUT_MS);

    // Response
    String statusLine = client.readStringUntil('\n');
    if (statusLine.length() < 12) {
        Serial.println("Greeting API: no response");
        client.stop();
        return GREETING_FAILED;
    }
    // get the status code from substring
    int status = statusLine.substring(9, 12).toInt(); 

    // Skip header
    while (client.connected() || client.available()) {
        String line = client.readStringUntil('\n');
        if (line == "\r" || line.length() == 0) {
            break;
        }
    }

    // exit if request failed
    if (status != 200) {
        Serial.print("Greeting API: status ");
        Serial.println(status);
        client.stop();
        return GREETING_FAILED;
    }

    // else parse json
    JsonDocument body;
    DeserializationError err = deserializeJson(body, client);
    client.stop();

    if (err) {
        Serial.print("Greeting API: bad JSON: ");
        Serial.println(err.c_str());
        return GREETING_FAILED;
    }

    // A good response always has an "enter" key 
    // if it's missing the server failed or rejected the token
    if (!body.containsKey("enter")) {
        Serial.println("Greeting API: no enter key, likely a device token issue");
        return GREETING_FAILED;
    }

    if (body["enter"].isNull() || body["exit"].isNull()) {
        return NOBODY_SELECTED;
    }

    Greeting greeting = {GREETING_OK, body["enter"], body["exit"], body["initials"] | ""};

    Serial.print("Greeting API: ");
    Serial.print(body["name"] | "(no name)");
    Serial.print(" initials=");
    Serial.print(greeting.initials);
    Serial.print(" enter=");
    Serial.print(greeting.enterTrack);
    Serial.print(" exit=");
    Serial.println(greeting.exitTrack);

    return greeting;
}
