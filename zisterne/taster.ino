//********************************************************
// Taster an D8 (GPIO 15, gedrückt = HIGH)
//
// Der Druck wird per Interrupt gemerkt. Früher wurde der Taster nur
// einmal pro Durchlauf abgefragt: Während MQTT, API, Update-Suche oder
// eine Messung warteten, ging ein kurzer Druck verloren.
//
// Als Druck gilt nur ein Signal von mindestens 15 ms, das nach 30 ms
// Ruhe beginnt. Prellen und kurze Störungen zählen dadurch nicht.
//********************************************************
const unsigned long TASTER_MIN_MS  = 15;
const unsigned long TASTER_RUHE_MS = 30;

volatile bool tasterMerker = false;           // Druck erkannt, noch nicht abgeholt
volatile bool tasterLaeuft = false;           // Signal hat begonnen
volatile unsigned long tasterBeginn = 0;
volatile unsigned long tasterFlanke = 0;

void IRAM_ATTR tasterInterrupt() {
  unsigned long jetzt = millis();
  if (digitalRead(taster) == HIGH) {
    if (jetzt - tasterFlanke > TASTER_RUHE_MS) {
      tasterBeginn = jetzt;
      tasterLaeuft = true;
    }
  } else if (tasterLaeuft && jetzt - tasterBeginn >= TASTER_MIN_MS) {
    tasterMerker = true;                      // losgelassen, während das Programm beschäftigt war
    tasterLaeuft = false;
  }
  tasterFlanke = jetzt;
}

void tasterStart() {
  pinMode(taster, INPUT);
  tasterMerker = tasterLaeuft = false;
  attachInterrupt(digitalPinToInterrupt(taster), tasterInterrupt, CHANGE);
}

// true genau einmal pro Druck
bool tasterGedrueckt() {
  noInterrupts();
  unsigned long jetzt = millis();
  if (tasterLaeuft) {
    if (digitalRead(taster) == HIGH) {
      if (jetzt - tasterBeginn >= TASTER_MIN_MS) {   // noch gedrückt: sofort reagieren
        tasterMerker = true;
        tasterLaeuft = false;
      }
    } else if (jetzt - tasterFlanke > TASTER_RUHE_MS) {
      tasterLaeuft = false;                          // war nur eine Störung
    }
  }
  bool gedrueckt = tasterMerker;
  tasterMerker = false;
  interrupts();
  return gedrueckt;
}
