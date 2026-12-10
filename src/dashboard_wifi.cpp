#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include <atomic>


#include "dashboard_wifi.h"
#include "wifi_credentials.h"
#include "lvgl.h"
#include "ui.h"

// ----------------------------------------------------
// Wi-Fi credentials
// ----------------------------------------------------

// ----------------------------------------------------
// Time configuration
// ----------------------------------------------------

// Eastern Time with automatic daylight-saving handling.
const char* TIME_ZONE = "EST5EDT,M3.2.0,M11.1.0";

// NTP servers
const char* NTP_SERVER_1 = "pool.ntp.org";
const char* NTP_SERVER_2 = "time.nist.gov";

static std::atomic<bool> timeSynchronized{false};
static bool syncInProgress = false;
static unsigned long syncStartTime = 0;

void onTimeSynchronized(struct timeval* tv)
{
    (void)tv;

    timeSynchronized.store(true);

    Serial.println("NTP CALLBACK: Time synchronized.");
}

void initWiFi()
{
    Serial.println("Initializing WiFi...");

    WiFi.mode(WIFI_STA);

// Scan for nearby Wi-Fi networks
Serial.println("Scanning for WiFi networks...");

int networkCount = WiFi.scanNetworks();

Serial.print("Networks found: ");
Serial.println(networkCount);

for(int i = 0; i < networkCount; i++)
{
    Serial.print("Network ");
    Serial.print(i + 1);
    Serial.print(": ");

    Serial.println(WiFi.SSID(i));
}

WiFi.scanDelete();

// Attempt connection
Serial.println("Attempting WiFi connection...");

WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
);

    Serial.print("Connecting to WiFi");

    unsigned long startTime = millis();

    /*
     * Give Wi-Fi up to 15 seconds to connect.
     * We don't want the dashboard stuck forever
     * if Wi-Fi isn't available.
     */
    while(
        WiFi.status() != WL_CONNECTED &&
        millis() - startTime < 15000
    )
    {
        delay(500);
        Serial.print(".");
    }

    if(WiFi.status() == WL_CONNECTED)
    {
        Serial.println();
        Serial.println("WiFi connected.");

        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());

        /*
         * Configure the ESP32 system clock.
         *
         * configTzTime automatically handles:
         * - NTP synchronization
         * - Eastern Standard Time
         * - Eastern Daylight Time
         */
        configTzTime(
    TIME_ZONE,
    NTP_SERVER_1,
    NTP_SERVER_2
);

// Explicitly apply Eastern Time to the system clock
setenv("TZ", TIME_ZONE, 1);
tzset();

Serial.println("Waiting for NTP time...");

        struct tm timeInfo;

        if(getLocalTime(&timeInfo, 20000))
        {
            
            timeSynchronized.store(true);
            Serial.println("Time synchronized.");

            Serial.print("Current time: ");
            Serial.println(
                &timeInfo,
                "%A, %B %d %Y %I:%M:%S %p"
            );
        }
        else
        {
            Serial.println(
                "WARNING: Could not synchronize time."
            );
        }
    }
    else
{
    Serial.println();
    Serial.println("WARNING: WiFi connection failed.");

    Serial.print("WiFi status code: ");
    Serial.println(WiFi.status());

    Serial.print("ESP32 MAC address: ");
    Serial.println(WiFi.macAddress());

    Serial.print("Network SSID: ");
    Serial.println(WIFI_SSID);
}
}


void updateWiFi()
{
    static unsigned long lastUpdate = 0;

    if(millis() - lastUpdate < 1000)
    {
        return;
    }

    lastUpdate = millis();

    // Check synchronization progress
    if(syncInProgress)
    {
        if(timeSynchronized.load() &&
           millis() - syncStartTime >= 2000)
        {
            syncInProgress = false;

            Serial.println("Time synchronization successful.");
        }
        else if(!timeSynchronized.load() &&
                millis() - syncStartTime >= 20000)
        {
            syncInProgress = false;

            Serial.println("Time synchronization timed out.");
        }
    }

    // Update connection label
    if(ui_LabelConnection != nullptr)
    {
        lv_label_set_text(
            ui_LabelConnection,
            isWiFiConnected()
                ? "CONNECTED"
                : "DISCONNECTED"
        );
    }

    // Update time synchronization label
    if(ui_LabelTimeSyncStatus != nullptr)
    {
        if(syncInProgress)
        {
            lv_label_set_text(
                ui_LabelTimeSyncStatus,
                "TIME SYNC: SYNCING..."
            );
        }
        else
        {
            lv_label_set_text(
                ui_LabelTimeSyncStatus,
                isTimeSynchronized()
                    ? "TIME SYNC: ON"
                    : "TIME SYNC: OFF"
            );
        }
    }
}

bool isWiFiConnected()
{
    return WiFi.status() == WL_CONNECTED;
}


bool isTimeSynchronized()
{
    return timeSynchronized.load();
}


void reconnectWiFi()
{
    if(isWiFiConnected())
    {
        Serial.println("WiFi is already connected.");
        return;
    }

    Serial.println("Attempting WiFi reconnection...");

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}


void synchronizeTime()
{
    if(!isWiFiConnected())
    {
        Serial.println("Cannot synchronize: WiFi disconnected.");
        return;
    }

    if(syncInProgress)
    {
        return;
    }

    Serial.println("Requesting NTP synchronization...");

    timeSynchronized.store(false);
    syncInProgress = true;
    syncStartTime = millis();

    configTzTime(
        TIME_ZONE,
        NTP_SERVER_1,
        NTP_SERVER_2
    );

    sntp_set_time_sync_notification_cb(onTimeSynchronized);
}