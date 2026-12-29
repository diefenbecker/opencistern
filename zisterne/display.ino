//********************************************************
// I2C-Bus umschalten
// Die TOF-Sensoren hängen an D1/D2, die Displays an D6/D7.
//********************************************************
void i2cSensorBus() {
  // Der HC-SR04 nutzt D1/D2 direkt, ein I2C-Bus dort würde ihn stören
  if (cfg.data_zisterne_sensor == 1) return;
  Wire.begin(I2C_SENSOR_SDA, I2C_SENSOR_SCL);
}

void i2cDisplayBus() {
  Wire.begin(I2C_DISPLAY_SDA, I2C_DISPLAY_SCL);
  if (cfg.data_display == 3) Wire.setClock(400000L);  // OLED verträgt schnellen Takt
}

//********************************************************
// Infozeile für den Start: IP im WLAN oder Access Point
//********************************************************
String startInfoIP() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

//***********************
//LCD Setup
//***********************
void ladeLCDdisplay() {
  i2cDisplayBus();
  lcd.begin();
  lcd.backlight();
  lcd.clear();

  bool apModus = (WiFi.status() != WL_CONNECTED);

  if (cfg.data_display == 1) {
    // 1602: zwei Zeilen
    lcd.setCursor(0, 0);
    lcd.print(apModus ? apSSID.c_str() : cfg.SSID);
    lcd.setCursor(0, 1);
    lcd.print(startInfoIP());
  }
  if (cfg.data_display == 2) {
    // 1604 / 2004: vier Zeilen
    lcd.setCursor(0, 0);
    lcd.print(apModus ? "Access Point:" : "Ihre SSID:");
    lcd.setCursor(0, 1);
    lcd.print(apModus ? apSSID.c_str() : cfg.SSID);
    lcd.setCursor(0, 2);
    lcd.print("Ihre IP Adresse:");
    lcd.setCursor(0, 3);
    lcd.print(startInfoIP());
  }
  // Info 5 Sekunden zeigen, danach regelt loop1602/loop1604 die Anzeige
  delay(5000);
  backlstatus = 1;
  previousMicros = millis();
  displayMicros = 0;
}

//***********************
//OLED Setup
//***********************
void ladeOLEDdisplay() {
  int rc;
  rc = oledInit(&ssoled, OLED_128x64, -1, 0, 0, 0, I2C_DISPLAY_SDA, I2C_DISPLAY_SCL, -1, 400000L); // OLED settings
  if (rc != OLED_NOT_FOUND)
  {
    char *msgs[] =
    {
      (char *)"SSD1306 an 0x3C",
      (char *)"SSD1306 an 0x3D",
      (char *)"SH1106 an 0x3C",
      (char *)"SH1106 an 0x3D"
    };
    if (DEBUG) Serial.println(msgs[rc]);
    oledFill(&ssoled, 0, 1);
    oledWriteString(&ssoled, 0, 0, 0, (char *)"OLED gefunden:", FONT_NORMAL, 0, 1);
    oledWriteString(&ssoled, 0, 10, 2, msgs[rc], FONT_NORMAL, 0, 1);
    delay(2000);
  }
  oledSetBackBuffer(&ssoled, ucBackBuffer);                         // OLED Puffer wird gesetzt

  bool apModus = (WiFi.status() != WL_CONNECTED);
  char ipbuffer[20];
  startInfoIP().toCharArray(ipbuffer, sizeof(ipbuffer));
  char ssidbuffer[32];
  if (apModus) apSSID.toCharArray(ssidbuffer, sizeof(ssidbuffer));
  else strlcpy(ssidbuffer, cfg.SSID, sizeof(ssidbuffer));

  oledFill(&ssoled, 0, 1);
  oledWriteString(&ssoled, 0, 0, 0, (char *)"Systemstart:", FONT_NORMAL, 0, 1);
  oledWriteString(&ssoled, 0, 0, 2, apModus ? (char *)"Access Point:" : (char *)"Ihre SSID:", FONT_NORMAL, 0, 1);
  oledWriteString(&ssoled, 0, 0, 3, ssidbuffer, FONT_NORMAL, 0, 1);
  oledWriteString(&ssoled, 0, 0, 5, (char *)"Ihre IP-Adresse:", FONT_NORMAL, 0, 1);
  oledWriteString(&ssoled, 0, 0, 6, ipbuffer, FONT_NORMAL, 0, 1);
  delay(5000);
  oledFill(&ssoled, 0, 1);
  backlstatus = 0;
}

