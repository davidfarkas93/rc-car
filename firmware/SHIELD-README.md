# RC autó · SHIELD P2920 · shield-web-v10-battery

Nyisd meg a `rc_car_shield/rc_car_shield.ino` fájlt az összes mellette lévő `.h` fájllal. Az önálló `rc_car_serial` próbaprogram külön megmarad. A v6 RB nélküli vezetését a felhasználó kipróbálta: az autó jól vezethető és füvön is működik. A v9 hardveres fékpróbája még hátravan.

A v9 az LB-t is fékgombként kezeli az RB mellett. A fékerő, mentett beállítások és a hardveres fékezés változatlanok; az LB külön bemenetként a webes és soros diagnosztikában is látszik.

A v10 külön GPIO34/ADC1 akkufeszültség-méréssel bővül. Részletek, kapcsolás, kalibráció és NiMH-becslés: [BATTERY-README.md](BATTERY-README.md). A motor- és gamepad-modulok változatlanok.

## Feltöltés és Wi-Fi

- Board: **ESP32 + Bluepad32 4.1.0 → ESP32 Dev Module**. Nem a külön Espressif 3.x boardcsomag.
- Partition Scheme: a jelenlegi **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**. Két, egyenként 1 310 720 bájtos alkalmazáspartíció. `Huge APP / No OTA` nem megfelelő.
- Wi-Fi: **2,4 GHz**, `WebConfig.local.h`: `kSsid`, `kWifiPassword`, valamint külön `kWebPassword` (12–128 karakter). A gépen meglévő beállítások megmaradtak. ZIP-ből telepítve másold át a `.example` fájlt erre a névre, és töltsd ki. A helyi jelszófájl nincs a forrás-ZIP-ben.
- Web: **http://rc-car.local/** vagy a router/soros monitor által mutatott IP. Felhasználónév **admin**, jelszó a helyi `kWebPassword` értéke.
- A már működő v5/v6 webfelületén töltsd fel a [v10 alkalmazásfájlt](releases/shield-web-v10-battery/rc_car_shield.ino.bin). Az alkalmazás `.ino.bin` fájlja kell, nem merged/bootloader/partitions kép. A bootloadert és partíciós táblát OTA-val nem módosítjuk.
- Web nélküli korábbi firmware esetén az első feltöltés USB-n történik. A szokásos USB/buck tápbekötést tartsd meg.

A meglévő Bluepad32 board index:
`https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json`

Az OTA-binary tartalmazza a fordításkor használt helyi Wi-Fi/web bejelentkezési adatokat; személyes fájl. A forrás-ZIP ezeket nem tartalmazza.

## Vezetés

1. Engedd el az A gombot és a ravaszokat, tedd középre a bal kart.
2. Nyomd meg és engedd el az **A** gombot: élesítés.
3. **RT** előre, **LT** hátra, bal kar X kormányzás. **LB vagy RB nyomva tartva fékez**, vezetéshez nem szükséges.
4. **B**, webes STOP vagy soros `s` leállít és törli az élesítést; utána ismét alaphelyzet + új A kell.

A ravasz elengedése leállítja a hajtást; középre tett kar leállítja a kormánymotort, a rugó visszatéríti a kormányt. Mindkét ravasz egyidejű nyomása nulla hajtást ad. LB vagy RB nyomva tartva felülírja mindkét ravasz hajtásparancsát. Mindkét fékgomb elengedése után 20 ms szabadonfutás elteltével az aktuálisan tartott ravasz újra hajt. Induláskor tartott A nem élesít; előbb el kell engedni.

A P2920 csak változáskor is küldhet adatot: a legutóbbi állapotot tartjuk. Nincs bemeneti csomaghiányra beállított időtúllépés. Bluetooth-kapcsolatbontás felismerésekor mindkét motor leáll és új élesítés kell. A rádiókapcsolat elvesztésének felismerése késhet; a nagy csomagköz önmagában nem hiba. A motorosztály 250 ms-os helyi parancsérvényességét a hurok frissíti; ez nem független hardveres watchdog.

