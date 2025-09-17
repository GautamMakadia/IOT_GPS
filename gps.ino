/*
 * WebSocketClient.ino
 *
 *  Created on: 24.05.2015
 *
 */

#include <Arduino.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

static const int RXPin = 16, TXPin = 17;
static const uint32_t GPSBaud = 9600;

// The TinyGPSPlus object
TinyGPSPlus gps;

WiFiMulti WiFiMulti;
WebSocketsClient webSocket;

const unsigned long interval = 5000;
unsigned long lastSendTime = millis();

HardwareSerial ss(2);

void hexdump(const void *mem, uint32_t len, uint8_t cols = 16)
{
    const uint8_t *src = (const uint8_t *)mem;
    Serial.printf("\n[HEXDUMP] Address: 0x%08X len: 0x%X (%d)", (ptrdiff_t)src, len, len);
    for (uint32_t i = 0; i < len; i++)
    {
        if (i % cols == 0)
        {
            Serial.printf("\n[0x%08X] 0x%08X: ", (ptrdiff_t)src, i);
        }
        Serial.printf("%02X ", *src);
        src++;
    }
    Serial.printf("\n");
}

void webSocketEvent(WStype_t type, uint8_t *payload, size_t length)
{
    JsonDocument init;
    String output;
    switch (type)
    {
    case WStype_DISCONNECTED:
        Serial.printf("[WSc] Disconnected!\n");
        break;
    case WStype_CONNECTED:
        Serial.printf("[WSc] Connected to url: %s\n", payload);
        init["msg"] = "Connected";
        init["connection"] = "sensor";
        serializeJson(init, output);
        webSocket.sendTXT(output);

        break;

    case WStype_TEXT:
        Serial.printf("[WSc] get text: %s\n", payload);

        webSocket.sendTXT(payload);
        break;
    case WStype_BIN:
        Serial.printf("[WSc] get binary length: %u\n", length);
        hexdump(payload, length);

        break;
    case WStype_ERROR:
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
    case WStype_FRAGMENT:
    case WStype_FRAGMENT_FIN:
        break;
    }
}

void setup()
{
    Serial.begin(9600);

    Serial.setDebugOutput(true);

    Serial.println();
    Serial.println();
    Serial.println();

    for (uint8_t t = 4; t > 0; t--)
    {
        Serial.printf("[SETUP] BOOT WAIT %d...\n", t);
        Serial.flush();
        delay(1000);
    }

    WiFiMulti.addAP("Botmg3002", "botmg3002");
    // WiFiMulti.addAP("DAKSH", "SD@223211f");

    // WiFi.disconnect();
    while (WiFiMulti.run() != WL_CONNECTED)
    {
        delay(100);
    }

    // server address, port and URL
    webSocket.begin("98.82.63.26", 8081, "/");

    // event handler
    webSocket.onEvent(webSocketEvent);

    // try ever 5000 again if connection has failed
    webSocket.setReconnectInterval(5000);

    ss.begin(GPSBaud, SERIAL_8N1, RXPin, TXPin);
}

void loop()
{
    webSocket.loop();

    while (ss.available() > 0)
    {
        if (gps.encode(ss.read()))
        {
            if (millis() - lastSendTime >= interval)
            {
                String output = displayInfo();
                webSocket.sendTXT(output);
                lastSendTime = millis();
            }
        }
    }
}

String displayInfo()
{
    double lat = gps.location.lat();
    double lng = gps.location.lng();

    JsonDocument gpsJson;
    gpsJson["source"] = "sensor";
    gpsJson["lat"] = lat;
    gpsJson["lng"] = lng;

    String output;

    serializeJson(gpsJson, output);

    Serial.print(F("Location: "));
    Serial.print(lat, 6);
    Serial.print(F(","));
    Serial.print(lng, 6);
    Serial.println();

    return output;
}
