//**********************************************
// Firmware-Update
//
// 1) Update-Suche auf dem Server
//    Auf den Server kommt nur EINE Datei, die Version steht im Namen:
//      .../ota/zisterne/zisterne_1037.bin
//    Gesucht wird von fw_version+OTA_SPRUNG abwärts bis fw_version+1,
//    die erste vorhandene Datei gilt. Keine Versionsdatei, kein Skript.
//    - stündlich automatisch (installiert ohne Rückfrage)
//    - Knopf "Jetzt auf dem Server suchen": zeigt das Ergebnis,
//      installiert erst nach Bestätigung
// 2) Upload der .bin im Browser (Konfiguration -> Firmware)
//**********************************************

void neustartIn(unsigned long ms) {
  neustartAngefordert = true;
  neustartAb = millis() + ms;
}

String otaUrl(int version) {
  return String(OTA_ORDNER) + OTA_NAME + version + ".bin";
}

void otaLoop() {
  if (webtypeGlob == 1 || WiFi.status() != WL_CONNECTED) return;
  unsigned long warten = otaErsteSuche ? OTA_ERSTER : OTA_INTERVALL;
  if (millis() - otaLetzteSuche < warten) return;
  otaErsteSuche = false;
  otaLetzteSuche = millis();
  int groesse;
  int v = otaFinden(groesse);
  if (v > 0) otaLaden(v);
}

// Sucht die höchste aktuellere Version, ohne sie zu laden.
// Rückgabe: Version, 0 = nichts Neues, -1 = Fehler (Text in otaStatus)
int otaFinden(int& groesse) {
  groesse = 0;
  Serial.printf("Suche Update ab Version %d ...\n", fw_version + 1);
  for (int v = fw_version + OTA_SPRUNG; v > fw_version; v--) {
    String url = otaUrl(v);
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(8000);
    if (!http.begin(client, url)) continue;
    int code = http.GET();          // liest nur die Kopfzeilen
    if (code == HTTP_CODE_OK) groesse = http.getSize();
    http.end();
    client.stop();

    if (code == HTTP_CODE_NOT_FOUND) continue;
    if (code == HTTP_CODE_OK) {
      Serial.printf("Gefunden: %s\n", url.c_str());
      return v;
    }
    otaStatus = (code < 0) ? String("Server nicht erreichbar") : String("HTTP " + String(code) + " bei " + url);
    otaStatus += ", " + zeitText();
    return -1;
  }
  otaStatus = "aktuell (v" + String(fw_version) + "), " + zeitText();
  Serial.println("Kein Update gefunden");
  return 0;
}

// Lädt und installiert eine Version. true = ok, Neustart folgt
bool otaLaden(int version) {
  String url = otaUrl(version);
  Serial.printf("Lade %s\n", url.c_str());
  WiFiClient client;
  ESPhttpUpdate.onStart(update_started);
  ESPhttpUpdate.onError(update_error);
  ESPhttpUpdate.rebootOnUpdate(false);   // Neustart selbst, damit die Webseite noch antwortet
  t_httpUpdate_return ret = ESPhttpUpdate.update(client, url);
  if (ret == HTTP_UPDATE_OK) {
    otaStatus = "v" + String(version) + " installiert";
    Serial.println("Update erfolgreich");
    neustartIn(1500);
    return true;
  }
  otaStatus = "Fehler: " + ESPhttpUpdate.getLastErrorString();
  Serial.println(otaStatus);
  return false;
}

void update_started() {
  Serial.println("Update gestartet");
}

void update_error(int err) {
  Serial.printf("Update-Fehler %d\n", err);
}

//**********************************************
// Upload im Browser (/update)
//**********************************************
void webHandleUploadDaten() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    Serial.printf("Upload: %s\n", up.filename.c_str());
    uint32_t platz = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(platz)) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (Update.isRunning() && Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_END) {
    if (Update.end(true)) Serial.printf("Upload fertig: %u Bytes\n", (unsigned)up.totalSize);
    else Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.end();
  }
}

void webHandleUploadFertig() {
  if (!Update.hasError() && Update.isFinished()) {
    sendeMeldung("Update", F("&#10003; Die neue Firmware wurde installiert."), true);
    neustartIn(1500);
  } else {
    String t = F("Das Update ist fehlgeschlagen: ");
    t += Update.getErrorString();
    t += F(". Bitte eine .bin-Datei f&uuml;r den ESP8266 w&auml;hlen.");
    sendeMeldung("Update fehlgeschlagen", t, false);
  }
}

//**********************************************
// Knopf "Jetzt auf dem Server suchen" (/ota) und Bestätigung (/ota_install)
//**********************************************
void webHandleOtaSuche() {
  int groesse;
  int v = otaFinden(groesse);
  otaLetzteSuche = millis();
  if (v <= 0) {
    String t = (v == 0) ? String(F("Keine neue Version gefunden. Installiert ist v")) + fw_version + "."
                        : String(F("Die Suche ist fehlgeschlagen: ")) + otaStatus;
    t += F("<p class='info'>Gesucht wurde <code>");
    t += OTA_NAME; t += fw_version + 1; t += F(".bin</code> bis <code>");
    t += OTA_NAME; t += fw_version + OTA_SPRUNG; t += F(".bin</code> in <code>");
    t += OTA_ORDNER; t += F("</code>.</p>");
    sendeMeldung("Update-Suche", t, false);
    return;
  }
  otaStatus = "v" + String(v) + " verf&uuml;gbar, " + zeitText();
  String s = seitenKopf("Update-Suche", 1, 0);
  s += F("<div class='card'><p style='margin-top:0'>&#10003; Neue Version gefunden: <b>v");
  s += v;
  s += F("</b> (installiert ist v");
  s += fw_version;
  s += F(")</p><p class='info'>Datei: <code>");
  s += otaUrl(v);
  s += F("</code>");
  if (groesse > 0) {
    s += F(" &middot; ");
    s += String(groesse / 1024.0, 0);
    s += F(" KB");
  }
  s += F("</p><form method='post' action='/ota_install' class='reihe'>"
         "<input type='hidden' name='v' value='");
  s += v;
  s += F("'><input type='submit' class='btn prim' value='Jetzt installieren' "
         "onclick=\"this.value='Wird installiert ... bitte warten'\">"
         "<a class='btn' href='/cfg'>Abbrechen</a></form></div>");
  s += FPSTR(SEITEN_ENDE);
  server.send(200, "text/html", s);
}

void webHandleOtaInstall() {
  int v = server.arg("v").toInt();
  if (v <= fw_version) {
    sendeMeldung("Update", F("Ung&uuml;ltige Version."), false);
    return;
  }
  if (otaLaden(v)) {
    sendeMeldung("Update", "&#10003; Version " + String(v) + " wurde installiert.", true);
  } else {
    sendeMeldung("Update fehlgeschlagen", otaStatus, false);
  }
}
