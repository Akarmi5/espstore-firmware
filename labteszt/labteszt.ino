/*
 * ESPSTORE laptesztelő firmware (bolti készlet bevizsgálása)
 * ---------------------------------------------------------
 * Az espstore.hu admin „🔬 Laptesztelő” oldala rakja fel böngészőből, majd a soros portról olvassa az eredményt.
 * Egy forrás, négy lapra (a fordításkor a cél dönt):
 *   - ESP-WROOM-32 30 tűs (CH340)      → esp32
 *   - ESP32-S3 N16R8 (YD, CH343, „COM” USB-C) → esp32s3
 *   - ESP32-C3 SuperMini (natív USB)   → esp32c3
 *   - NodeMCU v3 ESP8266 (CH340)       → esp8266
 *
 * Mit mér:
 *   - chip típus, revízió, magok, MHz, MAC
 *   - valós flash méret (a chipből, nem a képfájl fejlécéből), PSRAM méret
 *   - Wi-Fi szkennelés: hány hálózatot lát, mi a legerősebb jel (antenna / rádió él-e)
 *   - GPIO-hurok: a lábpárokat jumperrel össze kell kötni, mindkét irányban, mindkét szinten, beragadásra is
 *   - LED: folyamatosan villog, az oldalon kell jóváhagyni
 *
 * Kimenet: 115200 baud, 2 másodpercenként egy sor:  ESPTESZT {json}
 * Az „r” karakterre (soros porton) újrafuttatja a GPIO- és Wi-Fi-tesztet (pl. jumper-javítás után).
 * Folyamatos ismétlés: így nem számít, mikor nyitja meg az oldal a portot (a C3 USB-je reset után újracsatlakozik).
 */

#define TESZT_VERZIO "1.0.0"

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
#else
  #include <WiFi.h>
  #include <esp_flash.h>
  #include <esp_mac.h>
#endif

// ---------------------------------------------------------------------------
// Lapfüggő beállítások
// ---------------------------------------------------------------------------
struct LabPar { uint8_t a, b; };

#if defined(ESP8266)
  // NodeMCU v3: D1–D2 (GPIO5–4), D5–D6 (GPIO14–12). Kimarad: 0, 2, 15 (strapping), 16 (nincs felhúzó), 1/3 (UART), 13 (pár nélkül)
  static const char *LAP = "NodeMCU v3 ESP8266";
  static const LabPar PAROK[] = { {5, 4}, {14, 12} };
  static const int LED_PIN = 2;          // a modul kék LED-je, fordított logika
  static const bool LED_FORDITOTT = true;
  static const bool LED_RGB = false;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  // YD-ESP32-S3 N16R8. Kimarad: 0, 3, 45, 46 (strapping), 19/20 (USB), 26–37 (flash + oktális PSRAM!), 43/44 (UART0), 38 és 48 (RGB LED)
  static const char *LAP = "ESP32-S3 N16R8";
  static const LabPar PAROK[] = { {1, 2}, {4, 5}, {6, 7}, {8, 9}, {10, 11}, {12, 13}, {14, 21}, {15, 16}, {17, 18}, {39, 40}, {41, 42} };
  static const int LED_PIN = 48;         // WS2812 RGB LED
  static const bool LED_FORDITOTT = false;
  static const bool LED_RGB = true;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  // C3 SuperMini. Kimarad: 2, 8, 9 (strapping; a 8-on a LED, a 9 a BOOT gomb), 18/19 (USB)
  static const char *LAP = "ESP32-C3 SuperMini";
  static const LabPar PAROK[] = { {0, 1}, {3, 4}, {5, 6}, {7, 10}, {20, 21} };
  static const int LED_PIN = 8;          // kék LED, fordított logika
  static const bool LED_FORDITOTT = true;
  static const bool LED_RGB = false;
#else
  // ESP-WROOM-32 30 tűs. Kimarad: 0, 2, 12, 15 (strapping; a 2-n a LED), 1/3 (UART), 6–11 (flash), 34–39 (csak bemenet, nincs felhúzó)
  static const char *LAP = "ESP-WROOM-32 30 tűs";
  static const LabPar PAROK[] = { {32, 33}, {25, 26}, {27, 14}, {23, 22}, {21, 19}, {18, 5}, {17, 16}, {13, 4} };
  static const int LED_PIN = 2;          // kék LED
  static const bool LED_FORDITOTT = false;
  static const bool LED_RGB = false;
