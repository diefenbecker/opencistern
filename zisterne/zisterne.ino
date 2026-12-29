#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <Ticker.h>
#include <EEPROM.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <LiquidCrystal_I2C.h>   //für LCD
#include <ss_oled.h>             //für OLED
#include <Wire.h>
#include <PubSubClient.h>
#include <WiFiUdp.h>
#include <SimpleTimer.h>
#include "myTypes.h"
#include "DHT.h"
#include <OneWire.h>
#include <DallasTemperature.h>    //für DS18B20
#include <Adafruit_BME280.h>      //für BME280
#include <Adafruit_BMP280.h>      //für BMP280
#include <VL53L0X.h>              //Pololu-Lib
#include "SparkFun_VL53L1X.h"
#include <time.h>
#include "web_style.h"


//********************************************************
// Die Sensoren
//********************************************************
//HC-SR04
#define TRIGGER   4 //D2
#define ECHO      5 //D1
#define MAX_DIST  300

//VL53L0X
VL53L0X l0x_sensor;

//VL53L1X
SFEVL53L1X l1x_sensor;


//********************************************************
// Variablen für Abstandsmessung
//********************************************************
int abstand;
float fuellstand;
float volumen;
int volumen_max;
int var_abstand_sensor_wasser_min = 0;
int var_abstand_sensor_wasser_max = 0;
int dauer;
int rest;
unsigned long currentMillisAbstand;
unsigned long startMillisAbstand;

//*********************
// Temperatursensor
//*********************
#define DHTPIN  14 //D5 (auch für den DS18B20)
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE); 
OneWire oneWire(DHTPIN);
DallasTemperature ds18b20(&oneWire);
Adafruit_BME280 bme;
Adafruit_BMP280 bmp;
float humidity = NAN;
float temperature = NAN;
float pressure = NAN;           //Luftdruck in hPa, nur BME280/BMP280
unsigned long startMillisTemp;


//********************************************************
// Konfiguration der Displays
// Deklaration der I2C Adresse, anz.Zeichen, anz.Zeilen
//********************************************************
SimpleTimer timer;
LiquidCrystal_I2C lcd(0x27, 16, 4);              // Konfiguration der LCD-Displays
static uint8_t ucBackBuffer[1025];               // Puffergroeße fuer OLED
SSOLED ssoled;                                   // benoetigt fuer OLED

//Taster fuer Display
//int sensor = 14; // D5 VCC Sensor
int taster = 15; // D8 für Taster
unsigned long previousMicros = 0;   // Zeitpunkt, ab dem das Display an ist
unsigned long displayMicros = 0;    // letzter Display-Refresh
int backlstatus = 0;

// I2C-Pins: Sensoren (VL53L0X/VL53L1X) an D1/D2, Displays an D6/D7
#define I2C_SENSOR_SDA   4   // D2
#define I2C_SENSOR_SCL   5   // D1
#define I2C_DISPLAY_SDA 12   // D6
#define I2C_DISPLAY_SCL 13   // D7

//********************************************************
// Relais an D4
//********************************************************
const int relaisPIN = 2;  //D4
unsigned long startMillisRelais;
unsigned long currentMillisRelais;

//********************************************************
// Relais an D3
//********************************************************
const int relais2PIN = 0;  //D3 (GPIO0) - noch nicht genutzt
unsigned long startMillisRelais2;
unsigned long currentMillisRelais2;

//********************************************************
// Debug-Ausgabe aktivieren (true/false)
//********************************************************
#define DEBUG true

//********************************************************
// Variablen für zeitgesteuerte Aufrufe der eigenen API
//********************************************************+
unsigned long startMillisEigen;
unsigned long currentMillisEigen;
int eigenapi_anz_aufrufe = 0;
int webapi_anz_aufrufe = 0;

//********************************************************
// OTA: Update-Suche auf dem Server
// Das Gerät schaut stündlich, ob es eine Datei mit höherer
// Version gibt, z.B. .../ota/zisterne/zisterne_1038.bin
//********************************************************
const char* OTA_ORDNER = "http://www.bubux.de/heimautomatisierung/ota/zisterne/";
const char* OTA_NAME   = "zisterne_";             // Dateiname = OTA_NAME + Version + ".bin"
const int   OTA_SPRUNG = 10;                      // so viele Versionen weiter wird gesucht
const unsigned long OTA_INTERVALL = 3600000UL;    // stündlich
const unsigned long OTA_ERSTER    = 60000UL;      // erste Suche 1 Minute nach dem Start
String otaStatus = "noch nicht gesucht";
unsigned long otaLetzteSuche = 0;
bool otaErsteSuche = true;

// Neustart nach kurzer Wartezeit (damit die Antwortseite noch rausgeht)
bool neustartAngefordert = false;
unsigned long neustartAb = 0;

