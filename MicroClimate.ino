// MicroClimate: always-on room monitor.
//  - reads the BME688 every minute and appends a row to the SD card
//  - serves the dashboard (index.html on the SD card) and its JSON API over Wi-Fi
//  - tracks when the PC is on from heartbeats sent by a script on the PC
//
// Expects your existing files: src/bme.h (init_bme), src/sd_handle.h (init_sd),
// src/password.h (const char* ssid, password).

// Libraries
#include "SPI.h"
#include <Arduino.h>
#include "FS.h"
#include "SD.h"
#include <WiFi.h>
#include "time.h"

// Custom files
#include "src/bme.h"
#include "src/sd_handle.h"
#include "src/password.h"   // Wi-Fi credentials (keep out of git)
#include "src/config.h"
#include "src/logger.h"
#include "src/web.h"

// SPI (shared by the BME688 and the SD card)
const int sck    = 6;
const int miso   = 2;
const int mosi   = 7;
const int sd_cs  = 21;
const int bme_cs = 19;

DFRobot_BME68x_SPI bme(bme_cs);

static uint32_t g_last_slot = 0;
static bool     g_latest_loaded = false;

// ---------------------------------------------------------------- Wi-Fi and time
static void wifi_start() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected, IP ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi not connected yet (will keep retrying)");
  }
}

static void wifi_watchdog() {
  static uint32_t last = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - last > 30000) {
    last = millis();
    Serial.println("Wi-Fi lost, reconnecting");
    WiFi.reconnect();
  }
}

static void time_start() {
  configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);   // system clock stays in UTC; SNTP re-syncs by itself
  uint32_t t0 = millis();
  while (!time_valid() && millis() - t0 < 10000) delay(200);
  setenv("TZ", TZ_STRING, 1);                     // only affects printing below
  tzset();
  if (time_valid()) {
    time_t n = time(nullptr);
    struct tm lt;
    localtime_r(&n, &lt);
    Serial.printf("Clock set: %04d-%02d-%02d %02d:%02d:%02d local\n",
                  lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec);
  } else {
    Serial.println("Clock not set yet; logging starts once NTP answers");
  }
}

// ---------------------------------------------------------------- sensor
static void take_sample() {
  // The gas heater is switched off in setup(), so a reading takes only a few tens of milliseconds.
  bme.startConvert();
  delay(250);
  bme.update();

  Reading r;
  r.t     = now_s();
  r.temp  = bme.readTemperature() / 100.0f;     // degrees C
  r.hum   = bme.readHumidity() / 1000.0f;       // % relative humidity
  r.pres  = bme.readPressure() / 100.0f;        // Pa to hPa
  r.valid = true;

  Serial.printf("t=%lu temp=%.2f C hum=%.1f %% pres=%.1f hPa\n",
                (unsigned long)r.t, r.temp, r.hum, r.pres);

  if (r.temp < -40 || r.temp > 85 || r.hum < 0 || r.hum > 100 || r.pres < 300 || r.pres > 1100) {
    Serial.println("Reading out of range, not logged");
    return;
  }
  if (!log_reading(r)) Serial.println("SD write failed");
}

// ---------------------------------------------------------------- main
void setup() {
  Serial.begin(9600);
  delay(2000);                       // lets the USB serial monitor reconnect after a reset

  // Keep both chip selects high so neither device listens while the other is initialised
  pinMode(sd_cs, OUTPUT);  digitalWrite(sd_cs, HIGH);
  pinMode(bme_cs, OUTPUT); digitalWrite(bme_cs, HIGH);

  init_sd(sck, miso, mosi, sd_cs);
  init_bme(sck, miso, mosi, bme_cs, bme);
  if (!bme.setGasHeater(0, 0)) Serial.println("Could not switch the gas heater off");   // no VOC measurement, no heater
  if (SD.cardType() == CARD_NONE) Serial.println("No SD card detected");
  logger_begin();

  wifi_start();
  time_start();
  web_begin();
  Serial.println("Web server started");
  if (WiFi.status() == WL_CONNECTED) { Serial.print("Try http://"); Serial.println(WiFi.localIP()); }
}

void loop() {
  server.handleClient();
  mdns_check();
  pc_tick();
  wifi_watchdog();

  if (time_valid()) {
    if (!g_latest_loaded) { load_latest(); g_latest_loaded = true; }

    // One sample per slot of the wall clock (every SAMPLE_INTERVAL_S seconds, on the minute for 60)
    uint32_t slot = now_s() / SAMPLE_INTERVAL_S;
    if (slot != g_last_slot) {
      g_last_slot = slot;
      take_sample();
    }
  }
  delay(2);
}