## Weben menthető vezetési beállítások

| Beállítás | Tartomány | Első indulási alapérték |
|---|---|---|
| Előremeneti maximum | 0–100% | 100% |
| Hátrameneti maximum | 0–100% | 100% |
| Kormány induló PWM | 0…kormány maximum | 25% |
| Kormány maximum | 0–100% | 100% |
| Ravasz holtjáték | 0–300 a 0–1023-as bemenetből | 60 |
| Kormány holtjáték | 0–250 a ±512-es bemenetből | 80 |
| LB / RB-fék PWM | 1–100% | 50% |
| Gázgörbe | 0–100 | 0, lineáris |
| Vezetési mód | Finom / Normál / Teljes | Teljes |

**Mentéskor a motorok leállnak, az élesítés törlődik.** A szerver megvárja a nulla kimenetek visszaigazolását, utána ment egy verziózott, ellenőrzőösszeggel ellátott NVS rekordot, majd átadja az új beállítást a vezérlési huroknak. Sikertelen mentésnél az előző beállítás marad. Hibás/hiányzó tárolt rekord esetén alapértékeket használ. Új A szükséges; a mentés önmagában nem indít motort.

A „Gyári szoftverbeállítások kitöltése” gomb csak a mezőket tölti ki; az autóhoz külön Mentés kell. Az alapértékek az ESP32-től jönnek, nincs külön böngészős másolatuk. Első indulási PWM-alapértékek: `ControlConfig.h`; a később mentett webbeállítás elsőbbséget élvez. A motorosztály abszolút határa 100% PWM.

A gázgörbe lineáris és négyzetes karakterisztika keverése: 0-nál a v6 teljes ravasztartományának pontos leképezése marad, 100-nál fél ravasz körül a mód és irány maximumának kb. negyedét adja. A teljes ravasz mindig eléri az adott maximumot. Ez nem időbeli gyorsítási rámpa. A weboldal előnézetet mutat.

### LB / RB-fék

A TA6586 HIGH/HIGH bemenetén mindkét motorkimenet LOW lesz: ez a motor dinamikus fékezése. LOW/LOW szabadonfutás marad. Ehhez nincs átkábelezés, ugyanaz a GPIO25/GPIO26 vezetékpár használatos.

Fékezéskor a két hajtásbemenetre **ugyanaz a hardveres LEDC-csatorna** kerül, ezért a PWM egyszerre vált mindkettőn: 00 (szabadonfutás) és 11 (fék) között. Nem két külön PWM-csatornával közelítjük a fékezőjelet. Átkapcsolás előtt `ledc_stop` azonnal nullára állítja a jeleket, így nem marad egy PWM-periódusnyi véletlen hajtási impulzus. Elengedéskor visszaáll a két külön iránycsatorna, a hajtás előtt 20 ms szünettel.

A fék-PWM weben 1–100% között állítható és menthető; első alapértéke 50%. A százalék a fékezőállapot kitöltése, nem mért fékerő vagy lassulás. A fék nincs a vezetési mód százalékával tovább csökkentve. RT/LT sem tudja felülírni, fékezés közben a kormány tovább működik. Csak élesített, motorengedélyezett állapotban működik; B, STOP, kapcsolatbontás, parancslejárat, beállításmentés és OTA a féket is törli, LOW/LOW-ra állítva a kimeneteket. Nincs automatikus fékezés gázelvételkor.

Az LB és az RB külön-külön is fékez. Ha mindkettő nyomva van, az egyik elengedése nem oldja fel a féket. Mindkettő elengedésekor a tartott gázparancs visszatér; a fékezés nem törli az élesítést. Nem mechanikus rögzítőfék. Az X-es módváltás LB/RB-fékezés közben nem történik meg.

A v7 NVS-rekordját az új firmware beolvassa, a korábbi beállításokhoz 50% fék-PWM alapértéket ad. Mentéskor új, 2-es sémájú `settings2` kulcsot használ; a v7 eredeti `settings` kulcsa megmarad a régebbi firmware-re történő visszaállításhoz. A régebbi firmware így a saját utoljára mentett beállításait látja, nem a v8-ban később módosítottakat.