//********************************************************
// Ab hier die LOOP-Funktionen (blockieren nicht mehr)
//********************************************************

//***********************
// LCD mit Tastersteuerung (1602 und 1604)
// Taster schaltet die Beleuchtung an/aus, nach
// 'dauerAn' ms geht sie automatisch aus.
//***********************
void loopLCD(bool vierZeilen, unsigned long dauerAn) {
  if (millis() - displayMicros >= 5000 || displayMicros == 0) {
    displayMicros = millis();
    i2cDisplayBus();
    lcd.clear();
    if (vierZeilen) {
      lcd.setCursor(0, 0);
      lcd.print("F\365llstand:"); // Ueberschrift mit ü aus dem LCD-Zeichensatz
      lcd.setCursor(0, 1);
      lcd.print(volumen);
      lcd.print(" Liter,");
      lcd.setCursor(0, 3);
      lcd.print(fuellstand);
      lcd.print(" % voll");
    } else {
      lcd.setCursor(0, 0);
      lcd.print(volumen);
      lcd.print(" Liter,");
      lcd.setCursor(0, 1);
      lcd.print(fuellstand);
      lcd.print(" % voll");
    }
  }

  if (tasterGedrueckt()) {
    i2cDisplayBus();
    if (backlstatus == 0) {
      lcd.backlight();
      backlstatus = 1;
      previousMicros = millis();
    } else {
      lcd.noBacklight();
      backlstatus = 0;
    }
  }

  if (backlstatus == 1 && millis() - previousMicros >= dauerAn) {
    i2cDisplayBus();
    lcd.noBacklight();
    backlstatus = 0;
  }
}

void loop1602() { loopLCD(false, 90000); }
void loop1604() { loopLCD(true, 180000); }

//***********************
// OLED Display
// Taster schaltet an, nach 3 Minuten oder erneutem Druck aus
//***********************
void loopOLED() {
  bool gedrueckt = tasterGedrueckt();

  if (gedrueckt && backlstatus == 0) {
    backlstatus = 1;
    previousMicros = millis();
    displayMicros = 0;          // sofort zeichnen
    gedrueckt = false;
  }

  if (backlstatus == 1) {
    if (millis() - displayMicros >= 5000 || displayMicros == 0) {
      displayMicros = millis();
      i2cDisplayBus();
      oledFill(&ssoled, 0, 1);
      char Volumen[16];
      snprintf(Volumen, sizeof(Volumen), "%.2f l", volumen);
      char Fuellstand[16];
      snprintf(Fuellstand, sizeof(Fuellstand), "%.2f%%", fuellstand);
      oledWriteString(&ssoled, 0, 0, 0, (char *)"Fuellstand:", FONT_NORMAL, 0, 1);
      oledWriteString(&ssoled, 0, 60, 3, Volumen, FONT_SMALL, 0, 1);
      oledWriteString(&ssoled, 0, 60, 5, Fuellstand, FONT_SMALL, 0, 1);
      //*********************Grafik **********************
      rest = map((long)fuellstand, 0, 100, 62, 13);          // Hoehe des Balkens ermitteln
      oledRectangle(&ssoled, (1), (13), (45), (62), 1, 0);   // aeussere Linie zeichnen
      oledRectangle(&ssoled, (1), (rest), (45), (62), 1, 1); // Fuellbalken
      oledDumpBuffer(&ssoled, NULL);
    }

    if (gedrueckt || millis() - previousMicros >= 180000) {
      i2cDisplayBus();
      oledFill(&ssoled, 0, 1);
      backlstatus = 0;
    }
  }
}
