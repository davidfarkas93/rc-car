# RC autó – Arduino soros tesztprogram

NVIDIA SHIELD P2920 kontrollerhez külön sketch és útmutató készült: [SHIELD-README.md](SHIELD-README.md), `rc_car_shield/rc_car_shield.ino`. Az első változat diagnosztikai módban indul. A Bluepad32 4.1.0 telepítve, az ESP32-fordítás sikeres; a tényleges párosítás még ellenőrzésre vár.

Nyisd meg az **rc_car_serial/rc_car_serial.ino** fájlt az Arduino IDE-ben. A mellette lévő `MotorControl.h` automatikusan külön fülön jelenik meg. A program a kész HS-005 panel és a HESTORE 100.446.79 ESP32 kiosztását használja.

| MOTH-5A / J2 | ESP32 | Feladat |
|---|---|---|
| 1 / D0 | GPIO25 | Hajtás, egyik irány |
| 2 / D1 | GPIO26 | Hajtás, másik irány |
| 3 / D2 | GPIO27 | Kormányzás, egyik irány |
| 4 / D3 | GPIO14 | Kormányzás, másik irány |
| 5 / GND | GND | Közös föld |

A panelen maradjon meg a D0–D3 négy darab 10 kΩ-os lehúzóellenállása. A program induláskor minden motorjelet LOW-ra állít. Egyszerre egy adott motor legfeljebb egyik bemenete kap PWM-et; a másik LOW. A leállítás LOW/LOW, azaz szabadonfutás, nem aktív fékezés.

## Feltöltés és bekötés a soros próbához

1. Kapcsold ki az akkumulátoros tápot, és vedd ki az ESP32-t a foglalatból a programozáshoz.
2. Arduino IDE: **esp32 by Espressif Systems 3.x**, **ESP32 Dev Module**, megfelelő soros port. A programot a helyben telepített **3.3.11** csomaggal fordítjuk.
3. Töltsd fel a programot USB-n.
4. A soros motorpróbához az ESP32 USB-kapcsolata is szükséges. A **buck +5 V → J1 vezetékét válaszd le**, a GND maradjon közös. Így az ESP32-t az USB táplálja, a MOTH-5A-t pedig az akkumulátor a biztosítékon és PSM20V11A modulon keresztül. Ne kösd össze ellenőrzés nélkül a buck és USB két 5 V-os forrását.
5. Tedd vissza az ESP32-t a foglalatba, ha az USB-kábel fizikailag elfér. Ha nem fér el, a kivett ESP32 és a panel/MOTH között ideiglenesen vezesd ki a fenti négy GPIO-t és a közös GND-t.
6. Első próba: megemelt hajtott kerekekkel, rövid parancsokkal. A kormánymotor mechanikus végállását ne tartsd terhelés alatt.
7. Soros monitor: **115200 baud**, **Newline / Új sor**. Az új sor nélküli szöveg nem hajtódik végre.

## Parancsok

| Parancs | Hatás |
|---|---|
| `h` | Súgó és motorleállítás |
| `s` | Mindkét motor azonnali leállítása |
| `f` | Előre, 30% PWM, 300 ms |
| `b` | Hátra, 30% PWM, 300 ms |
| `l` | Balra, 30% PWM, 120 ms |
| `r` | Jobbra, 30% PWM, 120 ms |
| `f 40 500` | Előre, 40% PWM, 500 ms |
| `l 30 100` | Balra, 30% PWM, 100 ms |
| `m 30 -20 500` | Hajtás +30%, kormány −20%; hajtás 500 ms, kormány legfeljebb 200 ms |

A százalék **PWM-kitöltést** jelent, nem mért sebességet vagy kormányállást. A próbakód 50%-nál nagyobb PWM-et elutasít. Ha kis kitöltésnél nem indul el a motor, rövid próbákban növelhető az érték. Hibás vagy túl hosszú parancs megállítja a motorokat.

Minden új mozgásparancs mindkét csatornát beállítja: például az `l` önmagában leállítja a hajtást. Együttes működéshez használd az `m` parancsot.

A hajtás legfeljebb **1000 ms**, a kormányzás legfeljebb **200 ms** után leáll. Azonos irányú ismételt kormányparancsok nem hosszabbítják meg a folyamatos működést. Újabb azonos irányú impulzus előtt küldj `s` parancsot vagy semleges kormányparancsot, például `m 0 0 1`.

A soros olvasás nem blokkol; részleges vagy folyamatos bemenet mellett is ellenőrzi az időkorlátokat. Az USB bontását nem érzékeli külön: az utolsó parancs időkorlátja állítja le a motorokat. Ez próbaprogram, önálló akkumulátoros üzemben bekapcsolás után parancsra vár.

Ha az előre/hátra vagy balra/jobbra irány fordított, a `MotorControl.h` fájlban állítsd a megfelelő `kInvertDrive` vagy `kInvertSteering` értéket `true`-ra. Irányváltáskor 20 ms LOW/LOW szünet van. Nincs kormányszög-érzékelés vagy automatikus középre állítás; ezt a kétvezetékes kormánymotor mechanikája határozza meg.

## Ellenőrzés

A `tests/motor_control_test.cpp` a motorállapotok időzítését, az irányváltási szünetet, a kormányzás időkorlátját, az érvénytelen parancsok kezelését, az időszámláló túlcsordulását és a PWM-inicializálási hibát ellenőrzi. A teszt minden kimeneti átmenetnél ellenőrzi, hogy ugyanazon H-híd két bemenete nem aktív egyszerre. A fordítás és ezek a tesztek nem helyettesítik a kész autó hardveres próbáját.

A tényleges ESP32-fordítás sikerült a 3.3.11 csomaggal; a részletek a `validation.txt` fájlban vannak. Az Arduino Intel `ctags` segédprogramját ezen a gépen natív ARM64-változatra cseréltük, az eredeti fájl mentésével. A normál fordítás, az automatikus függvénydeklaráció-generálással együtt, külön kapcsolók nélkül működik. Részletek: `ctags-native-fix.md`. A program nincs feltöltve a fizikai panelre.

Források: [Arduino-ESP32 LEDC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html), [MOTH-5A specifikáció és vezérlési táblázat](https://www.hestore.eu/en/prod_10042252.html).
