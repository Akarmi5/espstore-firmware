# espstore-firmware

Az [ESPSTORE](https://espstore.hu) kitjeinek gyári ESPHome firmware-je. Telepítés böngészőből a csomag oldalán
(„Telepítés a lapra” gomb, Chrome vagy Edge), utána a Home Assistant magától megtalálja az eszközt.

| Kit | Forrás | Manifest |
|---|---|---|
| Viharjelző | [`viharjelzo/viharjelzo.yaml`](viharjelzo/viharjelzo.yaml) | https://akarmi5.github.io/espstore-firmware/viharjelzo/manifest.json |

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