### Vezetési módok

- **Finom:** az előre/hátra maximum 40%-a.
- **Normál:** a maximum 75%-a.
- **Teljes:** a maximum 100%-a, ez a korábbi vezetési érzet.

A mód a hajtásra hat; a kormány külön beállításait nem skálázza. **X gombbal**, elengedett ravaszok és középen álló kar mellett lehet ciklikusan váltani. Módváltáskor az autó leáll és új A szükséges. Mozgásparancs mellett nem vált, és a nyomva tartott X nem léptet folyamatosan. A csatlakozáskor már nyomott X-et előbb el kell engedni.

A kontrolleres módváltás az aktuális bekapcsolásra szól, nem ír minden gombnyomáskor flash-t. A webes Mentés az ott kiválasztott módot indulási módként is tárolja.

## Diagnosztika

A webfelület 500 ms-onként mutatja a kapcsolatot, X/RT/LT/A/B/RB bemeneteket, élesítést, motorengedélyt, aktív módot, kért és kiadott PWM-et, frissítésszámlálókat, csomagközöket, leghosszabb hurkot, IP-t, jelszintet, szabad memóriát, futási időt és a legutóbbi leállítás okát.

Két grafikon az utolsó kb. 60 másodperc ravasz/kar bemenetét és kiadott hajtás/kormány PWM-jét rajzolja. A minták a böngészőben vannak; újratöltéskor elvesznek. Hálózatkiesésnél „Nincs friss adat” jelenik meg és megszakad a görbe.

Az **autóban tárolt utolsó 96 esemény** CSV-ként letölthető és a lapon is megjelenik. Oszlopok: sorszám, indulás óta eltelt ms, esemény, érték, leállítási ok. Többek közt: indulás, kapcsolat/élesítés változásai, módváltás, mentés, STOP oka, OTA állapot. Ez RAM-gyűrű, újraindításkor törlődik; nem a teljes Bluepad32/UART napló. Töltsd le újraindítás előtt, ha meg szeretnéd őrizni.

A PWM szoftveres kimeneti állapot, nem mért motorerő/sebesség vagy kormányszög. Akkufeszültség: GPIO34 ADC1 a megadott 4:1 osztón keresztül, külön akkumulátorkártyán; motoráram-méréshez továbbra is külön érzékelő kell.

## OTA és visszaállítás

Az OTA és a kézi firmware-visszaállítás leállít, letilt és törli az élesítést. A HTTP-feladat csak a motorhurok által visszaigazolt nulla kimenetek után ír flash-t vagy indít újra. A feltöltés a másik OTA-partícióba történik; megszakadt/érvénytelen feltöltés után újraindításig zárolva marad a motorvezérlés.

A telepített Bluepad32 4.1.0 csomagban **CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE** és **CONFIG_APP_ROLLBACK_ENABLE** engedélyezett. A v8 is felülírja az Arduino `verifyRollbackLater()` hookját, ezért nem lesz feltétel nélkül, már setup előtt jóváhagyva az új firmware.

**Új OTA-firmware indulásakor kb. 30 másodperces folyamatos ellenőrzés fut.** Ezalatt a motorok tiltva vannak. A jóváhagyáshoz PWM-inicializálás, működő hurok/watchdog, és bekonfigurált Wi-Fi esetén csatlakozás + elindult HTTP-kiszolgáló szükséges. A kontrollernek nem kell bekapcsolva lennie. Ha két percen belül nem teljesül a próba, a firmware visszaállítást kér. A loop task az 5 másodperces task watchdogra is feliratkozik, így a lefagyás újraindítást okozhat. A bootloader a még nem jóváhagyott alkalmazás resetje után az előző érvényes képet választja. Jóváhagyás után normál élesítés szükséges.