//********************************************************
// MQTT
//********************************************************
unsigned long startMillisMQTT;
unsigned long currentMillisMQTT;
void callback(char* topic, byte* payload, unsigned int length) {
  // Eingehende Nachricht verarbeiten
}

//********************************************************
// WEBAPI-Variablen
//********************************************************
int webapi_zeit = 3600;
unsigned long startMillisWeb;
unsigned long currentMillisWeb;

//********************************************************
// Zeit per NTP (mit automatischer Sommer-/Winterzeit)
//********************************************************
#define MY_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"
const char* ntpServerStandard = "pool.ntp.org";

//********************************************************
// Display refresh
//********************************************************
unsigned long startMillisDisplay;
unsigned long currentMillisDisplay;

//********************************************************
// Grundsätzliche Einstellungen
//********************************************************
const int fw_version = 1037;          // bei jeder neuen Version erhöhen!
String anwendungsname = "OpenCistern";
String apSSID = "WLAN-OpenCistern";
const int cfgStart = 0;
const int setupTimeOutLimit = 300;        // Zeit die AP bestehen bleibt. War mal 600, jetzt nur noch 5 Minuten

ESP8266WebServer server(80);
WiFiClient wifiClient;
Ticker setupTimeOut_timer;                // Timer um AP zu resetten
configData_t cfg;

//Prüfung ob der EEPROM gelöscht werden soll...aktuell nicht genutzt
int eepromToClear = 0;

//********************************************************
// Globale Variablen
//********************************************************
int webtypeGlob;

uint8_t mac[6];
String stationList = "";
int setupTimeOut = 0;                     // Timeout für AP initialisieren

String macAdresse;
String ipAdresse;
String myHostname;

ADC_MODE(ADC_VCC);
uint32_t freeheap = system_get_free_heap_size();


//Fuer die taegliche Ausfuehrung
bool gesendet_mail = false;

//********************************************************
// SETUP
//********************************************************
void setup() {
  Wire.begin();
  
  Serial.begin(115200);
  delay(3000);
  Serial.println("Auf gehts...");

  //Lade Konfiguration aus EEPROM
  ladekonfig();

  if (strlen(cfg.data_sensorname) > 0) {
    Serial.print("Anwendungsname setzen: ");
    anwendungsname = cfg.data_sensorname;
    Serial.println(anwendungsname);
  }

  Serial.print("Sensor auswaehlen: ");
  //Serial.print(cfg.data_zisterne_sensor);
  Serial.print(" ");
  if (cfg.data_zisterne_sensor == 0) {
    Serial.println("Kein Sensor ausgewaehlt");
  }
  //Anschluss HC SR04
  if (cfg.data_zisterne_sensor == 1) {
    Serial.println("HC-SR04 ausgewaehlt");
    pinMode(TRIGGER, OUTPUT);
    pinMode(ECHO, INPUT);
    //pinMode(sensor, OUTPUT);    
  }
  //VL53L0X
  if (cfg.data_zisterne_sensor == 2) {
    Serial.println("VL53L0X ausgewaehlt");
    
    //Pololu
    l0x_sensor.init();
    l0x_sensor.setTimeout(500);

    if (cfg.data_distance_mode_vl53l0x == 1) {
      Serial.println("Long-Range gesetzt");
      // lower the return signal rate limit (default is 0.25 MCPS)
      l0x_sensor.setSignalRateLimit(0.1);
      // increase laser pulse periods (defaults are 14 and 10 PCLKs)
      l0x_sensor.setVcselPulsePeriod(VL53L0X::VcselPeriodPreRange, 18);
      l0x_sensor.setVcselPulsePeriod(VL53L0X::VcselPeriodFinalRange, 14);
    } else {
      Serial.println("Short-Range gesetzt (default)");
    }

    //High accuracy
    if (cfg.data_accuracy_mode_vl53l0x == 1) {      
      l0x_sensor.setMeasurementTimingBudget(200000);
      Serial.println("Timing gesetzt auf High-Accuracy");
    }
    //High speed
    if (cfg.data_accuracy_mode_vl53l0x == 2) {
      l0x_sensor.setMeasurementTimingBudget(20000);
      Serial.println("Timing gesetzt auf High-Speed");
    }
    //Default
    if (cfg.data_accuracy_mode_vl53l0x == 0) {            
      l0x_sensor.setMeasurementTimingBudget(33000);
      Serial.println("Timing gesetzt auf Default");
    }
    

  }
  //VL53L1X
  if (cfg.data_zisterne_sensor == 3) {
    Serial.println("VL53L1X ausgewaehlt");
    if (l1x_sensor.begin() == true)
    {
      Serial.println("Sensor gefunden");
    }

    if (cfg.data_distance_mode_vl53l1x == 0) {
      l1x_sensor.setDistanceModeShort();
      Serial.println("Distanzmodus: Short");
    }
    if (cfg.data_distance_mode_vl53l1x == 1) {
      l1x_sensor.setDistanceModeLong();
      Serial.println("Distanzmodus: Long");
    }
    
  }
  
  //Zeit merken um EigenAPI, WebAPI und OTA zeitgesteuert aufzurufen
  //auch Intervall zum Refresh von Display und NTP
  startMillisEigen = millis();
  startMillisWeb = millis();
  startMillisMQTT = millis();
  startMillisDisplay = millis();
  startMillisTemp = millis();
  startMillisAbstand = millis();

  //MAC auslesen und in Variablen schreiben
  WiFi.macAddress(mac);
  macAdresse = macToStr(mac);
  macAdresse.toUpperCase();
  myHostname = macToHostname(mac);

  //Starte WLAN-Verbindung
  starteWLAN();

  //NTP (aktualisiert sich danach selbstständig im Hintergrund)
  configTime(MY_TZ, (strlen(cfg.data_ntp_server) > 0) ? cfg.data_ntp_server : ntpServerStandard);
  if (DEBUG) Serial.println("NTP gestartet");

  //Starte Display (nur wenn aktiviert)
  if (cfg.data_display_enable == 1) {
    if ((cfg.data_display == 1) || (cfg.data_display == 2)){
      if (DEBUG) Serial.println("Initialisiere LCD Display");
      ladeLCDdisplay();
    }
    if (cfg.data_display == 3) {
      if (DEBUG) Serial.println("Initialisiere OLED Display");
      ladeOLEDdisplay();
    }
    i2cSensorBus();   // I2C wieder auf die Sensor-Pins
    tasterStart();    // Taster fürs Display, wird per Interrupt überwacht
  }

  //Ausgang D4
  pinMode(relaisPIN, OUTPUT);
  digitalWrite(relaisPIN,LOW);
  //Serial.println("LED Test..");
  //digitalWrite(relaisPIN,HIGH);

  //Ausgang D3
  //pinMode(relais2PIN, OUTPUT);
  //digitalWrite(relais2PIN,LOW);
  
}

