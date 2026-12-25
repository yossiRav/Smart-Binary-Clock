#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <RTClib.h>
#include <sys/time.h>
#include <esp_sntp.h>

// --- Network Settings ---
// Credentials live in secrets.h (not committed). Create it with:
//   #define WIFI_SSID     "your-2.4GHz-network"
//   #define WIFI_PASSWORD "your-password"
// Note: the ESP32 supports 2.4 GHz networks only.
#include "secrets.h"
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// --- Time Settings for Israel ---
// POSIX TZ string: IST (UTC+2) / IDT (UTC+3), switches automatically.
// DST starts the Friday before the last Sunday of March at 02:00,
// ends the last Sunday of October at 02:00.
const char* timeZone  = "IST-2IDT,M3.4.4/26,M10.5.0";
const char* ntpServer = "pool.ntp.org";

// --- Pin Definitions (74HC595 Shift Registers) ---
const int DATA_PIN  = 13; // DS
const int LATCH_PIN = 27; // STCP (Connected to GPIO 27)
const int CLOCK_PIN = 14; // SHCP

// --- System Variables ---
RTC_DS3231 rtc;
bool rtcFound = false;
unsigned long lastSyncMillis = 0;
const unsigned long SYNC_INTERVAL  = 24UL * 60 * 60 * 1000; // 24 hours after a successful sync
const unsigned long RETRY_INTERVAL = 60UL * 60 * 1000;      // 1 hour after a failed sync
const unsigned long NTP_TIMEOUT_MS = 30UL * 1000;           // wait up to 30 s for the NTP reply
unsigned long nextSyncDelay = SYNC_INTERVAL;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- Binary Clock Booting ---");

  // Initialize pins and clear LEDs immediately to prevent current spikes
  pinMode(DATA_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  clearDisplay(); 

  // Attempt to initialize RTC (Non-blocking: program continues even if RTC fails)
  if (!rtc.begin()) {
    Serial.println("RTC not found. Running in WiFi-only mode.");
  } else {
    rtcFound = true;
    Serial.println("RTC initialized successfully.");
  }

  // Apply time zone before anything else so RTC fallback uses local time correctly
  setenv("TZ", timeZone, 1);
  tzset();

  // Load time from RTC first, so the clock shows the time even without Wi-Fi
  if (rtcFound) setSystemTimeFromRTC();

  // Initial synchronization with NTP server
  syncTimeWithNTP();
}

void loop() {
  // Check if 24 hours have passed for a re-sync
  if (millis() - lastSyncMillis >= nextSyncDelay) {
    Serial.println("Scheduled daily sync...");
    syncTimeWithNTP();
  }

  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    static int lastSec = -1;
    // Update only when the second changes
    if (timeinfo.tm_sec != lastSec) {
      lastSec = timeinfo.tm_sec;
      
      // Update physical LED display
      updateDisplay(timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      
      // Print time to Serial Monitor for debugging
      Serial.printf("Time: %02d:%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    }
  }
  
  delay(50); // Small delay for system stability
}

// Function to turn off all LEDs
void clearDisplay() {
  digitalWrite(LATCH_PIN, LOW);
  for(int i=0; i<3; i++) shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, 0);
  digitalWrite(LATCH_PIN, HIGH);
}

// Function to update the Binary display via Shift Registers
void updateDisplay(byte hours, byte minutes, byte seconds) {
  digitalWrite(LATCH_PIN, LOW);
  
  // Shift out data based on daisy-chain order: Seconds -> Minutes -> Hours
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, seconds); // Register 3
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, minutes); // Register 2
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, hours);   // Register 1
  
  digitalWrite(LATCH_PIN, HIGH);
}

// Function to synchronize system time with NTP servers
void syncTimeWithNTP() {
  Serial.printf("Connecting to %s ", ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  // Try to connect for up to 10 seconds (20 * 500ms)
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected. Syncing time...");
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    configTzTime(timeZone, ntpServer);

    // Wait for a real NTP reply (not just any valid system time, which may come from the RTC)
    // Note: reading COMPLETED resets the status, so read it once per loop and keep the result
    bool synced = false;
    unsigned long start = millis();
    while (!synced && millis() - start < NTP_TIMEOUT_MS) {
      synced = (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED);
      if (!synced) delay(200);
    }

    struct tm ti;
    if (synced && getLocalTime(&ti)) {
      lastSyncMillis = millis();
      nextSyncDelay = SYNC_INTERVAL;
      Serial.printf("Time synced successfully! %02d:%02d:%02d (%s)\n",
                    ti.tm_hour, ti.tm_min, ti.tm_sec, ti.tm_isdst > 0 ? "summer time" : "winter time");
      
      // Update RTC hardware backup if available
      if (rtcFound) {
        rtc.adjust(DateTime(ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, 
                            ti.tm_hour, ti.tm_min, ti.tm_sec));
        Serial.println("RTC backup updated.");
      }
    } else {
      Serial.println("NTP did not answer. Keeping current time, retrying in 1 hour.");
      lastSyncMillis = millis();
      nextSyncDelay = RETRY_INTERVAL;
    }
    
    // Disconnect and turn off WiFi to save power and reduce electronic noise
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF); 
  } else {
    Serial.println("\nWiFi failed. Using internal clock or RTC. Retrying in 1 hour.");
    lastSyncMillis = millis();
    nextSyncDelay = RETRY_INTERVAL;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
}

// Set the ESP32 system clock from the DS3231 (which stores local time)
void setSystemTimeFromRTC() {
  if (rtc.lostPower()) {
    Serial.println("RTC lost power - its time is not valid yet.");
    return;
  }
  DateTime now = rtc.now();
  struct tm t = {};
  t.tm_year  = now.year() - 1900;
  t.tm_mon   = now.month() - 1;
  t.tm_mday  = now.day();
  t.tm_hour  = now.hour();
  t.tm_min   = now.minute();
  t.tm_sec   = now.second();
  t.tm_isdst = -1; // let the TZ rules decide
  struct timeval tv = { mktime(&t), 0 };
  settimeofday(&tv, nullptr);
  Serial.printf("System time set from RTC: %02d:%02d:%02d\n", t.tm_hour, t.tm_min, t.tm_sec);
}