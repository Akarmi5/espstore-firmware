# espstore-firmware

Az [ESPSTORE](https://espstore.hu) kitjeihez készült nyílt forrású ESPHome-mintafirmware (ingyenes, a füzetek kódjára épül). Telepítés böngészőből a csomag oldalán
(„Telepítés a lapra” gomb, Chrome vagy Edge), utána a Home Assistant magától megtalálja az eszközt.

Minden kit a bolt mind a négy lapjára elkészül (ahol a hardver engedi), egy közös manifestben: a telepítő, az espstore.hu
Laptesztelője és a lapok frissítés-figyelése is a lap chipje (chipFamily) alapján választ.

| Kit | Lapok | Forrás | Manifest |
|---|---|---|---|
| Viharjelző | ESP32, S3, C3, ESP8266 | [`viharjelzo/`](viharjelzo/) | https://akarmi5.github.io/espstore-firmware/viharjelzo/manifest.json |
| Hello Itt Vagyok! (pultfény) | ESP32, S3, C3, ESP8266* | [`ittvagyok/`](ittvagyok/) | https://akarmi5.github.io/espstore-firmware/ittvagyok/manifest.json |
| Kezdőcsomag (bemutató) | ESP32, S3, C3, ESP8266 | [`kezdo/`](kezdo/) | https://akarmi5.github.io/espstore-firmware/kezdo/manifest.json |
| Helló Idő! | ESP32, S3, C3, ESP8266 | [`helloido/`](helloido/) | https://akarmi5.github.io/espstore-firmware/helloido/manifest.json |
| Helló Ház (Jarvis) | csak S3 | [`hellohaz/`](hellohaz/) | https://akarmi5.github.io/espstore-firmware/hellohaz/manifest.json |

\* ESP8266-on a radar a D7/D8-ra kerül (hardveres UART, áthelyezve), napló és Improv nélkül – lásd a fájl fejlécét.

Felépítés: `kozos/alap.yaml` (név, API, OTA, frissítés-figyelés, hozzáférési pont) → `<kit>/kozos.yaml` (a kit logikája,
a lábak substitutionként) → `<kit>/<lap>.yaml` (lap, lábak, lapfüggő részek). A kitek neve és kiadási megjegyzése: `kitek.json`.

## Laptesztelő (bolti használatra)

[`labteszt/labteszt.ino`](labteszt/labteszt.ino): Arduino tesztfirmware a bolt lapjaihoz (ESP-WROOM-32 30 tűs,
ESP32-S3 N16R8, ESP32-C3 SuperMini, NodeMCU v3 ESP8266). Chipadat, valós flash- és PSRAM-méret, Wi-Fi szkennelés,
GPIO-hurokteszt (jumperekkel összekötött lábpárok) és villogó LED; az eredményt 2 másodpercenként kiírja a soros portra
(`ESPTESZT {json}`, 115200 baud). Az espstore.hu admin „🔬 Laptesztelő” oldala írja fel és értékeli ki.
Képek: `https://akarmi5.github.io/espstore-firmware/labteszt/<esp32|esp32s3|esp32c3|esp8266>.bin`, leíró: `labteszt/info.json`.

## Hogyan működik

- Minden `main`-re kerülő módosításnál a GitHub Actions ([`build.yml`](.github/workflows/build.yml)) lefordítja a kiteket
  (`esphome/build-action`), és a kész `manifest.json` + `.bin` fájlokat a GitHub Pages-re teszi.
- Az espstore.hu telepítő gombja (ESP Web Tools) innen tölti le a firmware-t.
- A lapokon futó `update: platform: http_request` 6 óránként és minden Wi-Fi-csatlakozás után fél perccel megnézi a
  manifestet; újabb verziónál a Home Assistantban „Frissítés elérhető” jelenik meg. Telepíteni csak a tulajdonos tudja.

## Új kiadás

1. Módosítsd a YAML-t, emeld a `verzio` értékét a kit `kozos.yaml`-jában, és írd át a megjegyzést a `kitek.json`-ban.
2. **Meglévő entitás nevét ne változtasd** – a felhasználók automatizmusai eltörnének.
3. PR → merge → kb. 4 perc múlva kint van, a lapok a következő ellenőrzéskor jelzik.

## Saját ESPHome-ba

A YAML-ok szabadon megnézhetők, és a saját ESPHome Builderedbe is átveheted őket (adopt). Jelszót, kulcsot nem
tartalmaznak: a Wi-Fi-t a telepítéskor adod meg.
