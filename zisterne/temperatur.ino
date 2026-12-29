//********************************************************
// Temperatursensoren
//   1 = DHT22    an D5 (GPIO 14)
//   2 = BME280   per I2C, an D1/D2 oder D6/D7 (wird gesucht)
//   3 = DS18B20  an D5 (GPIO 14)
//   4 = BMP280   wie BME280, aber ohne Luftfeuchte
// Gemessen wird alle 60 Sekunden. Ohne gültige Messung sind
// temperature, humidity und pressure NAN.
//********************************************************
#define BME_BUS_KEINER 0
#define BME_BUS_SENSOR 1   // D1/D2, zusammen mit VL53L0X/VL53L1X
#define BME_BUS_DISPLAY 2  // D6/D7, zusammen mit dem Display

const unsigned long TEMP_INTERVALL = 60000UL;
const unsigned long DS_WANDELZEIT  = 800UL;   // DS18B20 braucht bei 12 Bit bis 750 ms

int  tempEingerichtet = 0;          // eingerichteter Sensortyp, 0 = noch keiner
int  bmeBus = BME_BUS_KEINER;
bool dsMisst = false;               // DS18B20 rechnet gerade
unsigned long dsStart = 0;

// Diese Sensoren liefern auch Feuchte bzw. Druck
bool tempHatFeuchte() { return cfg.data_temperatur == 1 || cfg.data_temperatur == 2; }
bool tempHatDruck()   { return cfg.data_temperatur == 2 || cfg.data_temperatur == 4; }

// Gemessenen Luftdruck (hPa) auf Meereshöhe umrechnen, wie im Wetterbericht.
// Ohne eingestellte Höhe bleibt der gemessene Wert.
float druckMeereshoehe(float hPa) {
  return cfg.data_hoehe_nn > 0 ? hPa / powf(1 - cfg.data_hoehe_nn / 44330.0F, 5.255F) : hPa;
}

String temperaturSensorName() {
  if (cfg.data_temperatur_enable != 1) return "keiner";
  if (cfg.data_temperatur == 1) return "DHT22 an D5";
  if (cfg.data_temperatur == 2 || cfg.data_temperatur == 4) {
    String s = (cfg.data_temperatur == 2) ? "BME280" : "BMP280";
    if (bmeBus == BME_BUS_SENSOR)  return s + " an D1/D2";
    if (bmeBus == BME_BUS_DISPLAY) return s + " an D6/D7";
    return s + " nicht gefunden";
  }
  if (cfg.data_temperatur == 3) return isnan(temperature) ? "DS18B20 an D5, keine Messung" : "DS18B20 an D5";
  return "nicht ausgew&auml;hlt";
}

void bmeWaehleBus(int bus) {
  if (bus == BME_BUS_DISPLAY) i2cDisplayBus();
  else i2cSensorBus();
}

// Auf dem gerade gewählten Bus nach dem eingestellten Sensor suchen.
// Einzelmessung einmal pro Minute, so erwärmt sich der Sensor nicht selbst.
bool bmeStarten() {
  if (cfg.data_temperatur == 4) {
    if (!bmp.begin(0x76) && !bmp.begin(0x77)) return false;
    bmp.setSampling(Adafruit_BMP280::MODE_FORCED, Adafruit_BMP280::SAMPLING_X1,
                    Adafruit_BMP280::SAMPLING_X1, Adafruit_BMP280::FILTER_OFF);
    return true;
  }
  if (!bme.begin(0x76, &Wire) && !bme.begin(0x77, &Wire)) return false;
  bme.setSampling(Adafruit_BME280::MODE_FORCED, Adafruit_BME280::SAMPLING_X1,
                  Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::SAMPLING_X1,
                  Adafruit_BME280::FILTER_OFF);
  return true;
}

// BME280/BMP280 auf beiden Bussen und Adressen suchen. Mit dem HC-SR04 sind
// D1/D2 belegt, dann kommt nur D6/D7 in Frage.
void bmeSuchen() {
  bmeBus = BME_BUS_KEINER;
  for (int bus = BME_BUS_SENSOR; bus <= BME_BUS_DISPLAY && bmeBus == BME_BUS_KEINER; bus++) {
    if (bus == BME_BUS_SENSOR && cfg.data_zisterne_sensor == 1) continue;
    bmeWaehleBus(bus);
    if (bmeStarten()) bmeBus = bus;
  }
  i2cSensorBus();
  Serial.println(temperaturSensorName());
}

void temperaturEinrichten() {
  tempEingerichtet = cfg.data_temperatur;
  temperature = humidity = pressure = NAN;
  dsMisst = false;
  if (cfg.data_temperatur == 1) dht.begin();
  if (cfg.data_temperatur == 2 || cfg.data_temperatur == 4) bmeSuchen();
  if (cfg.data_temperatur == 3) {
    ds18b20.begin();
    ds18b20.setWaitForConversion(false);     // nicht 750 ms auf die Messung warten
  }
}

void temperaturMessen() {
  if (cfg.data_temperatur == 1) {
    humidity = dht.readHumidity();
    temperature = dht.readTemperature();
  }

  if (cfg.data_temperatur == 2 || cfg.data_temperatur == 4) {
    if (bmeBus == BME_BUS_KEINER) bmeSuchen();     // vielleicht inzwischen angeschlossen
    if (bmeBus != BME_BUS_KEINER) {
      bmeWaehleBus(bmeBus);
      temperature = humidity = pressure = NAN;
      if (cfg.data_temperatur == 2 && bme.takeForcedMeasurement()) {
        temperature = bme.readTemperature();
        humidity = bme.readHumidity();
        pressure = druckMeereshoehe(bme.readPressure() / 100.0F);
      }
      if (cfg.data_temperatur == 4 && bmp.takeForcedMeasurement()) {
        temperature = bmp.readTemperature();
        pressure = druckMeereshoehe(bmp.readPressure() / 100.0F);
      }
      i2cSensorBus();
      if (isnan(temperature)) bmeBus = BME_BUS_KEINER;   // beim nächsten Mal neu suchen
    }
  }

  if (cfg.data_temperatur == 3) {
    if (ds18b20.getDeviceCount() == 0) {
      ds18b20.begin();
      ds18b20.setWaitForConversion(false);
    }
    if (ds18b20.getDeviceCount() > 0) {
      ds18b20.requestTemperatures();         // startet nur, gelesen wird in temperaturLoop()
      dsStart = millis();
      dsMisst = true;
    } else {
      temperature = NAN;
    }
  }
}

void temperaturLoop() {
  if (cfg.data_temperatur_enable != 1) return;

  // beim Start und nach einer Änderung in der Konfiguration sofort messen
  if (tempEingerichtet != cfg.data_temperatur) {
    temperaturEinrichten();
    startMillisTemp = millis();
    temperaturMessen();
  }

  if (dsMisst && millis() - dsStart >= DS_WANDELZEIT) {
    dsMisst = false;
    float t = ds18b20.getTempCByIndex(0);
    // -127 = keine Antwort, 85.0 = Startwert des Sensors ohne Messung
    temperature = (t <= -100 || t == 85.0f) ? NAN : t;
    if (t <= -100) ds18b20.begin();          // Bus neu durchsuchen
  }

  if (millis() - startMillisTemp >= TEMP_INTERVALL) {
    startMillisTemp = millis();
    temperaturMessen();
  }
}
