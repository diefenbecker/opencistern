//********************************************************
// Weboberfläche
// Alle Seiten nutzen das Stylesheet aus web_style.h
//********************************************************

//********************************************************
// Kennung des Stylesheets aus Datum und Uhrzeit des Kompilierens.
// Neue Firmware = neue Kennung -> Browser lädt das Stylesheet neu.
String cssVersion() {
  static String v;
  if (v.length() == 0) {
    String roh = String(__DATE__) + String(__TIME__);
    for (unsigned int i = 0; i < roh.length(); i++) {
      if (isalnum(roh[i])) v += roh[i];
    }
  }
  return v;
}

//********************************************************
// Seitenkopf. aktiv: 0=Übersicht, 1=Konfiguration, -1=ohne Menü (AP-Modus)
String seitenKopf(const String& titel, int aktiv, bool autoRefresh) {
  String s;
  s.reserve(1200);
  s  = F("<!DOCTYPE html><html lang='de'><head><meta charset='utf-8'>"
         "<meta name='viewport' content='width=device-width, initial-scale=1.0'>");
  if (autoRefresh) s += F("<meta http-equiv='refresh' content='60'>");
  s += F("<title>");
  s += htmlEscape(anwendungsname);
  s += F("</title><link rel='stylesheet' href='/style.css?v=");
  s += cssVersion();
  s += F("'></head><body>"
         "<header class='top'><div class='logo'></div><h1>");
  s += htmlEscape(anwendungsname);
  s += F("</h1><span class='ver'>v");
  s += fw_version;
  s += F("</span>");
  if (aktiv >= 0) {
    s += F("<nav><a href='/'");
    if (aktiv == 0) s += F(" class='akt'");
    s += F(">&Uuml;bersicht</a><a href='/cfg'");
    if (aktiv == 1) s += F(" class='akt'");
    s += F(">Konfiguration</a>");
    if (cfg.data_webapi_check == 1) {
      s += F("<a href='http://www.bubux.de/heimautomatisierung/zisternen_auswertung.php?mac=");
      s += macAdresse;
      s += F("' target='_blank'>Auswertung &#8599;</a>");
    }
    s += F("</nav>");
  }
  s += F("</header><main><h2>");
  s += titel;
  s += F("</h2>");
  return s;
}

// SEITEN_ENDE steht in web_style.h

//********************************************************
// Meldung nach Update o.ä.
void sendeMeldung(const String& titel, const String& text, bool neustart) {
  String s = seitenKopf(titel, neustart ? -1 : 1, false);
  s += F("<div class='card'><p style='margin-top:0'>");
  s += text;
  s += F("</p>");
  if (neustart) {
    s += F("<p class='info'>Der Sensor startet neu. Die Seite l&auml;dt in ca. 20 Sekunden automatisch neu.</p>"
           "<script>setTimeout(function(){location.href='/'},20000)</script>");
  } else {
    s += F("<div class='reihe'><a class='btn prim' href='/'>Zur &Uuml;bersicht</a>"
           "<a class='btn' href='/cfg'>Zur Konfiguration</a></div>");
  }
  s += F("</div>");
  s += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", s);
}

//********************************************************
void webHandleCss() {
  server.sendHeader("Cache-Control", "max-age=86400");   // dank ?v=... trotzdem immer aktuell
  server.send_P(200, "text/css", STYLE_CSS);
}

//********************************************************
// Hilfsfunktionen für die Ausgabe
//********************************************************
String kachel(const String& titel, const String& wert, const String& einheit) {
  return "<div class='tile'><small>" + titel + "</small><b>" + wert + " <span>" + einheit + "</span></b></div>";
}

String statusText(int an) {
  return an == 1 ? F("<span class='ok'>aktiviert</span>") : F("<span class='aus'>nicht aktiviert</span>");
}

// Füllstand mit der eingestellten Anzahl Nachkommastellen
String fuellstandText() {
  if (cfg.data_dezstellen_anzeige == 1) return String(fuellstand, 1);
  if (cfg.data_dezstellen_anzeige == 2) return String(fuellstand, 2);
  return String((int)roundf(fuellstand));
}

// Zahl auf einen Bereich begrenzen (für Formularwerte)
long begrenze(long wert, long minimum, long maximum) {
  if (wert < minimum) return minimum;
  if (wert > maximum) return maximum;
  return wert;
}

String sensorName() {
  if (cfg.data_zisterne_sensor == 1) return F("HC-SR04");
  if (cfg.data_zisterne_sensor == 2) return F("VL53L0X");
  if (cfg.data_zisterne_sensor == 3) return F("VL53L1X");
  if (cfg.data_zisterne_sensor == 4) return F("Drucksensor (ADS1115)");
  return F("keiner");
}

