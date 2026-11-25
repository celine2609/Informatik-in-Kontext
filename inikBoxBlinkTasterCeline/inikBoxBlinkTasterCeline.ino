
/*
  IniK-Box – Aufgaben d, f und g
  Informatik im Kontext, WiSe 26/27

  Board: LOLIN C3 Mini
  Display: 64 x 48 Pixel

  Schwarzer Taster (GPIO 4): schneller blinken
  Roter Taster (GPIO 5): langsamer blinken
  RGB-LED (GPIO 7): Rot, Gruen, Blau

  Zusatzaufgabe:
  Am langsamsten Ende schaltet Rot das Blinken aus.
  Schwarz schaltet es wieder ein.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>

// Display
U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

// Anschluesse
const int PIN_SCHW = 4;
const int PIN_ROT = 5;
const int PIN_LED = 7;

// RGB-LED
Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);

// Blinksteuerung
unsigned long previousMillis = 0;
unsigned long interval = 300;

const unsigned long MIN_INTERVAL = 100;
const unsigned long MAX_INTERVAL = 2000;
const unsigned long SCHRITT = 100;

bool ledState = false;
bool blinkenAktiv = true;
int farbe = 0;

// Tasterzustand und Entprellung
bool schwarzVorher = HIGH;
bool rotVorher = HIGH;

bool schwarzStabil = HIGH;
bool rotStabil = HIGH;

unsigned long schwarzZeit = 0;
unsigned long rotZeit = 0;

const unsigned long entprellZeit = 30;

// LED-Farbe anzeigen
void zeigeFarbe() {
  if (!blinkenAktiv || !ledState) {
    led.clear();
  } else if (farbe == 0) {
    led.setPixelColor(0, led.Color(255, 0, 0));
  } else if (farbe == 1) {
    led.setPixelColor(0, led.Color(0, 255, 0));
  } else {
    led.setPixelColor(0, led.Color(0, 0, 255));
  }

  led.show();
}

void setup() {
  // I2C-Verbindung
  Wire.begin(8, 10);

  // Taster einrichten
  pinMode(PIN_SCHW, INPUT_PULLUP);
  pinMode(PIN_ROT, INPUT_PULLUP);

  // Display starten
  display.begin();
  display.clearBuffer();

  display.setFont(u8g2_font_6x10_tf);

  // Namen mittig anzeigen
  const char* name = "Celine";

  int x = (64 - display.getStrWidth(name)) / 2;

  display.setCursor(x, 27);
  display.print(name);
  display.sendBuffer();

  // LED starten
  led.begin();
  led.setBrightness(40);
  led.clear();
  led.show();
}

void loop() {
  unsigned long currentMillis = millis();

  // Taster auslesen
  bool schwarzJetzt = digitalRead(PIN_SCHW);
  bool rotJetzt = digitalRead(PIN_ROT);

  // Entprellzeit fuer schwarzen Taster
  if (schwarzJetzt != schwarzVorher) {
    schwarzZeit = currentMillis;
  }

  if (currentMillis - schwarzZeit >= entprellZeit) {
    if (schwarzJetzt != schwarzStabil) {
      schwarzStabil = schwarzJetzt;

      if (schwarzStabil == LOW) {

        // Blinken wieder einschalten
        if (!blinkenAktiv) {
          blinkenAktiv = true;
          interval = MAX_INTERVAL;
          previousMillis = currentMillis;
        }

        // Schneller blinken
        else if (interval > MIN_INTERVAL) {
          interval -= SCHRITT;
        }
      }
    }
  }

  // Entprellzeit fuer roten Taster
  if (rotJetzt != rotVorher) {
    rotZeit = currentMillis;
  }

  if (currentMillis - rotZeit >= entprellZeit) {
    if (rotJetzt != rotStabil) {
      rotStabil = rotJetzt;

      if (rotStabil == LOW && blinkenAktiv) {

        // Langsamer blinken
        if (interval < MAX_INTERVAL) {
          interval += SCHRITT;
        }

        // Zusatz: Blinken ausschalten
        else {
          blinkenAktiv = false;
          ledState = false;
          zeigeFarbe();
        }
      }
    }
  }

  // Letzte Tasterwerte merken
  schwarzVorher = schwarzJetzt;
  rotVorher = rotJetzt;

  // Blinken ohne delay()
  if (blinkenAktiv &&
      currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    ledState = !ledState;

    if (ledState) {
      farbe = (farbe + 1) % 3;
    }

    zeigeFarbe();
  }
}
