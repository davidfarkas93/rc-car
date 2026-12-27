# Arduino ctags javítása Apple Silicon gépen

A `bad CPU type in executable` hibát az okozta, hogy az Arduino által telepített `ctags` csak x86_64 bináris volt, a gép pedig ARM64. Az RC-autó forráskódját emiatt nem kellett megváltoztatni.

Az Arduino saját ctags-forrásából natív ARM64-változat készült, a modern macOS fejlécekhez szükséges [PR #24 javítással](https://github.com/arduino/ctags/pull/24). Ez a módosítás a fordítást akadályozó attribútummakrók átnevezése; a PR a telepítéskor még nyitott volt.

- Forráscommit: `dcab6235e7dbccb56fb80728bf57781f4248bbcb`.
- Letöltés: `https://codeload.github.com/arduino/ctags/tar.gz/refs/pull/24/head`.
- A letöltött archívum commitazonosítója ellenőrizve: ugyanaz a fenti SHA.
- Archívum SHA256: `f17a41c0a914d6972bad5b9c7b19b632b4596443e5a45966b86d39ebb5cfb716`.
- Fordítás: `./configure CFLAGS='-O2 -arch arm64' LDFLAGS='-arch arm64'`, majd `make -j4`.
- Telepített fájl: `/Users/davidfarkas/Library/Arduino15/packages/builtin/tools/ctags/5.8-arduino11/ctags`.
- Telepített ARM64 bináris SHA256: `6d4e82fc872e77df87f9cc088836d9032ad81d2bb2dc7c931fcc86453fb4e2d3`.
- Eredeti Intel-fájl mentése: ugyanebben a mappában `ctags.x86_64.backup-20261021T201153Z`.
- További telepítési adatok: ugyanebben a mappában `ctags-arm64-build-info.json`.

A ténylegesen telepített segédprogrammal az RC-autó programjának normál ESP32-fordítása sikerült, minden korábbi `--build-property` kerülőkapcsoló nélkül. Külön próbaprogram is lefordult, amely két függvényt a definíciójuk előtt hív meg: az automatikus prototípus-generálás működik.

A javítás az Arduino IDE által is használt fájlt cseréli. Egy későbbi eszköz-újratelepítés felülírhatja ezt a változatot. Az eredeti fájl a fent megadott mentésből visszamásolható; ez azonban visszaállítaná az Intel-bináris indulási hibáját ezen a gépen.

Hivatalos háttér: [Arduino – bad CPU type in executable](https://support.arduino.cc/hc/en-us/articles/7765785712156-Error-bad-CPU-type-in-executable-on-macOS).
