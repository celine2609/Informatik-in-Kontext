
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

// Display und Sensoren
U8G2_SSD1306_64X48_ER_F_HW_I2C display(
  U8G2_R0, U8X8_PIN_NONE
);

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
WebServer server(80);

// RGB-LED
#define LED_PIN 7
Adafruit_NeoPixel pixel(1, LED_PIN, NEO_GRB + NEO_KHZ800);

// Messwerte
float temperatur = 0;
float feuchte = 0;
float druck = 0;

// Zeitsteuerung
unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;

unsigned long letztesBlinken = 0;
const unsigned long BLINK_ABSTAND = 500;

bool ledAn = false;

// Messwerte erfassen
void messen() {
  temperatur = bmp.readTemperature();

  sensors_event_t f, t;
  aht.getEvent(&f, &t);

  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0;
}

// Luftfeuchtigkeit überprüfen
bool warnungAktiv() {
  return feuchte < 30 || feuchte > 60;
}

// Warnung durch rotes Blinken
void warnLED() {
  if (warnungAktiv()) {
    if (millis() - letztesBlinken >= BLINK_ABSTAND) {
      letztesBlinken = millis();
      ledAn = !ledAn;

      if (ledAn) {
        pixel.setPixelColor(0, pixel.Color(255, 0, 0));
      } else {
        pixel.setPixelColor(0, pixel.Color(0, 0, 0));
      }

      pixel.show();
    }
  } else {
    ledAn = false;
    pixel.clear();
    pixel.show();
  }
}

// Messwerte auf dem Display anzeigen
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  display.setCursor(0, 10);
  display.print(temperatur, 1);
  display.print(" C");

  display.setCursor(0, 21);
  display.print(feuchte, 1);
  display.print(" %");

  display.setCursor(0, 32);
  display.print(druck, 1);
  display.print(" hPa");

  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);

  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("Kein WLAN");
  }

  display.sendBuffer();
}

// Webseite erstellen
void sendeSeite() {
  String html = "<!DOCTYPE html>";
  html += "<html lang='de'>";
  html += "<head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta http-equiv='refresh' content='2'>";
  html += "<title>IniK-Box</title>";
  html += "</head><body>";

  html += "<h1>Meine IniK-Box</h1>";

  html += "<p>Temperatur: ";
  html += String(temperatur, 1);
  html += " &deg;C</p>";

  html += "<p>Luftfeuchtigkeit: ";
  html += String(feuchte, 1);
  html += " %</p>";

  html += "<p>Luftdruck: ";
  html += String(druck, 1);
  html += " hPa</p>";

  // Zusatzaufgabe: Warnung auf der Webseite
  if (feuchte < 30) {
    html += "<p style='color:red;'>";
    html += "<b>Warnung: Luftfeuchtigkeit zu niedrig!</b>";
    html += "</p>";
  } else if (feuchte > 60) {
    html += "<p style='color:red;'>";
    html += "<b>Warnung: Luftfeuchtigkeit zu hoch!</b>";
    html += "</p>";
  } else {
    html += "<p style='color:green;'>";
    html += "Luftfeuchtigkeit im optimalen Bereich.";
    html += "</p>";
  }

  html += "</body></html>";

  server.send(200, "text/html", html);
}

// Einrichtung
void setup() {
  Serial.begin(115200);

  Wire.begin(8, 10);
  display.begin();

  pixel.begin();
  pixel.setBrightness(30);
  pixel.clear();
  pixel.show();

  if (!aht.begin()) {
    Serial.println("AHT20 nicht gefunden!");
    while (true) {
      delay(1000);
    }
  }

  if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
    Serial.println("BMP280 nicht gefunden!");
    while (true) {
      delay(1000);
    }
  }

  // WLAN-Verbindung
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);

  Serial.println("WLAN-Verbindung wird aufgebaut");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine WLAN-Verbindung");
  }

  // Webserver starten
  server.on("/", sendeSeite);
  server.begin();

  messen();
  zeigeAufDisplay();
}

// Hauptprogramm
void loop() {
  server.handleClient();

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();

    messen();
    zeigeAufDisplay();
  }

  warnLED();
}
