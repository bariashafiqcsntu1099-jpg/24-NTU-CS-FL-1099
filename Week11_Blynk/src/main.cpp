#define BLYNK_TEMPLATE_ID "TMPL6oBPknmGo"
#define BLYNK_TEMPLATE_NAME "WeekEleven"
#define BLYNK_AUTH_TOKEN "OJJ8fheAhVP4JBHFMs2DWXy1jLdZVJ-A"

#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- WiFi (apna 2.4 GHz network likhein) ----------------
const char *ssid = "eduroam";
const char *pass = "xRsQZ4pS";

// ---------------- DHT sensor ----------------
// Asli sensor DHT22 hai to DHT22, DHT11 (neela/chhota) hai to DHT11 likhein
#define DHT_PIN 19
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

// ---------------- OLED ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_SDA 21
#define OLED_SCL 22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

BlynkTimer timer;

unsigned long lastWiFiRetry = 0;
unsigned long lastBlynkRetry = 0;


// OLED par do line ka message
void showMessage(const char *line1, const char *line2 = "", const char *line3 = "")
{
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 10);
    display.println(line1);
    display.println(line2);
    display.println(line3);
    display.display();
}


// WiFi connect karne ki koshish (timeout ke saath)
bool connectWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
    delay(200);

    // Aas paas ke networks scan karo, dekho hamara SSID nazar aa raha hai ya nahi
    Serial.println("Scanning WiFi networks...");
    int n = WiFi.scanNetworks();
    bool found = false;
    for (int i = 0; i < n; i++)
    {
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.print(WiFi.SSID(i));
        Serial.print("  (signal ");
        Serial.print(WiFi.RSSI(i));
        Serial.println(" dBm)");
        if (WiFi.SSID(i) == ssid)
        {
            found = true;
        }
    }

    if (found)
    {
        Serial.println(">> Aapka network MIL GAYA");
    }
    else
    {
        Serial.println(">> Aapka network NAZAR NAHI AA RAHA (5GHz ya door ya naam galat)");
        showMessage("Network not found", ssid, "Use 2.4GHz hotspot");
        delay(2000);
    }

    WiFi.begin(ssid, pass);
    Serial.print("WiFi connecting");

    int tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 40) // 40 x 0.5s = 20 second
    {
        delay(500);
        Serial.print(".");
        tries++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\nWiFi connected!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.print("\nWiFi FAILED, status code: ");
    Serial.println(WiFi.status());
    // 1 = network nahi mila, 4 = password galat, 6 = disconnected
    return false;
}


// Sensor read karke OLED, Serial aur Blynk update karta hai
void sendSensorData()
{
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity))
    {
        Serial.println("Sensor reading failed! (wiring ya DHT_TYPE check karein)");
        showMessage("Sensor error", "Check wiring", "Check DHT_TYPE");
        return;
    }

    Serial.println("----------------------");
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    // OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("ESP32 IoT Monitor");
    display.drawLine(0, 11, 128, 11, SSD1306_WHITE);

    display.setCursor(0, 18);
    display.print("Temp: ");
    display.print(temperature, 1);
    display.println(" C");

    display.setCursor(0, 32);
    display.print("Humidity: ");
    display.print(humidity, 1);
    display.println(" %");

    display.setCursor(0, 50);
    if (WiFi.status() != WL_CONNECTED)
    {
        display.print("WiFi: OFFLINE");
    }
    else if (Blynk.connected())
    {
        display.print("WiFi OK | Blynk OK");
    }
    else
    {
        display.print("WiFi OK | Blynk NO");
    }

    display.display();

    // Blynk ko sirf tab bhejo jab connected ho
    if (Blynk.connected())
    {
        Blynk.virtualWrite(V0, temperature);
        Blynk.virtualWrite(V1, humidity);
        Serial.println("Data sent to Blynk Cloud");
    }
}


void setup()
{
    Serial.begin(115200);
    delay(500);

    dht.begin();

    Wire.begin(OLED_SDA, OLED_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println("OLED initialization failed!");
        while (true);
    }

    showMessage("Connecting to WiFi...", ssid);

    if (connectWiFi())
    {
        showMessage("WiFi OK", "Connecting Blynk...");

        Blynk.config(BLYNK_AUTH_TOKEN);
        if (Blynk.connect(10000))
        {
            Serial.println("Connected to Blynk Cloud!");
            showMessage("Blynk Connected!");
        }
        else
        {
            Serial.println("Blynk connect FAILED (token/template check karein)");
            showMessage("Blynk FAILED", "Check token");
        }
    }
    else
    {
        showMessage("WiFi FAILED", "Working offline", "Will retry...");
    }

    delay(1500);

    // Har 2 second baad sensor read karo (WiFi ho ya na ho)
    timer.setInterval(2000L, sendSensorData);
}


void loop()
{
    timer.run();

    if (WiFi.status() == WL_CONNECTED)
    {
        // Blynk.run() sirf tab jab WiFi ho, warna ruk jata hai
        if (!Blynk.connected() && millis() - lastBlynkRetry > 10000)
        {
            lastBlynkRetry = millis();
            Blynk.config(BLYNK_AUTH_TOKEN);
            Blynk.connect(3000);
        }
        Blynk.run();
    }
    else if (millis() - lastWiFiRetry > 20000)
    {
        // WiFi nahi hai to har 20 second baad dobara koshish
        lastWiFiRetry = millis();
        Serial.println("Retrying WiFi...");
        WiFi.disconnect();
        WiFi.begin(ssid, pass);
    }
}