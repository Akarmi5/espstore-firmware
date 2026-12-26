"""Kitenként egy közös ESP Web Tools manifest a lapváltozatokból.

Bemenet: <site>/<kit>/<lap>/manifest.json (az esphome/build-action kimenete, egy builddel).
Kimenet: <site>/<kit>/manifest.json, benne minden lap buildje, a fájlútvonalak <lap>/ előtaggal,
         a végén ?v=<verzió> (új kiadás = új URL, régi gyorsítótárazott .bin nem jöhet vissza).
A lapok saját manifestje is megmarad (<kit>/<lap>/manifest.json), ugyanígy ?v= végződéssel.
Hiba (kilépés 1-gyel), ha egy kit lapjainak verziója eltér, vagy két lap ugyanazt a chipcsaládot adja.
"""
import json
import os
import sys

site, kitek_fajl = sys.argv[1], sys.argv[2]
kitek = json.load(open(kitek_fajl, encoding='utf-8'))
hiba = False

for kit, adat in kitek.items():
    mappa = os.path.join(site, kit)
    if not os.path.isdir(mappa):
        print(f'HIBA: {kit}: nincs lefordított változat')
        hiba = True
        continue
    buildek, verziok, csaladok = [], set(), set()
    for lap in sorted(os.listdir(mappa)):
        mf = os.path.join(mappa, lap, 'manifest.json')
        if not os.path.isfile(mf):
            continue
        m = json.load(open(mf, encoding='utf-8'))
        v = m['version']
        verziok.add(v)
        sajat = []
        for b in m['builds']:
            if b['chipFamily'] in csaladok:
                print(f'HIBA: {kit}: a {b["chipFamily"]} kétszer szerepel')
                hiba = True
            csaladok.add(b['chipFamily'])
            for p in b['parts']:
                p['path'] = f'{p["path"]}?v={v}'
            b['ota']['path'] = f'{b["ota"]["path"]}?v={v}'
            sajat.append(json.loads(json.dumps(b)))
            # A közös manifestben a lap mappájából kell nézni
            for p in b['parts']:
                p['path'] = f'{lap}/{p["path"]}'
            b['ota']['path'] = f'{lap}/{b["ota"]["path"]}'
            buildek.append(b)
        m['builds'] = sajat
        m['name'] = f'{adat["nev"]} ({lap})'
        json.dump(m, open(mf, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    if len(verziok) != 1:
        print(f'HIBA: {kit}: eltérő verziók: {sorted(verziok)}')
        hiba = True
        continue
    kozos = {
        'name': adat['nev'],
        'version': verziok.pop(),
        'home_assistant_domain': 'esphome',
        # Szűz lapnál a teljes törlés felesleges, de választható legyen
        'new_install_prompt_erase': True,
        'builds': buildek,
    }
    json.dump(kozos, open(os.path.join(mappa, 'manifest.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print(f'{kit}: {kozos["version"]}, lapok: {", ".join(b["chipFamily"] for b in buildek)}')

sys.exit(1 if hiba else 0)