//********************************************************
void webHandleRoot() {
  String inhalt = seitenKopf("&Uuml;bersicht", 0, true);
  inhalt.reserve(6000);

  int prozent = (int)roundf(fuellstand);
  const char* farbe = "#2e86c1";
  if (prozent > 60) farbe = "#34b36b";
  else if (prozent > 40) farbe = "#f0a020";
  else farbe = "#e5484d";

  //*******************************
  // Füllstand mit Zisternen-Grafik
  //*******************************
  inhalt += F("<div class='card'><div class='fuell'><div class='tank' style='--fc:");
  inhalt += farbe;
  inhalt += F("'><div class='wasser' style='height:");
  inhalt += prozent;
  inhalt += F("%'></div><div class='skala'></div></div><div class='fuell-text'><h3>F&uuml;llstand</h3><div class='gross'>");
  inhalt += fuellstandText();
  inhalt += F("<small> %</small></div>");
  if (cfg.data_anzeige_liter_check == 1) {
    inhalt += F("<p><b>");
    inhalt += (int)volumen;
    inhalt += F(" Liter</b> von max. ");
    inhalt += (int)volumen_max;
    inhalt += F(" Liter</p>");
  }
  if (cfg.data_zisterne_sensor == 4) {
    inhalt += F("<p>Wasserh&ouml;he &uuml;ber der Sonde: <b>");
    inhalt += isnan(wasserhoehe) ? String("--") : String(wasserhoehe, 0);
  } else {
    inhalt += F("<p>Abstand Sensor &ndash; Wasser: <b>");
    inhalt += abstand;
  }
  inhalt += F(" cm</b></p></div></div></div>");

  //*******************************
  // Weitere Messwerte
  //*******************************
  inhalt += F("<div class='card'><h3>Messwerte</h3><div class='grid'>");
  inhalt += kachel("F&uuml;llstand", fuellstandText(), "%");
  if (cfg.data_anzeige_liter_check == 1) {
    inhalt += kachel("Volumen", String((int)volumen), "Liter");
  }
  inhalt += kachel("Abstand Wasser", String(abstand), "cm");
  if (cfg.data_temperatur_enable == 1) {
    inhalt += kachel("Temperatur", isnan(temperature) ? String("--") : String(temperature, 1), "&deg;C");
    if (tempHatFeuchte()) inhalt += kachel("Luftfeuchte", isnan(humidity) ? String("--") : String((int)roundf(humidity)), "%");
    if (tempHatDruck()) inhalt += kachel("Luftdruck", isnan(pressure) ? String("--") : String((int)roundf(pressure)), "hPa");
  }
  if (cfg.data_relais_enable == 1) {
    bool an = digitalRead(relaisPIN) == HIGH;
    inhalt += F("<div class='tile'><small>Ausgang D4</small><b>");
    inhalt += an ? F("<span class='ok' style='font-size:21px'>An</span>") : F("<span class='aus' style='font-size:21px'>Aus</span>");
    inhalt += F("</b><div style='margin-top:6px'><button class='btn klein' onclick=\"fetch('/relais?status=");
    inhalt += an ? "0" : "1";
    inhalt += F("').then(()=>location.reload())\">");
    inhalt += an ? F("Ausschalten") : F("Einschalten");
    inhalt += F("</button></div></div>");
  }
  if (cfg.data_webapi_check == 1) {
    inhalt += F("<a class='tile' target='_blank' href='http://www.bubux.de/heimautomatisierung/zisternen_auswertung.php?mac=");
    inhalt += macAdresse;
    inhalt += F("'><small>Verlauf 30 Tage</small><b>Auswertung <span>&#8599;</span></b></a>");
  }
  inhalt += F("</div></div>");

  //*******************************
  // Technische Daten
  //*******************************
  float vcc = ESP.getVcc() / 1000.0;
  inhalt += F("<details class='card'><summary>Technische Daten</summary><table class='tech'>");
  inhalt += F("<tr><td>Systemzeit</td><td>");             inhalt += zeitText();
  inhalt += F("</td></tr><tr><td>IP-Adresse</td><td>");   inhalt += ipAdresse;
  inhalt += F("</td></tr><tr><td>Hostname</td><td>");     inhalt += myHostname;
  inhalt += F("</td></tr><tr><td>MAC-Adresse</td><td>");  inhalt += macAdresse;
  inhalt += F("</td></tr><tr><td>Sensor</td><td>");       inhalt += sensorName();
  if (cfg.data_zisterne_sensor == 4) {
    inhalt += F("</td></tr><tr><td>Drucksensor</td><td>"); inhalt += druckSensorText();
  }
  inhalt += F("</td></tr><tr><td>Spannung am ESP</td><td>"); inhalt += String(vcc, 2);
  inhalt += F(" V</td></tr><tr><td>WLAN-Signal</td><td>"); inhalt += WiFi.RSSI();
  inhalt += F(" dBm</td></tr><tr><td>Freier Heap</td><td>"); inhalt += ESP.getFreeHeap();
  inhalt += F(" Bytes</td></tr><tr><td>Heap-Fragmentierung (&lt;50% OK)</td><td>"); inhalt += ESP.getHeapFragmentation();
  inhalt += F("%</td></tr><tr><td>Aufrufe eigene API seit Start</td><td>"); inhalt += eigenapi_anz_aufrufe;
  inhalt += F("</td></tr><tr><td>Aufrufe Web-API seit Start</td><td>"); inhalt += webapi_anz_aufrufe;
  inhalt += F("</td></tr><tr><td>Web-API</td><td>");            inhalt += statusText(cfg.data_webapi_check);
  inhalt += F("</td></tr><tr><td>Temperatursensor</td><td>");   inhalt += temperaturSensorName();
  inhalt += F("</td></tr><tr><td>MQTT</td><td>");               inhalt += statusText(cfg.data_mqtt_check);
  inhalt += F("</td></tr><tr><td>Home Assistant</td><td>");     inhalt += statusText(cfg.data_mqtt_check == 1 && haAn());
  inhalt += F("</td></tr><tr><td>Update-Suche</td><td>");
  inhalt += (cfg.data_ota_check == 1) ? otaStatus : String(F("<span class='aus'>nicht aktiviert</span>"));
  inhalt += F("</td></tr><tr><td>Externes Display</td><td>");   inhalt += statusText(cfg.data_display_enable);
  inhalt += F("</td></tr><tr><td>Ausgang D4</td><td>");         inhalt += statusText(cfg.data_relais_enable);
  inhalt += F("</td></tr></table></details>");

  inhalt += F("<div class='reihe'><a class='btn prim' href='/cfg'>Konfiguration</a>"
              "<a class='btn' href='/json' target='_blank'>JSON</a>"
              "<a class='btn gefahr' href='/boot' onclick=\"return confirm('Sensor jetzt neu starten?')\">Sensor neu starten</a></div>");

  inhalt += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", inhalt);
}


//********************************************************
// Bausteine für die Konfigurationsseite
//********************************************************

// Karte beginnen. schalterName != nullptr -> Schalter im Kartenkopf
void karteStart(String& h, const char* titel, const char* schalterName, bool an, const char* info) {
  h += F("<div class='card'");
  if (schalterName) h += F(" data-schalter");
  h += F("><div class='card-kopf'><h3>");
  h += titel;
  h += F("</h3>");
  if (schalterName) {
    h += F("<label class='sw'><input type='checkbox' name='");
    h += schalterName;
    h += "'";
    if (an) h += F(" checked");
    h += F("><span></span></label>");
  }
  h += F("</div><div class='card-inhalt'>");
  if (info) {
    h += F("<p class='info'>");
    h += info;
    h += F("</p>");
  }
}

