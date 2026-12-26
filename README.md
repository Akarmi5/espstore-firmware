# espstore-firmware

Az [ESPSTORE](https://espstore.hu) kitjeinek gyári ESPHome firmware-je. Telepítés böngészőből a csomag oldalán
(„Telepítés a lapra” gomb, Chrome vagy Edge), utána a Home Assistant magától megtalálja az eszközt.

| Kit | Forrás | Manifest |
|---|---|---|
| Viharjelző | [`viharjelzo/viharjelzo.yaml`](viharjelzo/viharjelzo.yaml) | https://akarmi5.github.io/espstore-firmware/viharjelzo/manifest.json |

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

1. Módosítsd a YAML-t, és emeld a `project: version` értékét.
2. **Meglévő entitás nevét ne változtasd** – a felhasználók automatizmusai eltörnének.
3. PR → merge → kb. 4 perc múlva kint van, a lapok a következő ellenőrzéskor jelzik.

## Saját ESPHome-ba

A YAML-ok szabadon megnézhetők, és a saját ESPHome Builderedbe is átveheted őket (adopt). Jelszót, kulcsot nem
tartalmaznak: a Wi-Fi-t a telepítéskor adod meg.