A webes **Előző firmware visszaállítása** gomb akkor használható, ha az ESP32 szerint van visszaállítható korábbi kép. Új OTA-feltöltés felülírja a másik partíciót; csak egy korábbi verzió tartható meg. A visszaállított régebbi firmware-nek a saját működése és funkciókészlete lesz. Nincs automatikus visszaállítás a már jóváhagyott, később hibásan viselkedő alkalmazásról; a 30 másodperces próba nem bizonyít minden hardverfunkciót.

Ez a csomag saját, rollbackképes bootloaderére épül; más bootloaderrel a korai összeomlás elleni automatikus visszaállítás nem garantált. A v8 által végzett valódi OTA/áramkimaradás/visszaállítás hardveres próbája még nincs meg. A normál újraindítás már jóváhagyott firmware esetén nem jár új 30 másodperces próbával.

HTTP Basic belépés és munkamenet-token védi a módosító kéréseket. Ez helyi hálózatos HTTP, nem TLS-es internetes szolgáltatás; a routeren ne nyiss hozzá internetes portot.

## Soros parancsok és hardver

- `d`: motorok tiltása; `e`: engedélyezés; mindkettő leállít és új A-t kér.
- `s`: STOP és élesítés törlése.
- `i`: eszközazonosító, kapcsolati és időzítési adatok.
- `p`: kapcsolat bontása és ESP32 Bluetooth-párosítások törlése.
- Karakterformátum: 115200 baud, 8N1. A korábbi UART karakterismétlődés oka nem igazolt; a webes diagnosztika nem igényel nyitott soros monitort.

| Motorvezérlő J2 | ESP32 | Funkció |
|---|---|---|
| D0 / D1 | GPIO25 / GPIO26 | Hajtás |
| D2 / D3 | GPIO27 / GPIO14 | Kormány |
| GND | GND | Közös föld |

PWM: 1 kHz, 8 bit. STOP LOW/LOW szabadonfutás, LB/RB-fék közös PWM-ű HIGH/HIGH; irányváltási szünet 20 ms. Rugós, kétvezetékes kormánymű; nincs szög-/végállásmérés vagy időkorlátos kormányimpulzus. USB-s táplálás mellett a buck +5 V → J1 maradjon leválasztva, a GND közös. Önálló akkumulátoros üzemben a korábbi buck-bekötést használd.

P2920 párosítás: NVIDIA gomb kb. 3 másodpercig villogásig; az ESP32 automatikusan fogadja. A hardveren azonosított eszköz `VID=0955 PID=7214`, Android fallback. A `CONNECTED` önmagában nem igazolja a bemeneti adatokat; `GAMEPAD_DATA_OK` és növekvő gamepad-frissítésszám is kell.

## Ellenőrzés

Host tesztek: alapértelmezett v6-leképezés mind az 1024 ravaszértéken, gázgörbe monotonitás/végpontok, külön hátramenet, módváltás, B/STOP/kapcsolatbontás, RB nélküli tartott vezérlés, beállítási zárolás és újraélesítés, NVS visszatöltés/hibás rekord/mentési hiba, OTA késleltetett jóváhagyás/hiba-visszaállítás, watchdog API-hívások, naplógyűrű, valódi állapot-JSON, böngészős mezővédelem/mentés/grafikonok/visszaállító parancs. A motorosztály Arduino 2.x és 3.x API-tesztjei is megvannak. A teljes Bluepad32 ESP32-fordítás és az alkalmazáskép ellenőrzése sikeres; a részletek `shield-validation.txt`.

Források: [Espressif OTA és rollback, IDF 4.4.5](https://docs.espressif.com/projects/esp-idf/en/v4.4.5/esp32/api-reference/system/ota.html), [Bluepad32 Arduino](https://bluepad32.readthedocs.io/en/stable/plat_arduino/), [ESP32 Wi-Fi/Bluetooth rádiós együttműködés](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/coexist.html).

Fék forrásai: [TA6586 gyártói adatlap, igazságtábla](https://components101.com/sites/default/files/component_datasheet/ta6586-datasheet.pdf), [Espressif LEDC, megosztott csatorna](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html).