#endif

static const size_t PAR_DB = sizeof(PAROK) / sizeof(PAROK[0]);

// ---------------------------------------------------------------------------
// Eredmények
// ---------------------------------------------------------------------------
static String gpioJson;     // [{"a":32,"b":33,"ok":true,"hiba":""},...]
static bool gpioOk = false;
static int wifiDb = -1;
static int wifiLegjobb = -127;
static String wifiNev;      // a legerősebb hálózat neve (csak tájékoztató)
static String alapJson;     // chip, flash, psram, mac
static uint32_t futasSzam = 0;

// ---------------------------------------------------------------------------
// GPIO-hurokteszt egy irányban: drv hajt, rd olvas
// ---------------------------------------------------------------------------
static bool iranyTeszt(uint8_t drv, uint8_t rd, String &hiba)
{
  // 1) Kapcsolat: olvasó felhúzva, hajtó alacsony → 0 kell (szakadt jumper / halott láb esetén 1 marad)
  pinMode(rd, INPUT_PULLUP);
  pinMode(drv, OUTPUT);
  digitalWrite(drv, LOW);
  delay(3);
  if (digitalRead(rd) != LOW) { hiba = "nincs kapcsolat (jumper? forrasztás?)"; return false; }

  // 2) Magas szint átmegy-e
  digitalWrite(drv, HIGH);
  delay(3);
  if (digitalRead(rd) != HIGH) { hiba = "nem megy át a magas szint"; return false; }

#if !defined(ESP8266)
  // 3) Lehúzott olvasóval is (ESP32-n van belső lehúzó): így a magas szint tényleg a hajtótól jön
  pinMode(rd, INPUT_PULLDOWN);
  digitalWrite(drv, HIGH);
  delay(3);
  if (digitalRead(rd) != HIGH) { hiba = "magas szint nem jön át (lehúzóval)"; return false; }
  digitalWrite(drv, LOW);
  delay(3);
  if (digitalRead(rd) != LOW) { hiba = "alacsony szint nem jön át (lehúzóval)"; return false; }

  // 4) Beragadás 3,3 V-ra: hajtó elengedve, olvasó lehúzva → 0 kell
  pinMode(drv, INPUT);
  delay(3);
  if (digitalRead(rd) != LOW) { hiba = "magasra ragadt (zárlat 3,3 V felé?)"; return false; }
#endif

  // 5) Beragadás GND-re: hajtó elengedve, olvasó felhúzva → 1 kell
  pinMode(drv, INPUT);
  pinMode(rd, INPUT_PULLUP);
  delay(3);
  if (digitalRead(rd) != HIGH) { hiba = "alacsonyra ragadt (zárlat GND felé?)"; return false; }

  return true;
}

static void gpioTeszt()
{
  gpioOk = true;
  gpioJson = "[";
  for (size_t i = 0; i < PAR_DB; i++) {
    const LabPar &p = PAROK[i];
    String hiba;
    bool ok = iranyTeszt(p.a, p.b, hiba);
    if (ok) {
      ok = iranyTeszt(p.b, p.a, hiba);
      if (!ok) hiba = String("visszafelé: ") + hiba;
    }
    // Teszt után mindkét láb bemenet, hogy ne hajtsanak egymás ellen
    pinMode(p.a, INPUT);
    pinMode(p.b, INPUT);
    if (!ok) gpioOk = false;
    if (i) gpioJson += ",";
    gpioJson += "{\"a\":" + String(p.a) + ",\"b\":" + String(p.b) + ",\"ok\":" + (ok ? "true" : "false") +
                ",\"hiba\":\"" + hiba + "\"}";
  }
  gpioJson += "]";
}

// ---------------------------------------------------------------------------
// Wi-Fi szkennelés (csatlakozás nincs, jelszó nem kell)
// ---------------------------------------------------------------------------
static String jsonSzoveg(const String &s)
{
  String k;
  for (size_t i = 0; i < s.length() && k.length() < 40; i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { k += '\\'; k += c; }
    else if ((uint8_t)c >= 0x20) k += c;
  }
  return k;
}