void karteEnde(String& h) {
  h += F("</div></div>");
}

void textFeld(String& h, const char* label, const char* name, const String& wert, int maxLaenge, const char* platzhalter, const char* typ) {
  h += F("<label class='f'>");
  h += label;
  h += F("<input type='");
  h += typ;
  h += F("' name='");
  h += name;
  h += F("' maxlength='");
  h += maxLaenge;
  h += F("' value='");
  h += htmlEscape(wert);
  h += "'";
  if (platzhalter && strlen(platzhalter)) {
    h += F(" placeholder='");
    h += platzhalter;
    h += "'";
  }
  h += F("></label>");
}

void zahlFeld(String& h, const char* label, const char* name, long wert, const char* einheit, const char* extra) {
  h += F("<label class='f'>");
  h += label;
  h += F("<span class='einheit'><input type='number' name='");
  h += name;
  h += F("' value='");
  h += wert;
  h += "' ";
  if (extra) h += extra;
  h += F(">");
  if (einheit) h += einheit;
  h += F("</span></label>");
}

void auswahlFeld(String& h, const char* label, const char* name, int wert, const char* const optionen[], int anzahl) {
  h += F("<label class='f'>");
  h += label;
  h += F("<select name='");
  h += name;
  h += F("'>");
  for (int i = 0; i < anzahl; i++) {
    h += F("<option value='");
    h += i;
    h += "'";
    if (i == wert) h += F(" selected");
    h += ">";
    h += optionen[i];
    h += F("</option>");
  }
  h += F("</select></label>");
}

void wahlFeld(String& h, const char* name, const char* wert, bool gewaehlt, const char* titel, const char* beschreibung, bool gesperrt) {
  h += F("<label class='wahl");
  if (gesperrt) h += F(" gesperrt");
  h += F("'><input type='radio' name='");
  h += name;
  h += F("' value='");
  h += wert;
  h += "'";
  if (gewaehlt) h += F(" checked");
  if (gesperrt) h += F(" disabled");
  h += F("><div><b>");
  h += titel;
  h += F("</b>");
  if (beschreibung) {
    h += F("<small>");
    h += beschreibung;
    h += F("</small>");
  }
  h += F("</div></label>");
}

// Bereich, der nur bei gewählter Option sichtbar ist
void wennStart(String& h, const char* bedingung) {
  h += F("<div class='unter grid2' data-wenn='");
  h += bedingung;
  h += F("'>");
}

void wennEnde(String& h) {
  h += F("</div>");
}

