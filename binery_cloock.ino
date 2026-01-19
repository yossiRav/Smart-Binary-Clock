#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <RTClib.h>

// --- Network Settings ---
// Note: It is recommended to move these to a secrets.h file before pushing to GitHub
const char* ssid     = "";// enter your wifi
const char* password = ""// enter password

// --- Time Settings for Israel (GMT+2) ---
const long  gmtOffset_sec = 7200;      
const int   daylightOffset_sec = 0;     // Set to 3600 during Daylight Saving Time (Summer)
const char* ntpServer = "pool.ntp.org";

// --- Pin Definitions (74HC595 Shift Registers) ---
const int DATA_PIN  = 13; // DS
const int LATCH_PIN = 27; // STCP (Connected to GPIO 27)
const int CLOCK_PIN = 14; // SHCP

// --- System Variables ---
RTC_DS3231 rtc;
bool rtcFound = false;
unsigned long lastSyncMillis = 0;
const unsigned long SYNC_INTERVAL = 24 * 60 * 60 * 1000; // 24 hours in milliseconds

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

  // Initial synchronization with NTP server
  syncTimeWithNTP();
}

void loop() {
  // Check if 24 hours have passed for a re-sync
  if (millis() - lastSyncMillis >= SYNC_INTERVAL) {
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
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    
    struct tm ti;
    if (getLocalTime(&ti)) {
      lastSyncMillis = millis(); // Update last successful sync timestamp
      Serial.println("Time synced successfully!");
      
      // Update RTC hardware backup if available
      if (rtcFound) {
        rtc.adjust(DateTime(ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, 
                            ti.tm_hour, ti.tm_min, ti.tm_sec));
        Serial.println("RTC backup updated.");
      }
    }
    
    // Disconnect and turn off WiFi to save power and reduce electronic noise
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF); 
  } else {
    Serial.println("\nWiFi failed. Using internal clock or RTC.");
  }
}