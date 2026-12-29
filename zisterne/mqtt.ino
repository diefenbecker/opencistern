//**********************************************
// MQTT
//**********************************************

// Messwert senden, ungültige Werte (NAN) und leere Topics überspringen
void mqttWert(PubSubClient& client, const char* name, const char* topic, float wert) {
  if (isnan(wert) || strlen(topic) == 0) return;
  bool ok = client.publish(topic, String(wert).c_str(), true);
  Serial.printf("%s %s: %s\n", name, ok ? "gesendet" : "fehlgeschlagen", String(wert).c_str());
}

void mqtt_api() {
  currentMillisMQTT = millis();
  if (currentMillisMQTT - startMillisMQTT >= (cfg.data_mqtt_intervall * 1000)) {
    startMillisMQTT = currentMillisMQTT;
    
    String clientName;
    clientName += "esp8266-";
    clientName += macAdresse;
    
    Serial.print("Client-Name: ");
    Serial.println(clientName);

    Serial.print("MQTT-Broker Server: ");
    Serial.println(cfg.data_mqtt_server);

    int mqtt_port=0;
    //schauen ob MQTT-Port gesetzt wurde und ggf. nutzen
    if (cfg.data_mqtt_port!=0) {
      mqtt_port=cfg.data_mqtt_port;      
      Serial.print("MQTT-Broker Port: ");
      Serial.println(cfg.data_mqtt_port);
    } else {
      mqtt_port=1883;      
      Serial.print("MQTT-Broker Port nicht definiert Nutze Standardport 1883 ");
      Serial.println(cfg.data_mqtt_port);
    }

    
    PubSubClient client(cfg.data_mqtt_server, mqtt_port, callback, wifiClient);
    wifiClient.setTimeout(2000);  // nicht erreichbarer Broker: nach 2 statt 5 s aufgeben
    client.setSocketTimeout(3);   // Antwort des Brokers: höchstens 3 statt 15 s warten
    client.setBufferSize(900);   // für die Anmeldung bei Home Assistant (Standard sind 256 Bytes)
    //client.setServer(cfg.data_mqtt_server, 1883);

    //if (client.connect((char*) clientName.c_str())) {
    if (client.connect((char*) clientName.c_str(), cfg.data_mqtt_benutzer, cfg.data_mqtt_passwort)) {
      Serial.println("Verbunden zu MQTT-Broker");

      //Bei Home Assistant anmelden (nur wenn fällig)
      haAnmelden(client);
      
      //Fuellstand senden
      Serial.print("Topic fuer Fuellstand ist: ");
      Serial.println(cfg.data_mqtt_topic);

      // Als String: der alte char[3]-Puffer war für "100" oder negative Werte zu klein
      String fuellstand_text = String((int)roundf(fuellstand));
      
      if (client.publish(cfg.data_mqtt_topic, fuellstand_text.c_str(), true)) {
        Serial.print("Publish erfolgreich: ");
        Serial.println(fuellstand_text);
      }
      else {
        Serial.println("Publish fehlgeschlagen");
      }

      //Abstand senden
      Serial.print("Topic fuer Abstand ist: ");
      Serial.println(cfg.data_mqtt_abstand_topic);

      String abstand_text = String(abstand);
      
      if (client.publish(cfg.data_mqtt_abstand_topic, abstand_text.c_str(), true)) {
        Serial.print("Publish erfolgreich: ");
        Serial.println(abstand_text);
      }
      else {
        Serial.println("Publish fehlgeschlagen");
      }

      //Fuellstand in Liter senden
      if (cfg.data_anzeige_liter_check==1) {
        Serial.print("Topic fuer Liter ist: ");
        Serial.println(cfg.data_mqtt_liter_topic);
        if (client.publish(cfg.data_mqtt_liter_topic, String(volumen).c_str(), true)) {
          Serial.print("Publish erfolgreich: ");
          Serial.println(volumen);
        }
        else {
          Serial.println("Publish fehlgeschlagen");
        }
      } 

      //Temperatur senden
      if (cfg.data_temperatur_enable == 1) {
        mqttWert(client, "Temperatur", cfg.data_mqtt_temperature_topic, temperature);
        if (tempHatFeuchte()) mqttWert(client, "Luftfeuchtigkeit", cfg.data_mqtt_humidity_topic, humidity);
        if (tempHatDruck())   mqttWert(client, "Luftdruck", cfg.data_mqtt_pressure_topic, pressure);
      }
      client.disconnect();   // Verbindung sauber beenden
    }
    else {
      Serial.println("Verbindung zum MQTT-Broker fehlgeschlagen");
    }
  }
}