//********************************************************
void webHandleConfig() {
  bool apModus = (webtypeGlob == 1);
  String inhalt = seitenKopf(apModus ? "WLAN einrichten" : "Konfiguration", apModus ? -1 : 1, false);
  inhalt.reserve(apModus ? 3000 + stationList.length() : 22000);

  if (apModus) {
    inhalt += F("<div class='card'><h3>Gefundene Netze</h3>");
    inhalt += stationList;
    inhalt += F("<p class='info' style='margin:6px 0 0'>Antippen &uuml;bernimmt den Namen.</p></div>");
  }

  inhalt += F("<form method='post' action='/save' novalidate>");

  //**********
  //WLAN
  //**********
  karteStart(inhalt, "WLAN", nullptr, false, nullptr);
  inhalt += F("<div class='grid2'>");
  textFeld(inhalt, "SSID (Netzwerkname)", "SSID", apModus ? String("") : String(cfg.SSID), 30, "", "text");
  textFeld(inhalt, "Passwort", "password", "", 63, apModus ? "" : "leer lassen = unver&auml;ndert", "password");
  inhalt += F("</div>");
  karteEnde(inhalt);

  if (!apModus) {
    //****************
    //Allgemein
    //****************
    karteStart(inhalt, "Allgemein", nullptr, false, nullptr);
    inhalt += F("<div class='grid2'>");
    textFeld(inhalt, "Sensorname (wird nach Neustart aktiv)", "sensorname_form", cfg.data_sensorname, sizeof(cfg.data_sensorname) - 1, "OpenCistern", "text");
    const char* const dezOptionen[] = { "keine", "1", "2" };
    auswahlFeld(inhalt, "Nachkommastellen F&uuml;llstand", "dezstellen_anzeige_form", cfg.data_dezstellen_anzeige, dezOptionen, 3);
    inhalt += F("</div><div style='margin-top:14px'><label class='sw'><input type='checkbox' name='anzeige_liter_check_form'");
    if (cfg.data_anzeige_liter_check == 1) inhalt += F(" checked");
    inhalt += F("><span></span>Volumen in Litern anzeigen</label></div>");
    karteEnde(inhalt);

    //**********
    //Sensor
    //**********
    karteStart(inhalt, "Sensor", nullptr, false, nullptr);
    inhalt += F("<div class='hinweis warn'>Nach einem Wechsel des Sensors oder der Modi ist ein Neustart n&ouml;tig (ESP kurz vom Strom trennen).</div>");
    wahlFeld(inhalt, "zisterne_sensor_form", "1", cfg.data_zisterne_sensor == 1, "HC-SR04 Ultraschall", "D1 &rarr; Echo, D2 &rarr; Trigger", false);
    wahlFeld(inhalt, "zisterne_sensor_form", "2", cfg.data_zisterne_sensor == 2, "VL53L0X Laser (TOF)", "D1 &rarr; SCL, D2 &rarr; SDA, I&sup2;C 0x29", false);
    wennStart(inhalt, "zisterne_sensor_form=2");
    const char* const l0xModus[] = { "Short", "Long" };
    auswahlFeld(inhalt, "Abstands-Modus", "distance_mode_vl53l0x_form", cfg.data_distance_mode_vl53l0x, l0xModus, 2);
    const char* const l0xTiming[] = { "Normal", "High Accuracy", "High Speed" };
    auswahlFeld(inhalt, "Timing", "accuracy_mode_vl53l0x_form", cfg.data_accuracy_mode_vl53l0x, l0xTiming, 3);
    wennEnde(inhalt);
    wahlFeld(inhalt, "zisterne_sensor_form", "3", cfg.data_zisterne_sensor == 3, "VL53L1X Laser (TOF)", "D1 &rarr; SCL, D2 &rarr; SDA, I&sup2;C 0x29", false);
    wennStart(inhalt, "zisterne_sensor_form=3");
    const char* const l1xModus[] = { "Short (1,3 m)", "Long (4 m)" };
    auswahlFeld(inhalt, "Abstands-Modus", "distance_mode_vl53l1x_form", cfg.data_distance_mode_vl53l1x, l1xModus, 2);
    wennEnde(inhalt);

    wahlFeld(inhalt, "zisterne_sensor_form", "4", cfg.data_zisterne_sensor == 4, "Drucksensor (Tauchsonde) am ADS1115", "D1 &rarr; SCL, D2 &rarr; SDA, I&sup2;C 0x48, Signal an A0. Die Spannung an A0 darf nicht h&ouml;her sein als die Versorgung des ADS1115.", false);
    wennStart(inhalt, "zisterne_sensor_form=4");
    zahlFeld(inhalt, "Spannung ohne Wasser", "druck_mv_leer_form", cfg.data_druck_mv_leer, "mV", "min='0' max='5999'");
    zahlFeld(inhalt, "Spannung am Ende des Messbereichs", "druck_mv_voll_form", cfg.data_druck_mv_voll, "mV", "min='1' max='6000'");
    zahlFeld(inhalt, "Messbereich", "druck_cm_form", cfg.data_druck_cm, "cm", "min='1' max='5000'");
    wennEnde(inhalt);

    inhalt += F("<div class='abschnitt'>Einbau</div>"
                "<p class='info'>Beim Drucksensor beide Abst&auml;nde vom oberen Rand der Zisterne messen.</p><div class='grid2'>");
    zahlFeld(inhalt, "Abstand Sensor &ndash; Boden", "abst_sen_boden_form", cfg.data_abst_sen_boden, "cm", "min='0' max='9999'");
    zahlFeld(inhalt, "Abstand Sensor &ndash; max. Wasserstand", "abst_sen_max_form", cfg.data_abst_sen_max, "cm", "min='0' max='9999'");
    inhalt += F("</div>");
    karteEnde(inhalt);

    //****************
    //Zisternenbauform
    //****************
    karteStart(inhalt, "Bauform der Zisterne", nullptr, false, "Wird f&uuml;r die Berechnung des Volumens in Litern ben&ouml;tigt.");
    wahlFeld(inhalt, "zisterne_bauform_form", "1", strcmp(cfg.data_zisterne_bauform, "1") == 0, "Zylinder stehend", nullptr, false);
    wennStart(inhalt, "zisterne_bauform_form=1");
    zahlFeld(inhalt, "Durchmesser", "zisterne_durchmesser_form", cfg.data_zisterne_durchmesser, "cm", "min='0'");
    wennEnde(inhalt);
    wahlFeld(inhalt, "zisterne_bauform_form", "5", strcmp(cfg.data_zisterne_bauform, "5") == 0, "Zylinder liegend", nullptr, false);
    wennStart(inhalt, "zisterne_bauform_form=5");
    zahlFeld(inhalt, "Durchmesser", "zisterne_durchmesser_liegend_form", cfg.data_zisterne_durchmesser_liegend, "cm", "min='0'");
    zahlFeld(inhalt, "L&auml;nge", "zisterne_laenge_liegend_form", cfg.data_zisterne_laenge_liegend, "cm", "min='0'");
    wennEnde(inhalt);
    wahlFeld(inhalt, "zisterne_bauform_form", "2", strcmp(cfg.data_zisterne_bauform, "2") == 0, "Quader", nullptr, false);
    wennStart(inhalt, "zisterne_bauform_form=2");
    zahlFeld(inhalt, "Seite A", "zisterne_x_form", cfg.data_zisterne_x, "cm", "min='0'");
    zahlFeld(inhalt, "Seite B", "zisterne_y_form", cfg.data_zisterne_y, "cm", "min='0'");
    wennEnde(inhalt);
    wahlFeld(inhalt, "zisterne_bauform_form", "3", strcmp(cfg.data_zisterne_bauform, "3") == 0, "&Uuml;ber Grundfl&auml;che", nullptr, false);
    wennStart(inhalt, "zisterne_bauform_form=3");
    zahlFeld(inhalt, "Grundfl&auml;che", "zisterne_fl_form", cfg.data_zisterne_fl, "cm&sup2;", "min='0'");
    wennEnde(inhalt);
    wahlFeld(inhalt, "zisterne_bauform_form", "4", strcmp(cfg.data_zisterne_bauform, "4") == 0, "&Uuml;ber Maximalvolumen", nullptr, false);
    wennStart(inhalt, "zisterne_bauform_form=4");
    zahlFeld(inhalt, "Maximalvolumen", "zisterne_vl_form", cfg.data_zisterne_vl, "Liter", "min='0'");
    wennEnde(inhalt);
    karteEnde(inhalt);

    //****************
    //Temperatursensor
    //****************
    karteStart(inhalt, "Temperatur- / Luftfeuchte-Sensor", "temp_check_enable", cfg.data_temperatur_enable == 1, nullptr);
    wahlFeld(inhalt, "temp_check_form", "1", cfg.data_temperatur == 1, "DHT22", "an GPIO 14 (D5), 10 k&#8486; von Daten gegen VCC", false);
    wahlFeld(inhalt, "temp_check_form", "2", cfg.data_temperatur == 2, "BME280", "Temperatur, Luftfeuchte und Luftdruck. I&sup2;C an D1/D2 oder D6/D7 mit 3,3 V, wird automatisch gesucht. Mit dem HC-SR04 nur an D6/D7.", false);
    wahlFeld(inhalt, "temp_check_form", "3", cfg.data_temperatur == 3, "DS18B20", "nur Temperatur, auch wasserdicht erh&auml;ltlich. An GPIO 14 (D5), 4,7 k&#8486; von Daten gegen 3,3 V", false);
    wahlFeld(inhalt, "temp_check_form", "4", cfg.data_temperatur == 4, "BMP280", "Temperatur und Luftdruck, Anschluss wie BME280", false);
    inhalt += F("<div class='grid2'>");
    zahlFeld(inhalt, "H&ouml;he &uuml;ber dem Meer, rechnet den Luftdruck um (0 = aus)", "hoehe_nn_form", cfg.data_hoehe_nn, "m", "min='0' max='5000'");
    inhalt += F("</div>");
    karteEnde(inhalt);

    //**********
    //MQTT
    //**********
    karteStart(inhalt, "MQTT", "mqtt_check_form", cfg.data_mqtt_check == 1, "Sendet die Messwerte regelm&auml;&szlig;ig an einen MQTT-Broker.");
    inhalt += F("<div class='grid2'>");
    textFeld(inhalt, "Server", "mqtt_server_form", cfg.data_mqtt_server, sizeof(cfg.data_mqtt_server) - 1, "IP oder Name des Brokers", "text");
    zahlFeld(inhalt, "Port (leer/0 = 1883)", "mqtt_port_form", cfg.data_mqtt_port, nullptr, "min='0' max='65535'");
    textFeld(inhalt, "Benutzer", "mqtt_benutzer_form", cfg.data_mqtt_benutzer, sizeof(cfg.data_mqtt_benutzer) - 1, "Benutzername", "text");
    textFeld(inhalt, "Passwort", "mqtt_passwort_form", "", sizeof(cfg.data_mqtt_passwort) - 1, "leer lassen = unver&auml;ndert", "password");
    zahlFeld(inhalt, "Intervall", "mqtt_intervall_form", cfg.data_mqtt_intervall, "Sekunden", "min='5'");
    inhalt += F("</div><div class='abschnitt'>Topics</div><div class='grid2'>");
    textFeld(inhalt, "F&uuml;llstand", "mqtt_topic_form", cfg.data_mqtt_topic, sizeof(cfg.data_mqtt_topic) - 1, "z.B. haus/garten/zisterne", "text");
    textFeld(inhalt, "Abstand", "mqtt_topic_abstand_form", cfg.data_mqtt_abstand_topic, sizeof(cfg.data_mqtt_abstand_topic) - 1, "", "text");
    textFeld(inhalt, "Liter (nur mit Literanzeige)", "mqtt_topic_liter_form", cfg.data_mqtt_liter_topic, sizeof(cfg.data_mqtt_liter_topic) - 1, "", "text");
    textFeld(inhalt, "Temperatur (nur mit Sensor)", "mqtt_topic_temperature_form", cfg.data_mqtt_temperature_topic, sizeof(cfg.data_mqtt_temperature_topic) - 1, "", "text");
    textFeld(inhalt, "Luftfeuchte (DHT22, BME280)", "mqtt_topic_humidity_form", cfg.data_mqtt_humidity_topic, sizeof(cfg.data_mqtt_humidity_topic) - 1, "", "text");
    textFeld(inhalt, "Luftdruck (BME280, BMP280)", "mqtt_topic_pressure_form", cfg.data_mqtt_pressure_topic, sizeof(cfg.data_mqtt_pressure_topic) - 1, "", "text");
    inhalt += F("</div><div style='margin-top:14px'><label class='sw'><input type='checkbox' name='ha_form'");
    if (haAn()) inhalt += F(" checked");
    inhalt += F("><span></span>In Home Assistant automatisch anlegen</label></div>"
                "<p class='info' style='margin:8px 0 0'>Das Ger&auml;t erscheint dort unter Einstellungen &rarr; Ger&auml;te &amp; Dienste &rarr; MQTT. "
                "Angelegt werden alle Werte, die oben ein Topic haben. Ausschalten entfernt sie wieder.</p>");
    karteEnde(inhalt);

    //**********
    //Eigene API
    //**********
    karteStart(inhalt, "Eigene API", "eigenapi_check_form", cfg.data_eigenapi_check == 1,
               "Ruft regelm&auml;&szlig;ig eine eigene URL auf. <code>_abstand</code> und <code>_fuellstand</code> im Pfad werden durch die Messwerte ersetzt, z.B. <code>/zisterne.php?abs=_abstand&amp;hoehe=_fuellstand</code>.");
    inhalt += F("<div class='grid2'>");
    textFeld(inhalt, "Server", "eigenapi_server_form", cfg.data_eigenapi_server, sizeof(cfg.data_eigenapi_server) - 1, "z.B. 192.168.178.10", "text");
    textFeld(inhalt, "Pfad", "eigenapi_pfad_form", cfg.data_eigenapi_pfad, sizeof(cfg.data_eigenapi_pfad) - 1, "/pfad?abs=_abstand", "text");
    zahlFeld(inhalt, "Port", "eigenapi_port_form", cfg.data_eigenapi_port, nullptr, "min='1' max='65535'");
    zahlFeld(inhalt, "Intervall", "eigenapi_intervall_form", cfg.data_eigenapi_intervall, "Sekunden", "min='5'");
    inhalt += F("</div>");
    karteEnde(inhalt);

    //*********
    //Web API
    //*********
    karteStart(inhalt, "bubux.de Web-API", "webapi_check_form", cfg.data_webapi_check == 1,
               "Sendet F&uuml;llstand, MAC-Adresse, lokale IP und Firmware-Version an www.bubux.de. Dort gibt es eine grafische Auswertung der letzten 30 Tage, die &uuml;ber das Men&uuml; erreichbar ist.");
    karteEnde(inhalt);

    //****************
    //Externes Display
    //****************
    karteStart(inhalt, "Externes Display (I&sup2;C an D6/D7)", "display_on", cfg.data_display_enable == 1,
               "Taster an D8 schaltet die Anzeige ein und aus. &Auml;nderungen werden nach einem Neustart aktiv.");
    wahlFeld(inhalt, "display_form", "1", cfg.data_display == 1, "LCD 1602", "I&sup2;C 0x27", false);
    wahlFeld(inhalt, "display_form", "2", cfg.data_display == 2, "LCD 1604 / 2004", "I&sup2;C 0x27", false);
    wahlFeld(inhalt, "display_form", "3", cfg.data_display == 3, "OLED SSD1306 / SH1106, 128&times;64", "I&sup2;C 0x3C oder 0x3D", false);
    karteEnde(inhalt);

    //***************
    //Externes Relais
    //***************
    karteStart(inhalt, "Ausgang D4 schalten", "relais_on", cfg.data_relais_enable == 1,
               "Z.B. f&uuml;r eine Pumpe &uuml;ber ein Relais. Gepr&uuml;ft wird alle 30 Sekunden.");
    const char* const krit[] = { "kleiner als (&lt;)", "gr&ouml;&szlig;er als (&gt;)" };
    inhalt += F("<div class='grid-paar'>");
    auswahlFeld(inhalt, "Einschalten, wenn F&uuml;llstand", "relais_an_krit_form", cfg.data_relais_an_krit, krit, 2);
    zahlFeld(inhalt, "Wert", "relais_an_wert_form", cfg.data_relais_an_wert, "%", "min='0' max='100'");
    inhalt += F("</div><div class='grid-paar' style='margin-top:10px'>");
    auswahlFeld(inhalt, "Ausschalten, wenn F&uuml;llstand", "relais_aus_krit_form", cfg.data_relais_aus_krit, krit, 2);
    zahlFeld(inhalt, "Wert", "relais_aus_wert_form", cfg.data_relais_aus_wert, "%", "min='0' max='100'");
    inhalt += F("</div>");
    karteEnde(inhalt);

    //*********
    //OTA
    //*********
    String otaInfo = F("Der Sensor schaut st&uuml;ndlich, ob es unter <code>");
    otaInfo += OTA_ORDNER;
    otaInfo += F("</code> eine Datei mit h&ouml;herer Version gibt, z.B. <code>");
    otaInfo += OTA_NAME;
    otaInfo += fw_version + 1;
    otaInfo += F(".bin</code>, und installiert sie.");
    karteStart(inhalt, "Update-Suche auf dem Server", "ota_check_form", cfg.data_ota_check == 1, otaInfo.c_str());
    inhalt += F("<p class='info' style='margin:0'>Letzte Suche: ");
    inhalt += otaStatus;
    inhalt += F("</p>");
    karteEnde(inhalt);

    //**********
    //NTP
    //**********
    karteStart(inhalt, "Zeit (NTP)", nullptr, false, "Sommer- und Winterzeit werden automatisch ber&uuml;cksichtigt. &Auml;nderungen werden nach einem Neustart aktiv.");
    inhalt += F("<div class='grid2'>");
    textFeld(inhalt, "Zeitserver", "ntp_server_form", cfg.data_ntp_server, 49, "leer = pool.ntp.org", "text");
    inhalt += F("</div>");
    karteEnde(inhalt);

    //*********
    //JSON
    //*********
    karteStart(inhalt, "Daten per JSON", nullptr, false, nullptr);
    inhalt += F("<p class='info' style='margin:0'>Die Messwerte gibt es auch maschinenlesbar unter <a href='/json' target='_blank'>http://");
    inhalt += ipAdresse;
    inhalt += F("/json</a>. Den Ausgang D4 schaltet <code>/relais?status=1</code> bzw. <code>0</code>.</p>");
    karteEnde(inhalt);
  }

  inhalt += F("<div class='speichern'><input type='submit' class='btn prim' value='Speichern'>");
  if (!apModus) inhalt += F("<a class='btn' href='/'>Abbrechen</a>");
  inhalt += F("</div></form>");

  //**********
  //Firmware (eigene Formulare)
  //**********
  if (!apModus) {
    inhalt += F("<div class='card' style='margin-top:18px'><h3>Firmware</h3><p class='info'>Installiert: v");
    inhalt += fw_version;
    inhalt += F(". Eine neue Version kannst du hier direkt hochladen (Arduino IDE: Sketch &rarr; Kompilierte Bin&auml;rdatei exportieren).</p>"
                "<form method='post' action='/update' enctype='multipart/form-data' class='reihe' "
                "onsubmit=\"var b=this.querySelector('[type=submit]');b.disabled=true;b.value='Wird hochgeladen ... bitte warten';\">"
                "<input type='file' name='firmware' accept='.bin' required>"
                "<input type='submit' class='btn' value='Hochladen und installieren'></form>"
                "<form method='post' action='/ota' class='reihe' style='margin-top:12px'>"
                "<input type='submit' class='btn' value='Jetzt auf dem Server suchen'></form></div>");
  }
  inhalt += FPSTR(KONFIG_JS);
  inhalt += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", inhalt);
}