//********************************************************
// LOOP
//********************************************************
void loop() {

  //**********************
  //Status für Sensorpower
  //**********************
  //if (cfg.data_senson == 1) {
  //  digitalWrite(sensor, HIGH);
  //}
  //else {
  //  digitalWrite (sensor, LOW);
  //}

  //********************
  //Sensordaten auslesen
  //********************
  //alle 60 Sekunden Abstand messen
  currentMillisAbstand = millis();    
  if (currentMillisAbstand - startMillisAbstand >= 60000) {    
    startMillisAbstand = currentMillisAbstand;
    looprechnen();
  }

  //Temperatursensor (temperatur.ino)
  temperaturLoop();

  //*****************************
  //Daten an eigene API übergeben
  //*****************************
  if (cfg.data_eigenapi_check == 1) {
    eigene_api();
  }

  //**************************
  //Daten an Web API übergeben
  //**************************
  if (cfg.data_webapi_check == 1) {
    web_api();
  }

  //**************************
  //Relais ggf. schalten
  //**************************
  if (cfg.data_relais_enable == 1) {
    relais();
  }

  //**************************
  //Relais2 ggf. schalten
  //**************************
  //if (cfg.data_relais2_enable == 1) {
  //  relais2();
  //}
 
  //**************************
  //Display setzen
  //**************************
  if ((cfg.data_display == 1) && (cfg.data_display_enable == 1)) {
    loop1602();
  }
  
  if ((cfg.data_display == 2) && (cfg.data_display_enable == 1)) {
    loop1604();
  }
  
  if ((cfg.data_display == 3) && (cfg.data_display_enable == 1)) {
    loopOLED();
  }
  
  //**************************
  //OTA-Update prüfen
  //**************************
  if (cfg.data_ota_check == 1) {
    otaLoop();
  }
  if (neustartAngefordert && (long)(millis() - neustartAb) >= 0) {
    Serial.println("Neustart ...");
    delay(100);
    system_restart();
  }

  //**************************
  //MQTT
  //**************************
  if (cfg.data_mqtt_check == 1) {
    mqtt_api();
  }

  if (eepromToClear == 1) {
    if (DEBUG) Serial.println("Flag zur Löschung des EEPROM gesetzt!");
    eraseConfig();
    delay(1000);
    eepromToClear = 0;
    system_restart();
  }

  //******************
  //WLAN-Status prüfen
  //******************
  if (WiFi.status() == WL_CONNECTED || webtypeGlob == 1) {
    server.handleClient();
    MDNS.update();
    delay(10);
  } else {
    if (DEBUG) Serial.println("WLAN nicht verbunden");
    delay(1000);
    starteWLAN();
  }

}
