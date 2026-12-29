//********************************************************
// Drucksensor (Tauchsonde) am A/D-Wandler ADS1115
//   ADS1115 per I2C an D1/D2, Adresse 0x48, Signal an A0
//
// Die Sonde liegt am Boden der Zisterne und liefert eine Spannung,
// die mit der Wasserhöhe steigt. Umgerechnet wird sie mit drei Werten
// aus der Konfiguration: Spannung ohne Wasser, Spannung am Ende des
// Messbereichs und Messbereich in cm.
//
// ACHTUNG: Die Spannung an A0 darf nicht höher sein als die
// Versorgung des ADS1115.
//
// Idee und erste Umsetzung: addi-daddi (Pull Request #7 auf GitHub)
//********************************************************
#define ADS_ADRESSE   0x48
#define ADS_MESSUNGEN 8          // Einzelmessungen, daraus der Mittelwert

float druckMillivolt = NAN;      // zuletzt gemessene Spannung, NAN = keine Messung
float wasserhoehe = NAN;         // Wasser über der Sonde in cm

// Eine Messung an A0 gegen GND, Bereich +/- 6,144 V, 128 Messungen/s
bool adsLesen(int16_t& wert) {
  Wire.beginTransmission(ADS_ADRESSE);
  Wire.write(0x01);              // Konfiguration
  Wire.write(0xC1);              // Einzelmessung starten, A0, +/- 6,144 V
  Wire.write(0x83);              // 128 Messungen/s, Komparator aus
  if (Wire.endTransmission() != 0) return false;
  delay(10);                     // eine Messung dauert knapp 8 ms

  Wire.beginTransmission(ADS_ADRESSE);
  Wire.write(0x00);              // Messwert
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(ADS_ADRESSE, 2) != 2) return false;
  uint8_t hoch = Wire.read();
  uint8_t tief = Wire.read();
  wert = (int16_t)((hoch << 8) | tief);
  return true;
}

// Wasserhöhe über der Sonde in cm, -1 = keine gültige Messung
float messeWasserhoehe() {
  druckMillivolt = wasserhoehe = NAN;
  i2cSensorBus();
  long summe = 0;
  for (int i = 0; i < ADS_MESSUNGEN; i++) {
    int16_t wert;
    if (!adsLesen(wert)) {
      Serial.println("ADS1115 antwortet nicht");
      return -1;
    }
    summe += wert;
  }
  druckMillivolt = summe * 0.1875F / ADS_MESSUNGEN;    // 0,1875 mV je Schritt

  // Sonden mit Grundspannung (z.B. 4-20 mA): deutlich darunter = Kabel ab
  if (cfg.data_druck_mv_leer >= 200 && druckMillivolt < cfg.data_druck_mv_leer * 0.5F) {
    Serial.println("Drucksensor liefert zu wenig Spannung, Kabel pruefen");
    return -1;
  }

  float cm = (druckMillivolt - cfg.data_druck_mv_leer) * cfg.data_druck_cm
           / (cfg.data_druck_mv_voll - cfg.data_druck_mv_leer);
  wasserhoehe = max(cm, 0.0F);
  return wasserhoehe;
}

// Für die technischen Daten, hilft beim Einstellen
String druckSensorText() {
  if (isnan(druckMillivolt)) return "noch keine Messung";
  String s = String(druckMillivolt, 0) + " mV";
  if (!isnan(wasserhoehe)) s += " = " + String(wasserhoehe, 0) + " cm Wasser";
  return s;
}