//********************************************************
void webHandleConfigSave() {
  bool apModus = (webtypeGlob == 1);

  cfg.valid = 1;

  //************************************************************
  //WLAN (im AP-Modus wird nur das gespeichert)
  //************************************************************
  if (server.hasArg("SSID") && server.arg("SSID").length() > 0) {
    server.arg("SSID").toCharArray(cfg.SSID, sizeof(cfg.SSID));
  }
  if (server.hasArg("password")) {
    // Im normalen Betrieb bedeutet ein leeres Feld: Passwort nicht ändern
    if (apModus || server.arg("password").length() > 0) {
      server.arg("password").toCharArray(cfg.password, sizeof(cfg.password));
    }
  }

  if (!apModus) {
    //************************************************************
    //Sensordaten
    //************************************************************
    if (server.hasArg("abst_sen_boden_form")) cfg.data_abst_sen_boden = server.arg("abst_sen_boden_form").toInt();
    if (server.hasArg("abst_sen_max_form"))   cfg.data_abst_sen_max = server.arg("abst_sen_max_form").toInt();

    //************************************************************
    //Eigene API
    //************************************************************
    cfg.data_eigenapi_check = checkboxArg("eigenapi_check_form");
    kopiereArg("eigenapi_server_form", cfg.data_eigenapi_server, sizeof(cfg.data_eigenapi_server));
    kopiereArg("eigenapi_pfad_form", cfg.data_eigenapi_pfad, sizeof(cfg.data_eigenapi_pfad));
    if (server.hasArg("eigenapi_port_form"))      cfg.data_eigenapi_port = server.arg("eigenapi_port_form").toInt();
    if (server.hasArg("eigenapi_intervall_form")) cfg.data_eigenapi_intervall = max(5L, server.arg("eigenapi_intervall_form").toInt());

    //************************************************************
    //Web API und OTA
    //************************************************************
    cfg.data_webapi_check = checkboxArg("webapi_check_form");
    cfg.data_ota_check = checkboxArg("ota_check_form");

    //************************************************************
    //Temperatursensoren
    //************************************************************
    cfg.data_temperatur_enable = checkboxArg("temp_check_enable");
    if (server.arg("temp_check_form") == "1") cfg.data_temperatur = 1;
    if (server.arg("temp_check_form") == "2") cfg.data_temperatur = 2;
    if (server.arg("temp_check_form") == "3") cfg.data_temperatur = 3;
    if (server.arg("temp_check_form") == "4") cfg.data_temperatur = 4;
    if (server.hasArg("hoehe_nn_form")) cfg.data_hoehe_nn = begrenze(server.arg("hoehe_nn_form").toInt(), 0, 5000);

    //************************************************************
    //MQTT
    //************************************************************
    cfg.data_mqtt_check = checkboxArg("mqtt_check_form");
    cfg.data_ha_aus = checkboxArg("ha_form") ? 0 : 1;
    haFaellig = true;                       // Anmeldung mit den neuen Einstellungen wiederholen
    kopiereArg("mqtt_server_form", cfg.data_mqtt_server, sizeof(cfg.data_mqtt_server));
    if (server.hasArg("mqtt_port_form")) cfg.data_mqtt_port = server.arg("mqtt_port_form").toInt();
    kopiereArg("mqtt_benutzer_form", cfg.data_mqtt_benutzer, sizeof(cfg.data_mqtt_benutzer));
    if (server.arg("mqtt_passwort_form").length() > 0) {
      kopiereArg("mqtt_passwort_form", cfg.data_mqtt_passwort, sizeof(cfg.data_mqtt_passwort));
    }
    kopiereArg("mqtt_topic_form", cfg.data_mqtt_topic, sizeof(cfg.data_mqtt_topic));
    kopiereArg("mqtt_topic_abstand_form", cfg.data_mqtt_abstand_topic, sizeof(cfg.data_mqtt_abstand_topic));
    kopiereArg("mqtt_topic_liter_form", cfg.data_mqtt_liter_topic, sizeof(cfg.data_mqtt_liter_topic));
    kopiereArg("mqtt_topic_temperature_form", cfg.data_mqtt_temperature_topic, sizeof(cfg.data_mqtt_temperature_topic));
    kopiereArg("mqtt_topic_humidity_form", cfg.data_mqtt_humidity_topic, sizeof(cfg.data_mqtt_humidity_topic));
    kopiereArg("mqtt_topic_pressure_form", cfg.data_mqtt_pressure_topic, sizeof(cfg.data_mqtt_pressure_topic));
    if (server.hasArg("mqtt_intervall_form")) cfg.data_mqtt_intervall = max(5L, server.arg("mqtt_intervall_form").toInt());

    //************************************************************
    //Sensortyp und Name
    //************************************************************
    String sensor = server.arg("zisterne_sensor_form");
    if (sensor == "1" || sensor == "2" || sensor == "3" || sensor == "4") cfg.data_zisterne_sensor = sensor.toInt();
    if (server.hasArg("druck_mv_leer_form") && server.hasArg("druck_mv_voll_form")) {
      cfg.data_druck_mv_leer = begrenze(server.arg("druck_mv_leer_form").toInt(), 0, 5999);
      cfg.data_druck_mv_voll = begrenze(server.arg("druck_mv_voll_form").toInt(), cfg.data_druck_mv_leer + 1, 6000);
    }
    if (server.hasArg("druck_cm_form")) cfg.data_druck_cm = begrenze(server.arg("druck_cm_form").toInt(), 1, 5000);
    kopiereArg("sensorname_form", cfg.data_sensorname, sizeof(cfg.data_sensorname));
    if (server.hasArg("distance_mode_vl53l1x_form")) cfg.data_distance_mode_vl53l1x = begrenze(server.arg("distance_mode_vl53l1x_form").toInt(), 0, 1);
    if (server.hasArg("distance_mode_vl53l0x_form")) cfg.data_distance_mode_vl53l0x = begrenze(server.arg("distance_mode_vl53l0x_form").toInt(), 0, 1);
    if (server.hasArg("accuracy_mode_vl53l0x_form")) cfg.data_accuracy_mode_vl53l0x = begrenze(server.arg("accuracy_mode_vl53l0x_form").toInt(), 0, 2);

    //************************************************************
    //Bauform
    //************************************************************
    kopiereArg("zisterne_bauform_form", cfg.data_zisterne_bauform, sizeof(cfg.data_zisterne_bauform));
    if (server.hasArg("zisterne_durchmesser_form"))         cfg.data_zisterne_durchmesser = server.arg("zisterne_durchmesser_form").toInt();
    if (server.hasArg("zisterne_durchmesser_liegend_form")) cfg.data_zisterne_durchmesser_liegend = server.arg("zisterne_durchmesser_liegend_form").toInt();
    if (server.hasArg("zisterne_laenge_liegend_form"))      cfg.data_zisterne_laenge_liegend = server.arg("zisterne_laenge_liegend_form").toInt();
    if (server.hasArg("zisterne_x_form"))  cfg.data_zisterne_x = server.arg("zisterne_x_form").toInt();
    if (server.hasArg("zisterne_y_form"))  cfg.data_zisterne_y = server.arg("zisterne_y_form").toInt();
    if (server.hasArg("zisterne_fl_form")) cfg.data_zisterne_fl = server.arg("zisterne_fl_form").toInt();
    if (server.hasArg("zisterne_vl_form")) cfg.data_zisterne_vl = server.arg("zisterne_vl_form").toInt();
    cfg.data_anzeige_liter_check = checkboxArg("anzeige_liter_check_form");
    if (server.hasArg("dezstellen_anzeige_form")) cfg.data_dezstellen_anzeige = begrenze(server.arg("dezstellen_anzeige_form").toInt(), 0, 2);

    //************************************************************
    // Displays
    //************************************************************
    cfg.data_display_enable = checkboxArg("display_on");
    String disp = server.arg("display_form");
    if (disp == "1" || disp == "2" || disp == "3") cfg.data_display = disp.toInt();

    //************************************************************
    // NTP
    //************************************************************
    if (server.hasArg("ntp_server_form")) {
      String ntp = server.arg("ntp_server_form");
      ntp.trim();
      ntp.toCharArray(cfg.data_ntp_server, sizeof(cfg.data_ntp_server));
    }

    //************************************************************
    // Externes Relais
    //************************************************************
    cfg.data_relais_enable = checkboxArg("relais_on");
    if (server.hasArg("relais_an_krit_form"))  cfg.data_relais_an_krit = begrenze(server.arg("relais_an_krit_form").toInt(), 0, 1);
    if (server.hasArg("relais_aus_krit_form")) cfg.data_relais_aus_krit = begrenze(server.arg("relais_aus_krit_form").toInt(), 0, 1);
    if (server.hasArg("relais_an_wert_form"))  cfg.data_relais_an_wert = server.arg("relais_an_wert_form").toInt();
    if (server.hasArg("relais_aus_wert_form")) cfg.data_relais_aus_wert = server.arg("relais_aus_wert_form").toInt();
  }

  Serial.println("Speichere Konfiguration in EEPROM...");
  speicherekonfig();
  Serial.println("...fertig!");

  String inhalt = seitenKopf("Gespeichert", apModus ? -1 : 1, false);
  inhalt += F("<div class='card'><p style='margin-top:0'>&#10003; Die Konfiguration wurde gespeichert.</p>"
              "<div class='hinweis warn' style='margin-bottom:0'>&Auml;nderungen an WLAN, Sensor, Sensorname, Display oder Zeitserver werden erst nach einem Neustart aktiv.</div>");
  if (!apModus) {
    inhalt += F("<div class='reihe' style='margin-top:14px'><a class='btn prim' href='/'>Zur &Uuml;bersicht</a>"
                "<a class='btn' href='/cfg'>Zur&uuml;ck zur Konfiguration</a>"
                "<a class='btn gefahr' href='/boot'>Jetzt neu starten</a></div>");
  } else {
    inhalt += F("<div class='reihe' style='margin-top:14px'><a class='btn prim' href='/boot'>Jetzt neu starten</a></div>");
  }
  inhalt += F("</div>");
  inhalt += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", inhalt);
}

