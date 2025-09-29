//GSM_TDS_DELTA-T
#include <DHT.h>
#include <SoftwareSerial.h>

// Pin Definitions
#define TDS_SENSOR_PIN A1
#define GREEN_LED 6
#define RED_LED 7
#define DHTPIN 2
#define DHTTYPE DHT11

// GSM Module
SoftwareSerial gsmSerial(10, 11); // TX, RX
String authorizedNumber = "7020072107";

// DHT Sensor
DHT dht(DHTPIN, DHTTYPE);

// Timing Variables
unsigned long lastSentTime = 0;
bool dhtFailureSent = false;
bool tdsFailureSent = false;

void setup() {
    Serial.begin(9600);
    gsmSerial.begin(9600);
    dht.begin();

    // Pin Modes
    pinMode(GREEN_LED, OUTPUT);
    pinMode(RED_LED, OUTPUT);

    Serial.println("Initializing System...");

    // GSM Initialization
    gsmSerial.println("AT");
    delay(1000);
    gsmSerial.println("AT+CMGF=1");  // Set SMS to Text Mode
    delay(1000);
    gsmSerial.println("AT+CNMI=1,2,0,0,0"); // Enable SMS notification
}

void loop() {
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();
    int tdsValue = readTDS();

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print("°C, Humidity: ");
    Serial.print(humidity);
    Serial.println("%");

    Serial.print("TDS Value: ");
    Serial.println(tdsValue);

    // DHT11 Sensor Failure Detection
    if (isnan(humidity) || isnan(temperature) || humidity == 0 || temperature == 0) {
        Serial.println("DHT Sensor Failure Detected!");
        if (!dhtFailureSent) {
            sendFailureSMS("DHT Sensor Error! Check System.");
            dhtFailureSent = true;
        }
    } else {
        dhtFailureSent = false;
    }

    // TDS Sensor Failure Detection
    if (tdsValue == 0) {
        Serial.println("TDS Sensor Failure Detected!");
        if (!tdsFailureSent) {
            sendFailureSMS("TDS Sensor Error! Check System.");
            tdsFailureSent = true;
        }
    } else {
        tdsFailureSent = false;
    }

    // TDS LED Indicator Logic
    if (tdsValue >= 12 && tdsValue <= 60) {
        digitalWrite(GREEN_LED, HIGH);
        digitalWrite(RED_LED, LOW);
    } else {
        digitalWrite(GREEN_LED, LOW);
        digitalWrite(RED_LED, HIGH);
    }

    // Send SMS Every 50 Sec
    if (millis() - lastSentTime >= 50000) {
        sendSprayingConditions();
        lastSentTime = millis();
    }

    delay(5000);
}

// Function to Send Spraying Conditions SMS
void sendSprayingConditions() {
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();
    int tdsValue = readTDS();

    String condition = determineSprayingCondition(temperature, humidity);
    String waterQuality = (digitalRead(GREEN_LED) == HIGH) ? 
                          "Water is good for spraying" : 
                          "TDS is not OK for spraying, use RO water";

    sendSMS("AGROMINDS\nSpraying Condition: " + condition + 
            "\nTDS: " + waterQuality);
}

// Function to Send Failure SMS
void sendFailureSMS(String message) {
    Serial.println("Sending Failure Alert SMS... " + message);

    gsmSerial.println("AT");
    delay(1000);
    gsmSerial.println("AT+CMGF=1");
    delay(1000);

    gsmSerial.print("AT+CMGS=\"");
    gsmSerial.print(authorizedNumber);
    gsmSerial.println("\"");
    delay(1000);

    gsmSerial.println("AGROMINDS\n" + message);
    gsmSerial.write(26); // Send SMS (Ctrl+Z)
    delay(5000);

    Serial.println("Failure SMS Sent!");
}

// Function to Send General SMS
void sendSMS(String message) {
    Serial.println("Sending SMS...");

    gsmSerial.println("AT");
    delay(1000);
    gsmSerial.println("AT+CMGF=1");
    delay(1000);

    gsmSerial.print("AT+CMGS=\"");
    gsmSerial.print(authorizedNumber);
    gsmSerial.println("\"");
    delay(1000);

    gsmSerial.println(message);
    gsmSerial.write(26); // Ctrl+Z
    delay(5000);

    Serial.println("SMS Sent!");
}

// Determine Spraying Conditions
String determineSprayingCondition(float temperature, float humidity) {
    if ((temperature >= 10 && temperature <= 30 && humidity >= 30 && humidity <= 60) ||
        (temperature >= 15 && temperature <= 40 && humidity >= 60 && humidity <= 80)) {
        return "Ideal Conditions";
    }
    return "Not Ideal";
}

// Read TDS Sensor Value
int readTDS() {
    int total = 0;
    for (int i = 0; i < 5; i++) {
        total += analogRead(TDS_SENSOR_PIN);
        delay(10);
    }
    return total / 5;
}
