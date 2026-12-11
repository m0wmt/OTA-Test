/*
##################################
ESP32 Information:
Internal Total Heap 387800, Internal Used Heap 40668, Internal Free Heap 347132
Sketch Size 313520, Free Sketch Space 1310720
SPIRam Total heap 2097152, SPIRam Free Heap 2095104
Chip Model ESP32-S3, ChipRevision 2, Cpu Freq 240, SDK Version v5.5.5
Flash Size 4194304, Flash Speed 80000000
##################################
*/

/*
Used this guide: https://randomnerdtutorials.com/esp32-ota-over-the-air-arduino/ for OTA.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
//#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ElegantOTA.h>

#include "esp_sntp.h"

#include "config.h"

static bool enableWiFi(void);
static void disableWiFi(void);
static void ntpTime(void);
static void update_local_time(void);


/* Constants, defines and typedefs */
typedef enum { // Keep track of current state of the device
    OT_ERROR,
    OT_INITIALISING,
    OT_READY
} ot_state_t;
ot_state_t state = OT_INITIALISING;

#define LED_PIN 48
#define LED_COUNT 1

#define _DEBUG_

// Variables
char time_buffer[10]; // holds current time

// NeoPixel Colours
uint32_t green;
uint32_t prussian_blue;

// Set up on-board LED
Adafruit_NeoPixel rgb(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

void setup() {
#if defined(_DEBUG_)  
    Serial.begin(115200);

    delay(3000);

    Serial.println(F("\n##################################"));
    Serial.println(F("ESP32 Information:"));
    Serial.printf("Internal Total Heap %d, Internal Used Heap %d, Internal Free Heap %d\n", ESP.getHeapSize(), ESP.getHeapSize()-ESP.getFreeHeap(), ESP.getFreeHeap());
    Serial.printf("Sketch Size %d, Free Sketch Space %d\n", ESP.getSketchSize(), ESP.getFreeSketchSpace());
    Serial.printf("SPIRam Total heap %d, SPIRam Free Heap %d\n", ESP.getPsramSize(), ESP.getFreePsram());
    Serial.printf("Chip Model %s, ChipRevision %d, Cpu Freq %d, SDK Version %s\n", ESP.getChipModel(), ESP.getChipRevision(), ESP.getCpuFreqMHz(), ESP.getSdkVersion());
    Serial.printf("Flash Size %d, Flash Speed %d\n", ESP.getFlashChipSize(), ESP.getFlashChipSpeed());
    Serial.println(F("##################################\n\n"));
#endif

    rgb.begin();
    rgb.setBrightness(75); // 0 to 255    

    // Set up colours
    green = rgb.Color(0, 150, 0);
    prussian_blue = rgb.Color(0, 49, 83);

    // Enable wifi so we can retrieve the real time and update our local time.
    if (enableWiFi() == true) {
        // ipAddress = WiFi.localIP().toString();
        // Serial.printf("IP Address: %s\n", ipAddress);
        #if defined(_DEBUG_) 
            Serial.printf("\nIP Address: ");
            Serial.println(WiFi.localIP());
        #endif

        //ntpTime();
        configTime(0, 3600, SNTP_TIME_SERVER);
        //printLocalTime();
        update_local_time();

        #if defined(_DEBUG_)
            Serial.print("Time setup complete - ");
            Serial.println(time_buffer);
        #endif

        delay(500);

        state = OT_READY;
    } else {
        state = OT_ERROR;
        #if defined(_DEBUG_)
            Serial.print("Unable to connect to WiFi: ");
            Serial.println(SSID);
        #endif
    }

    // Route for root / web page
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
      request->send(200, "text/plain", "This is an OTATest, please visit 'IP_ADDRESS/update' for updating.");
    });

    // Start ElegantOTA
    ElegantOTA.begin(&server);
    ElegantOTA.setAuth(USERNAME, PASSWORD);

    // Start server
    server.begin();    
}

void loop() {
//    rgb.setPixelColor(0, green); // Green on
    rgb.setPixelColor(0, prussian_blue); // Prussian Blue
    rgb.show();
    delay(500);

    rgb.setPixelColor(0, rgb.Color(0, 0, 0));   // Off
    rgb.show();
    delay(500);
}

/**
 * @brief Enable WiFi
 *
 * @return true if connected, else false
 */
static bool enableWiFi(void) {
    bool connected = true;

    WiFi.disconnect(false);
    WiFi.mode(WIFI_STA); // switch off AP
    WiFi.setAutoReconnect(true);

    WiFi.begin(SSID, WIFI_PASSWORD);
    uint8_t attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        attempts++;
        #if defined (_DEBUG_)
            Serial.print(".");
        #endif
    }

    if (WiFi.status() != WL_CONNECTED) {
        connected = false;
    }

    return connected;
}

/**
 * @brief Disable WiFi
 *
 */
static void disableWiFi(void) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    #if defined(_DEBUG_)
        Serial.println("WiFi mode set to WIFI_OFF");
    #endif
}

/**
 * @brief Connect to NTP time server for accurate time.
 *
 */
static void ntpTime(void) {
    // According to various forums configTime on the ESP32 does not honor the TZ env
    // configTime(0, 0, SNTP_TIME_SERVER);

    // Set timezone - London for us
    setenv("TZ", "GMT0BST,M3.5.0/1,M10.5.0", 1);
    tzset();

    // configTime on the ESP32 does not honor the TZ env, unlike the ESP8266

    esp_sntp_stop();
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);

    esp_sntp_setservername(0, SNTP_TIME_SERVER);

    esp_sntp_init();

    //update_local_time();

    #if defined(_DEBUG_)
        Serial.println("Time set...");
    #endif
}


static void update_local_time(void) {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        #if defined(_DEBUG_)
            Serial.println("Failed to obtain time");
        #endif
        return;
    }

    // Update buffer with current time
    strftime(time_buffer, sizeof(time_buffer), "%H:%M:%S", &timeinfo);
}