static void wifiTeszt()
{
  WiFi.mode(WIFI_STA);
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  // C3 SuperMini: csökkentett adóteljesítmény (a nyákantenna mellett teljes teljesítménnyel instabil)
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  WiFi.disconnect();
  delay(100);
  int n = WiFi.scanNetworks();
  wifiDb = n < 0 ? 0 : n;
  wifiLegjobb = -127;
  wifiNev = "";
  for (int i = 0; i < n; i++) {
    if (WiFi.RSSI(i) > wifiLegjobb) {
      wifiLegjobb = WiFi.RSSI(i);
      wifiNev = WiFi.SSID(i);
    }
  }
  WiFi.scanDelete();
}

// ---------------------------------------------------------------------------
// Alapadatok: chip, flash, PSRAM, MAC
// ---------------------------------------------------------------------------
static void alapAdatok()
{
  WiFi.mode(WIFI_STA);   // a MAC-hez
  String mac = WiFi.macAddress();
#if defined(ESP8266)
  String chip = "ESP8266";
  int rev = 0, magok = 1;
  uint32_t flash = ESP.getFlashChipRealSize();
  uint32_t psram = 0;
#else
  String chip = ESP.getChipModel();
  int rev = ESP.getChipRevision();
  int magok = ESP.getChipCores();
  uint32_t flash = 0;
  if (esp_flash_get_physical_size(NULL, &flash) != ESP_OK) flash = ESP.getFlashChipSize();
  uint32_t psram = ESP.getPsramSize();
#endif
  alapJson = "\"v\":\"" TESZT_VERZIO "\",\"lap\":\"" + String(LAP) + "\",\"chip\":\"" + chip + "\",\"rev\":" + String(rev) +
             ",\"magok\":" + String(magok) + ",\"mhz\":" + String(ESP.getCpuFreqMHz()) + ",\"mac\":\"" + mac +
             "\",\"flash\":" + String(flash) + ",\"psram\":" + String(psram) + ",\"led\":" + String(LED_PIN);
}

static void tesztFuttatas()
{
  futasSzam++;
  gpioTeszt();
  wifiTeszt();
}

static void eredmenyKiiras()
{
  String sor = "ESPTESZT {" + alapJson + ",\"futas\":" + String(futasSzam) + ",\"wifi_db\":" + String(wifiDb) +
               ",\"wifi_rssi\":" + String(wifiLegjobb) + ",\"wifi_nev\":\"" + jsonSzoveg(wifiNev) + "\",\"gpio_ok\":" +
               (gpioOk ? "true" : "false") + ",\"gpio\":" + gpioJson + "}";
  Serial.println(sor);
}

// ---------------------------------------------------------------------------
// LED
// ---------------------------------------------------------------------------
static void ledAllit(bool be)
{
#if !defined(ESP8266)
  if (LED_RGB) {
  #if ESP_ARDUINO_VERSION_MAJOR >= 3
    rgbLedWrite(LED_PIN, be ? 0 : 0, be ? 40 : 0, be ? 0 : 0);   // zöld, visszafogott fényerő
  #else
    neopixelWrite(LED_PIN, 0, be ? 40 : 0, 0);
  #endif
    return;
  }
#endif
  digitalWrite(LED_PIN, (be ^ LED_FORDITOTT) ? HIGH : LOW);
}

void setup()
{
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32C3) && ARDUINO_USB_CDC_ON_BOOT
  // Natív USB: ha nincs nyitva a port, ne várakozzon a kiírásnál
  Serial.setTxTimeoutMs(0);
#endif
  delay(500);
  if (!LED_RGB) pinMode(LED_PIN, OUTPUT);
  ledAllit(false);

  alapAdatok();
  tesztFuttatas();
}

void loop()
{
  static uint32_t utolsoKiiras = 0;
  static uint32_t utolsoVillogas = 0;
  static bool led = false;

  // LED: fél másodpercenként vált
  if (millis() - utolsoVillogas >= 500) {
    utolsoVillogas = millis();
    led = !led;
    ledAllit(led);
  }

  // Újrafuttatás kérésre
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') {
      tesztFuttatas();
      utolsoKiiras = 0;
    }
  }

  if (utolsoKiiras == 0 || millis() - utolsoKiiras >= 2000) {
    utolsoKiiras = millis();
    eredmenyKiiras();
  }
  delay(10);
}
