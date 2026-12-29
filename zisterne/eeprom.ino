//********************************************************
// Text im EEPROM absichern: unbeschrieben (0xFF) -> leer,
// außerdem immer ein Endezeichen am Ende des Feldes
void sichereText(char* feld, size_t groesse) {
  if ((uint8_t)feld[0] == 0xFF) feld[0] = '\0';
  feld[groesse - 1] = '\0';
}
#define SICHERE(f) sichereText(f, sizeof(f))

//********************************************************
void ladekonfig() {
  // Konfiguration von EEPROM laden
  EEPROM.begin(4095);
  EEPROM.get( cfgStart, cfg );
  EEPROM.end();

  SICHERE(cfg.SSID);
  SICHERE(cfg.password);
  SICHERE(cfg.data_eigenapi_server);
  SICHERE(cfg.data_eigenapi_pfad);
  SICHERE(cfg.data_mqtt_server);
  SICHERE(cfg.data_mqtt_benutzer);
  SICHERE(cfg.data_mqtt_passwort);
  SICHERE(cfg.data_mqtt_topic);
  SICHERE(cfg.data_zisterne_bauform);
  SICHERE(cfg.data_mqtt_abstand_topic);
  SICHERE(cfg.data_ntp_server);
  SICHERE(cfg.data_mqtt_temperature_topic);
  SICHERE(cfg.data_mqtt_humidity_topic);
  SICHERE(cfg.data_mqtt_pressure_topic);
  SICHERE(cfg.data_mqtt_liter_topic);
  SICHERE(cfg.data_sensorname);
  SICHERE(cfg.data_mail_server);
  SICHERE(cfg.data_mail_benutzer);
  SICHERE(cfg.data_mail_passwort);

  // Alte Pushover-Daten (Tokens) verwerfen, beim nächsten Speichern sind sie auch im EEPROM weg
  memset(cfg.frei_1, 0, sizeof(cfg.frei_1));

  // Neue Felder: unbeschriebene oder unsinnige Werte durch Vorgaben ersetzen
  if (cfg.data_druck_mv_leer < 0 || cfg.data_druck_mv_voll > 6000 || cfg.data_druck_mv_voll <= cfg.data_druck_mv_leer
      || cfg.data_druck_cm < 1 || cfg.data_druck_cm > 5000) {
    cfg.data_druck_mv_leer = 0;
    cfg.data_druck_mv_voll = 5000;
    cfg.data_druck_cm = 500;
  }
  if (cfg.data_hoehe_nn < 0 || cfg.data_hoehe_nn > 5000) cfg.data_hoehe_nn = 0;

  // NTP-Server war bisher nicht einstellbar: nur gültige Namen übernehmen
  for (size_t i = 0; i < strlen(cfg.data_ntp_server); i++) {
    char c = cfg.data_ntp_server[i];
    if (!(isalnum(c) || c == '.' || c == '-')) { cfg.data_ntp_server[0] = '\0'; break; }
  }
}

//********************************************************
void speicherekonfig() {
  // Konfiguration auf EEPROM speichern
  EEPROM.begin(4095);
  EEPROM.put( cfgStart, cfg );
  delay(200);
  EEPROM.commit();
  EEPROM.end();
}

//********************************************************
void eraseConfig() {
  // Konfiguration auf EEPROM löschen
  EEPROM.begin(4095);
  for (unsigned int i = cfgStart ; i < cfgStart + sizeof(cfg) ; i++) {
    EEPROM.write(i, 0);
  }
  delay(200);
  EEPROM.commit();
  EEPROM.end();
}
