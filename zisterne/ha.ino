//**********************************************
// Home Assistant: Gerät und Werte automatisch anlegen
// (MQTT Discovery, https://www.home-assistant.io/integrations/mqtt)
//
// Für jeden Wert geht eine Beschreibung (JSON, gespeichert) an
//   homeassistant/sensor/zisterne_<mac>/<wert>/config
// Home Assistant legt daraus Gerät und Sensoren an, ohne YAML.
//
// Gesendet wird sie nach dem Start, nach dem Speichern der
// Konfiguration und danach einmal pro Stunde, jeweils zusammen mit
// den Messwerten. Werte ohne Topic, ausgeschaltete Werte oder ein
// ausgeschalteter Schalter bekommen eine leere Beschreibung, damit
// verschwinden sie aus Home Assistant.
//**********************************************
const unsigned long HA_WIEDERHOLEN = 3600000UL;   // stündlich, falls der Broker sie verloren hat
unsigned long haZuletzt = 0;
bool haFaellig = true;                            // beim nächsten Verbinden senden

// Neues Feld in der Konfiguration: 1 = aus, alles andere = an.
// So ist es auch nach dem Update an, wenn im EEPROM noch nichts steht.
bool haAn() {
  return cfg.data_ha_aus != 1;
}

// Text für JSON absichern
String haText(const char* text) {
  String s = text;
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  return s;
}

String haKennung() {
  char b[20];
  snprintf(b, sizeof(b), "zisterne_%02x%02x%02x", mac[3], mac[4], mac[5]);
  return String(b);
}

// Einen Wert anmelden (aktiv) oder entfernen
bool haWert(PubSubClient& client, const char* teil, const char* name, const char* topic, bool aktiv, const char* extra) {
  String ziel = "homeassistant/sensor/" + haKennung() + "/" + teil + "/config";
  if (!haAn() || !aktiv || strlen(topic) == 0) {
    return client.publish(ziel.c_str(), "", true);
  }
  String j;
  j.reserve(700);
  j  = F("{\"name\":\"");              j += name;
  j += F("\",\"unique_id\":\"");       j += haKennung() + "_" + teil;
  j += F("\",\"state_topic\":\"");     j += haText(topic);
  j += F("\",\"state_class\":\"measurement\",");
  j += extra;
  // Kommt dreimal nichts mehr, gilt der Wert als nicht verfügbar
  j += F(",\"expire_after\":");        j += cfg.data_mqtt_intervall * 3 + 60;
  j += F(",\"device\":{\"identifiers\":[\""); j += haKennung();
  j += F("\"],\"name\":\"");           j += haText(anwendungsname.c_str());
  j += F("\",\"manufacturer\":\"Eigenbau\",\"model\":\"OpenCistern\",\"sw_version\":\""); j += fw_version;
  j += F("\",\"configuration_url\":\"http://"); j += ipAdresse;
  j += F("/\"}}");
  bool ok = client.publish(ziel.c_str(), j.c_str(), true);
  if (!ok) Serial.printf("HA-Anmeldung fehlgeschlagen: %s (%u Bytes)\n", teil, j.length());
  return ok;
}

// Wird bei bestehender MQTT-Verbindung aufgerufen, vor den Messwerten
void haAnmelden(PubSubClient& client) {
  if (!haFaellig && (!haAn() || millis() - haZuletzt < HA_WIEDERHOLEN)) return;
  bool temp = cfg.data_temperatur_enable == 1;
  bool ok = true;
  ok &= haWert(client, "fuellstand", "Füllstand", cfg.data_mqtt_topic, true,
               "\"unit_of_measurement\":\"%\",\"icon\":\"mdi:water-percent\"");
  ok &= haWert(client, "abstand", "Abstand", cfg.data_mqtt_abstand_topic, true,
               "\"unit_of_measurement\":\"cm\",\"device_class\":\"distance\",\"entity_category\":\"diagnostic\"");
  ok &= haWert(client, "liter", "Inhalt", cfg.data_mqtt_liter_topic, cfg.data_anzeige_liter_check == 1,
               "\"unit_of_measurement\":\"L\",\"device_class\":\"volume_storage\",\"suggested_display_precision\":0");
  ok &= haWert(client, "temperatur", "Temperatur", cfg.data_mqtt_temperature_topic, temp,
               "\"unit_of_measurement\":\"°C\",\"device_class\":\"temperature\",\"suggested_display_precision\":1");
  ok &= haWert(client, "luftfeuchte", "Luftfeuchte", cfg.data_mqtt_humidity_topic, temp && tempHatFeuchte(),
               "\"unit_of_measurement\":\"%\",\"device_class\":\"humidity\",\"suggested_display_precision\":0");
  ok &= haWert(client, "luftdruck", "Luftdruck", cfg.data_mqtt_pressure_topic, temp && tempHatDruck(),
               "\"unit_of_measurement\":\"hPa\",\"device_class\":\"atmospheric_pressure\",\"suggested_display_precision\":0");
  haFaellig = !ok;          // bei Fehler beim nächsten Mal noch einmal
  haZuletzt = millis();
  if (ok && haAn()) Serial.println("Bei Home Assistant angemeldet");
}
