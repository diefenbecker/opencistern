//********************************************************
void setupTimeOutCount()
//Prüft ob der AP zu lange läuft. Sensor wird ggf. resettet
{
  if (setupTimeOut >= setupTimeOutLimit) {
    Serial.println("Sensor-Restart weil AP zu lange geöffnet");
    system_restart();
  } else {
    //Serial.println("Ticker1");
    setupTimeOut++;
  }
}

//********************************************************
String macToStr(const uint8_t* mac)
//Erstellt einen String der MAC-Adresse
{
  String result;
  for (int i = 0; i < 6; ++i) {
    result += String(mac[i], 16);
    if (i < 5)
      result += ':';
  }
  return result;
}

//********************************************************
String macToHostname(const uint8_t* mac)
//Erstellt einen Hostnamen aus den letzten drei Stellen der MAC-Adresse
{
  String result = "ESP_";
  for (int i = 3; i < 6; ++i) {
    result += String(mac[i], 16);
  }
  result.toUpperCase();
  return result;
}

//********************************************************
String ipAddress(int Mode) {
  //Gibt die IP als String zurück
  IPAddress ip;
  if (Mode == 0) {
    ip = WiFi.localIP();
  }
  else
  { // WiFi access point
    ip = WiFi.softAPIP();
  }
  String ipStr = String(ip[0]) + '.' + String(ip[1]) + '.' + String(ip[2]) + '.' + String(ip[3]);
  return ipStr;
}

//********************************************************
String getHostname(int Mode) {
  // Gibt den Hostnamen als String zurück
  uint8_t mac[6];

  if (Mode == 0) {                            // WiFi Client
    WiFi.macAddress(mac);
  }
  else
  { // WiFi access point
    WiFi.softAPmacAddress(mac);
  }
  String hostname = macToHostname(mac);
  return hostname;
}

//********************************************************
// Aktuelle Ortszeit. false, solange noch keine NTP-Zeit da ist.
bool holeZeit(struct tm& zeit) {
  time_t jetzt = time(nullptr);
  localtime_r(&jetzt, &zeit);
  return zeit.tm_year > 120;  // vor 2020 -> noch nicht synchronisiert
}

//********************************************************
// Uhrzeit als "HH:MM:SS"
String zeitText() {
  struct tm zeit;
  if (!holeZeit(zeit)) return "--:--:--";
  char b[10];
  snprintf(b, sizeof(b), "%02d:%02d:%02d", zeit.tm_hour, zeit.tm_min, zeit.tm_sec);
  return String(b);
}

//********************************************************
// Sonderzeichen für HTML entschärfen
String htmlEscape(const String& text) {
  String s = text;
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("'", "&#39;");
  s.replace("\"", "&quot;");
  return s;
}

//********************************************************
// Text aus einem Formularfeld sicher in ein char-Feld kopieren
void kopiereArg(const char* name, char* ziel, size_t groesse) {
  if (server.hasArg(name)) {
    server.arg(name).toCharArray(ziel, groesse);
  }
}

//********************************************************
// Checkbox aus dem Formular: 1 wenn angehakt, sonst 0
int checkboxArg(const char* name) {
  return (server.hasArg(name) && server.arg(name) == "on") ? 1 : 0;
}
