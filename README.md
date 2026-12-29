# OpenCistern

Checks the level of your cistern using an ESP8266 and one of several distance sensors (ultrasonic or laser/ToF). Different cistern shapes (standing or lying cylinder, cuboid, by floor area or by maximum volume) are supported for calculating the volume.

The sensor has its own web page and works without any home automation. It can also send its values via MQTT, with auto-discovery for **Home Assistant**, or via HTTP to your own interface. Optionally, www.bubux.de prepares a graph of the last 30 days.

<p>
  <img src="screenshots/startseite.PNG" alt="Overview page" width="560">
  <img src="screenshots/mobile.PNG" alt="Overview on a phone in dark mode" width="240">
</p>

The web interface is in German. The screenshots show sample data.

## New in version 1037

- Pressure sensor (submersible probe) on an ADS1115 for measuring the water level
- BMP280 as an additional temperature and air pressure sensor
- Air pressure can be converted to sea level

Thanks to [addi-daddi](https://github.com/addi-daddi), who contributed these ideas in pull request #7.

## New in version 1036

- New web interface, also for phones and with a dark mode
- Home Assistant auto-discovery via MQTT
- DS18B20 and BME280 as additional temperature sensors, air pressure with the BME280
- Firmware upload in the browser and update search on the server
- The push button for the display no longer misses short presses
- Pushover support has been removed

Existing settings are kept when updating from version 1031.

## Supported hardware

| Type | Models |
|---|---|
| Board | NodeMCU, Wemos D1 mini (ESP8266) |
| Distance sensor | HC-SR04, VL53L0X, VL53L1X |
| Pressure sensor (instead of a distance sensor) | submersible probe with voltage output on an ADS1115 |
| Temperature sensor (optional) | DHT22, DS18B20, BME280, BMP280 |
| Display (optional) | LCD 1602, LCD 1604/2004, OLED SSD1306/SH1106 |
| Other (optional) | push button for the display, relay module |

## Wiring

![Wiring diagram](wiring.PNG)

- **HC-SR04:** its ECHO pin delivers 5 V, but the ESP8266 tolerates only 3.3 V. Use the voltage divider shown.
- **BME280 with HC-SR04:** connect the BME280 to D6/D7, because the HC-SR04 uses D1/D2.
- **BMP280:** wired like the BME280.
- **LCD on 5 V:** its I²C adapter pulls the bus up to 5 V, hence the level shifter.
- **Push button:** do not hold it while powering on, otherwise the ESP8266 will not start.
- **Relay:** the module must switch on a HIGH signal. Have mains voltage connected by a qualified electrician.

### Pressure sensor

Not shown in the diagram. Connect the ADS1115 to D1 (SCL) and D2 (SDA), address 0x48, and the probe signal to A0.

The voltage at A0 must never exceed the supply voltage of the ADS1115. If the ADS1115 runs on 5 V, its I²C lines need a level shifter to the 3.3 V of the ESP8266. If it runs on 3.3 V, a probe with a higher output voltage needs a voltage divider.

Three values on the configuration page describe the probe: the voltage without water, the voltage at the end of the measuring range, and the range in cm. The measured voltage is shown under *Technische Daten*, which helps with calibration. Measure both mounting distances from the upper edge of the cistern.

## Installation

1. In the Arduino IDE, install the ESP8266 core and the libraries listed below.
2. Open `zisterne/zisterne.ino`, select your board and upload.

Precompiled versions, if available, can be found under [Releases](https://github.com/diefenbecker/opencistern/releases).

## Start-up

1. If the sensor cannot connect to a Wi-Fi network, as on the first start, it opens the access point **WLAN-OpenCistern**. Connect to it with your phone.
2. Open http://192.168.4.1 in the browser. The configuration page appears.
3. Enter the name and password of your home Wi-Fi and save. The other settings can be made later.
4. The sensor restarts and connects to your home Wi-Fi. You can find its IP address in your router.

If the access point is still visible, the connection failed. Repeat the steps above.

The web page has no login, so keep the device on your home network and do not expose it to the internet.

## Configuration

![Distance sensor](screenshots/konfig1.PNG)

![Cistern shape](screenshots/konfig2.PNG)

![Temperature sensor](screenshots/konfig3.PNG)

## MQTT and Home Assistant

![MQTT configuration](screenshots/mqtt.PNG)

With *In Home Assistant automatisch anlegen* switched on (default), the sensor appears in Home Assistant by itself. The MQTT integration must be set up there with the same broker. Every value that has a topic is created.

## Updates

A new firmware file can be uploaded on the configuration page. Optionally, the sensor checks www.bubux.de every hour and **installs newer versions automatically**. This is off by default.

## JSON

The values are also available as JSON under `/json`, for example http://192.168.178.50/json:

```json
{"Sensor":"OpenCistern","IP":"192.168.178.50","Fuellstand":"72.40","Abstand":"69","Liter":"3396.00","Temperatur":"8.30","Luftfeuchtigkeit":"81.00","Luftdruck":"1016.40","Relaisausgang":"0"}
```

## Own API

The sensor can call a URL of your own at regular intervals. The placeholders `_abstand` and `_fuellstand` are replaced by the distance and the level, for example:

`http://server:port/path_to_own_api?abs=_abstand&hoehe=_fuellstand`

## bubux API

With the Web-API switched on, the level, MAC address, local IP and firmware version are sent to www.bubux.de, where a graph of the last 30 days is prepared. The web page of the sensor links to it. No home automation is necessary.

![Statistics](screenshots/stats.PNG)

## Switchable output

Output D4 can be switched depending on a configurable minimum and maximum level, for example to control a pump via a relay.

![Relay output](screenshots/relais.PNG)

## Libraries

- [ESP8266 core for Arduino](https://github.com/esp8266/Arduino) (built with 3.1.2)
- [Arduino-LiquidCrystal-I2C-library](https://github.com/fdebrabander/Arduino-LiquidCrystal-I2C-library)
- [ss_oled](https://github.com/bitbank2/ss_oled) and [BitBang_I2C](https://github.com/bitbank2/BitBang_I2C)
- [PubSubClient](https://pubsubclient.knolleary.net/)
- [SimpleTimer](https://github.com/kiryanenko/SimpleTimer)
- [DHT sensor library](https://github.com/adafruit/DHT-sensor-library)
- [OneWire](https://github.com/PaulStoffregen/OneWire) and [DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library)
- [Adafruit BME280 Library](https://github.com/adafruit/Adafruit_BME280_Library) and [Adafruit BMP280 Library](https://github.com/adafruit/Adafruit_BMP280_Library), with Adafruit BusIO and Adafruit Unified Sensor
- [VL53L0X](https://github.com/pololu/vl53l0x-arduino) (Pololu)
- [SparkFun VL53L1X](https://github.com/sparkfun/SparkFun_VL53L1X_Arduino_Library)

All libraries are required, even if you use only some of the sensors.

## Mounting

Since the installation depends on the cistern, I won't say much about it. I packed the sensor into a surface-mounted box from the DIY store and "potted" it with hot glue. Resin would probably have been better, but the sensor has worked perfectly so far. It hangs downwards on a board in the cistern. The NodeMCU is connected with a cable about 6 m long and is housed in a small storage room.

![Mounting 1](screenshots/einbau1.PNG)
![Mounting 2](screenshots/einbau2.PNG)
![Mounting 3](screenshots/einbau3.PNG)

## More information

Several articles about the project (in German) can be found on [blog.bubux.de](http://blog.bubux.de/fuellstandmessung-der-zisterne-mittels-esp8266-nodemcu-und-ultraschallsensor/).

## Donation

To support this project, feel free to make a small donation. The donations go to the foundation "Bärenherz" in Wiesbaden (https://www.baerenherz.de/de/).

[![Donate](https://www.paypalobjects.com/en_US/i/btn/btn_donateCC_LG.gif)](https://www.paypal.com/donate/?hosted_button_id=2GUA7DMLQRAUY)

## License

[GPL-3.0](LICENSE.md)
