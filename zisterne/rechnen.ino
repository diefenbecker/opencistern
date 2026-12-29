//****************************************************
// Volumen eines liegenden Zylinders (Liter) bei einer
// bestimmten Wasserhöhe. Alle Maße in cm.
//****************************************************
float volumenLiegend(float wasserhoehe) {
  float radius = 0.5 * cfg.data_zisterne_durchmesser_liegend;
  float laenge = cfg.data_zisterne_laenge_liegend;
  if (radius <= 0 || laenge <= 0) return 0;
  // Wasserhöhe auf 0 .. Durchmesser begrenzen, sonst liefert acos/sqrt NaN
  wasserhoehe = constrain(wasserhoehe, 0.0f, 2 * radius);
  float flaeche = radius * radius * acos((radius - wasserhoehe) / radius)
                - (radius - wasserhoehe) * sqrt(2 * radius * wasserhoehe - wasserhoehe * wasserhoehe);
  return flaeche * laenge / 1000.0;
}

void looprechnen() {

  int neuerAbstand = -1;   // -1 = keine gültige Messung

  //****************************************************
  // Ultraschallensor auslesen
  //****************************************************
  if (cfg.data_zisterne_sensor == 1) {
    digitalWrite(TRIGGER, LOW);
    delay(5);
    digitalWrite(TRIGGER, HIGH);
    delay(10);
    digitalWrite(TRIGGER, LOW);
    dauer = pulseIn(ECHO, HIGH, 30000);   // max. 30 ms warten (~5 m)
    if (dauer > 0) {
      neuerAbstand = (dauer / 2) / 29.1;
    }
  }

  //****************************************************
  // TOF Sensor VL53L0X
  //****************************************************
  if (cfg.data_zisterne_sensor == 2) {
    if (cfg.data_display_enable == 1) i2cSensorBus();
    uint16_t mm = l0x_sensor.readRangeSingleMillimeters();
    if (!l0x_sensor.timeoutOccurred() && mm < 8000) {
      neuerAbstand = mm / 10;
    }
    delay(100);
  }

  //****************************************************
  // TOF Sensor VL53L1X
  //****************************************************
  if (cfg.data_zisterne_sensor == 3) {
    if (cfg.data_display_enable == 1) i2cSensorBus();
    l1x_sensor.startRanging();
    int distance = l1x_sensor.getDistance();
    l1x_sensor.clearInterrupt();
    l1x_sensor.stopRanging();
    if (distance > 0) {
      neuerAbstand = distance / 10;
    }
    delay(100);
  }

  //****************************************************
  // Drucksensor am ADS1115 (drucksensor.ino)
  // Umgerechnet in den Abstand von oben, damit alles Weitere gleich bleibt
  //****************************************************
  if (cfg.data_zisterne_sensor == 4) {
    float cm = messeWasserhoehe();
    if (cm >= 0) neuerAbstand = max(0, (int)lroundf(cfg.data_abst_sen_boden - cm));
  }

  //abstand = 80; //nur testweise wenn kein Sensor dran haengt

  // Fehlmessung: letzten gültigen Wert behalten
  if (neuerAbstand < 0) {
    if (DEBUG && cfg.data_zisterne_sensor != 0) Serial.println("Keine gueltige Messung, behalte letzten Wert");
    return;
  }
  abstand = neuerAbstand;
  if (DEBUG) {
    Serial.print("Abstand:");
    Serial.println(abstand);
  }

  //Fuellstand prozentual berechnen
  float spanne = cfg.data_abst_sen_max - cfg.data_abst_sen_boden;
  if (spanne != 0) {
    fuellstand = ((abstand - cfg.data_abst_sen_boden) / spanne) * 100;
  } else {
    fuellstand = 0;
  }

  //****************************************************
  //             Volumen berechnen
  //****************************************************

  // Volumen für Zylinder
  if (strcmp(cfg.data_zisterne_bauform,"1")==0) {
    volumen=((cfg.data_abst_sen_boden*0.01)-(abstand*0.01))*(0.5*cfg.data_zisterne_durchmesser*0.01)*(0.5*cfg.data_zisterne_durchmesser*0.01)*3.1415*1000;
  }
  // Volumen für liegenden Zylinder
  if (strcmp(cfg.data_zisterne_bauform,"5")==0) {
    volumen = volumenLiegend(cfg.data_abst_sen_boden - abstand);
  }
  // Volumen Quader berechnen
  if (strcmp(cfg.data_zisterne_bauform,"2")==0) {
    volumen=((cfg.data_abst_sen_boden*0.01)-(abstand*0.01))*cfg.data_zisterne_x*0.01*cfg.data_zisterne_y*0.01*1000;
  }
  // Volumen über Grundfläche berechnen
  if (strcmp(cfg.data_zisterne_bauform,"3")==0) {
    volumen=((cfg.data_abst_sen_boden*0.01)-(abstand*0.01))*cfg.data_zisterne_fl*0.01*1000;
  }
  // Volumen über maximalen Inhalt berechnen
  if (strcmp(cfg.data_zisterne_bauform,"4")==0) {
    volumen=cfg.data_zisterne_vl*(int)roundf(constrain(fuellstand, 0.0f, 100.0f))/100;
  }

  //****************************************************
  //             Volumen_max berechnen
  //****************************************************

  if (strcmp(cfg.data_zisterne_bauform,"1")==0) {
    volumen_max=((cfg.data_abst_sen_boden*0.01)-(cfg.data_abst_sen_max*0.01))*(0.5*cfg.data_zisterne_durchmesser*0.01)*(0.5*cfg.data_zisterne_durchmesser*0.01)*3.1415*1000;
  }
  if (strcmp(cfg.data_zisterne_bauform,"5")==0) {
    volumen_max = volumenLiegend(cfg.data_abst_sen_boden - cfg.data_abst_sen_max);
    //fuer den liegenden Zylinder muss der Füllstand anders berechnet werden
    //wert von oben wird ueberschrieben
    if (volumen_max > 0) fuellstand = volumen / volumen_max * 100;
  }
  if (strcmp(cfg.data_zisterne_bauform,"2")==0) {
    volumen_max=((cfg.data_abst_sen_boden*0.01)-(cfg.data_abst_sen_max*0.01))*cfg.data_zisterne_x*0.01*cfg.data_zisterne_y*0.01*1000;
  }
  if (strcmp(cfg.data_zisterne_bauform,"3")==0) {
    volumen_max=((cfg.data_abst_sen_boden*0.01)-(cfg.data_abst_sen_max*0.01))*cfg.data_zisterne_fl*0.01*1000;
  }
  if (strcmp(cfg.data_zisterne_bauform,"4")==0) {
    volumen_max=cfg.data_zisterne_vl;
  }

  // Werte auf sinnvolle Bereiche begrenzen
  fuellstand = constrain(fuellstand, 0.0f, 100.0f);
  if (volumen < 0) volumen = 0;
  if (volumen_max > 0 && volumen > volumen_max) volumen = volumen_max;
}