//********************************************************
// Messwerte als JSON (Format unverändert)
void webHandleJSON() {
  String inhalt;

  inhalt = "{\"Sensor\":\"";
  inhalt += anwendungsname;
  inhalt += "\",\"IP\":\"";
  inhalt += ipAdresse;
  inhalt += "\"";

  inhalt += ",\"Fuellstand\":\"";
  inhalt += fuellstand;
  inhalt += "\"";

  inhalt += ",\"Abstand\":\"";
  inhalt += abstand;
  inhalt += "\"";

  if (cfg.data_zisterne_sensor == 4 && !isnan(wasserhoehe)) {
    inhalt += ",\"Fuellhoehe\":\"";
    inhalt += String(wasserhoehe, 0);
    inhalt += "\"";
  }

  if (cfg.data_anzeige_liter_check == 1) {
    inhalt += ",\"Liter\":\"";
    inhalt += volumen;
    inhalt += "\"";
  }

  if (cfg.data_temperatur_enable == 1) {
    inhalt += ",\"Temperatur\":\"";
    inhalt += temperature;
    inhalt += "\"";
    if (tempHatFeuchte()) {
      inhalt += ",\"Luftfeuchtigkeit\":\"";
      inhalt += humidity;
      inhalt += "\"";
    }
    if (tempHatDruck()) {
      inhalt += ",\"Luftdruck\":\"";
      inhalt += pressure;
      inhalt += "\"";
    }
  }

  if (cfg.data_relais_enable == 1) {
    int relais_status = digitalRead(relaisPIN);
    inhalt += ",\"Relaisausgang\":\"";
    inhalt += relais_status;
    inhalt += "\"";
  }

  inhalt += "}";

  server.send(200, "application/json", inhalt);
}

//********************************************************
void webHandleRelais() {
  String inhalt;

  if (cfg.data_relais_enable == 0) {
    inhalt += "{\"Relaisausgang\":\"";
    inhalt += "nicht aktiviert";
    inhalt += "\"}";
  }

  if (cfg.data_relais_enable == 1) {

    if (server.hasArg("status")) {
      if (server.arg("status") == "1") {
        digitalWrite(relaisPIN, HIGH);
        Serial.println("Relaisausgang High");
      }
      if (server.arg("status") == "0") {
        digitalWrite(relaisPIN, LOW);
        Serial.println("Relaisausgang Low");
      }
    }

    int relais_status = digitalRead(relaisPIN);
    inhalt += "{\"Relaisausgang\":\"";
    inhalt += relais_status;
    inhalt += "\"}";
  }

  server.send(200, "application/json", inhalt);
}

//********************************************************
void webHandleMailTest() {
  String inhalt = seitenKopf("Test Mailversand", 1, false);
  inhalt += F("<div class='card'><p style='margin-top:0'>Der Mailversand ist noch nicht aktiv.</p>"
              "<a class='btn' href='/cfg'>Zur&uuml;ck zur Konfiguration</a></div>");
  inhalt += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", inhalt);
}

//********************************************************
void webHandleBoot() {
  String inhalt = seitenKopf("Neustart", -1, false);
  inhalt += F("<div class='card'><p style='margin-top:0'>Der Sensor wird <b>jetzt</b> neu gestartet.</p>"
              "<p class='info'>Die Seite l&auml;dt in ca. 20 Sekunden automatisch neu.</p>"
              "<a class='btn' href='/'>Zur &Uuml;bersicht</a></div>"
              "<script>setTimeout(function(){location.href='/'},20000)</script>");
  inhalt += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", inhalt);
  delay(500);
  system_restart();
}
