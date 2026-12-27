# Akkufeszültség · 6 cellás NiMH · shield-web-v10-battery

A meglévő v9 firmware vezérlését áttekintettük: Bluepad32 kezeli a P2920 Bluetooth-kapcsolatát; a főhurok frissíti a tárolt bemenetet, A-élesítést, LB/RB-féket, hajtást és kormányt. GPIO25/26 hajtás, GPIO27/14 kormány, 1 kHz-es PWM. A motorok parancsérvényessége 250 ms, a hurok frissíti. A HTTP-kiszolgáló külön taskban dolgozik, a státusz strukturált másolattal kerül át hozzá. A főhurok a Bluetooth/RTOS számára meglévő `delay(1)` hívással adja át a futást. Ezt nem alakítottuk át.

## Hardver

```text
BAT+ ─ 10k ─ 10k ─ 10k ─┬─ GPIO34 / D34 (ADC1_CH6)
                        ├─ 10k ─ GND
                        └─ 100 nF ─ GND
```

A firmware GPIO34-et INPUT módba állítja, 12 bites ADC-vel, `ADC_11db` csillapítással. GPIO34 input-only, nincs belső felhúzó/lehúzó; a megadott külső osztó és kondenzátor marad. ADC1 használatos, nem a Wi-Fi-vel ütköző ADC2. A motorvezetékek és azok GPIO-i változatlanok.

## Mérés

- `BatteryMonitor::begin()` a Bluetooth indítása előtt beállítja az ADC-t és eldob egy kalibrációs/induló mérést.
- `update(millis())` a már meglévő motor/STOP-kezelés után fut. Legfeljebb **50 ms-onként egy** `analogReadMilliVolts(34)` hívást végez. Nincs `delay`, mintavételi várakozás vagy elmaradt méréseket bepótló ciklus.
- **16 minta / kb. 800 ms** után elhagyja a minimumot és maximumot, a maradék 14 mintát átlagolja. Ez együtt működik a hardveres 100 nF szűréssel. Az érték az utolsó mintavételi ablak átlaga, nem pillanatnyi oszcilloszkópos minimum.
- `adcVoltage = átlagolt kalibrált mV / 1000`, majd `voltage = adcVoltage * 4.0`.
- A mintavételi ablak, mérési ütem és 2500 ms-os elévülési határ a konfigurációban szerkeszthető. Hosszú szünet után az elavult részablakot eldobjuk; nem keverjük régi mintákkal a friss mérést.
- Az első teljes ablakig, tartósan tartományon kívüli ADC-értéknél vagy elévült mérésnél `valid=false`. A 150–3050 mV-os ADC-tartományellenőrzés az eredeti ESP32 mérhetőségére vonatkozik, nem akkumerítési küszöb, és nem képes minden bekötési hibát felismerni.
- Szándékosan nincs második, nyers `analogRead()` mérés: a kalibrált millivoltos API az elsődleges, a nyers ADC-debug opcionális követelmény volt.

A mérések ütemezése nem blokkoló; maga az egy ADC-konverzió szinkron Arduino API-hívás. A valódi konverziós időt és motorzaj melletti pontosságot hardveren még nem mértük. Nincs új task vagy library dependency.

## Kalibráció

Fájl: **`rc_car_shield/BatteryConfig.h`**:

```cpp
constexpr float BATTERY_VOLTAGE_MULTIPLIER = 4.0f;
```

Például 7,8 V akkumulátorfeszültségnél 1,95 V ADC-feszültségből 7,8 V adódik. Multiméteres kalibráció azonos, lehetőleg nyugalmi terhelés mellett:

```text
új szorzó = jelenlegi szorzó × multiméteres akkufeszültség / firmware által jelzett akkufeszültség
```

Így például 3.96 vagy 4.03 adható meg; utána újrafordítás és feltöltés szükséges. Ez nem változtatja meg a weben mentett motorbeállításokat.

## NiMH százalékbecslés

A `BatteryData.h` külön `estimateNiMHPercentage(float voltage)` függvénye használja a `BatteryConfig.h` szerkeszthető `NIMH_SOC_CURVE` tábláját. **Hat cellás NiMH**, nem LiPo-görbe:

| Akkufeszültség | Tájékoztató becslés |
|---|---|
| 6,0 V | 0% |
| 6,6 V | 10% |
| 7,0 V | 25% |
| 7,2 V | 50% |
| 7,5 V | 75% |
| 7,8 V | 90% |
| 8,4 V | 100% |

A pontok között lineáris interpoláció, a végeken 0–100%-os korlátozás történik. Ez illusztratív kezdőközelítés, nem a konkrét akkumulátorhoz bemért gyártói görbe. NiMH-nál lapos a kisütési plató; terhelés, hőmérséklet, életkor és friss töltés jelentősen módosítja a feszültséget. A feszültség az elsődleges adat, a százalék csak becslés. Az új modul **semmilyen motorletiltást vagy teljesítménykorlátozást nem végez**.

## Státusz és későbbi telemetria

`battery.reading(millis())` egy másolható `BatteryReading` struktúrát ad:

```cpp
float adcVoltage;      // V, szűrt ADC bemenet
float voltage;         // V, számított akkufeszültség
uint8_t percentage;    // becsült 0–100%
uint32_t timestampMs;  // millis() az utolsó teljes mérési ablaknál
bool valid;            // a fogyasztónak ellenőriznie kell
```

A struktúra és százalékfüggvény nem függ Bluetooth-tól, motortól, webtől vagy jövőbeli kijelző-protokolltól. Később egy külön ESP32-C3 telemetria kijelzőnek innen másolható/továbbküldhető; új protokoll most nem készült.

A soros konzol 5 másodpercenként, szabad TX-kapacitás esetén például ezt mutatja, kontroller nélkül is:

```text
Battery: 7.76 V (ADC: 1.94 V) NiMH estimate: 88%
```

Az `i` státuszparancs is kiírja, új ADC-mérést nem indít. A weboldalon külön akkumulátorkártya mutatja a feszültséget, ADC-feszültséget és a `~` jellel jelölt becslést. Az aktuális `/api/status` válasz `battery` objektummal bővült; érvénytelen adatnál a számértékek `null` értékűek, nem félrevezető `0 V / 0%` jelenik meg. A meglévő státusz-másolat védelmét használja, nincs külön ADC-olvasás a HTTP-taskban.

## Ellenőrzés és build

A teljes firmware a helyi ESP32 + Bluepad32 4.1.0 boarddal fordítandó, a meglévő OTA-partíciókat használja. A natív battery teszt a GPIO/ADC beállítást, mintavételi ütemet, egykonverziós hívásokat, tüskeszűrést, 4:1 számítást, frissességet, hibás ADC-értékeket, millis-túlcsordulást, a NiMH görbét és a JSON-t ellenőrzi. A teljes sketch meglévő motor/gamepad/fék tesztje és a böngészős teszt szintén fut. A hardveres mérést és multiméteres kalibrációt még el kell végezni.

A `MotorControl.h`, `RemoteInput.h`, `ControlConfig.h`, `DriveSettings.h`, `SettingsStore.h`, `OtaRecovery.h` fájlokat a v9 forrásarchívummal bájtra összehasonlítottuk: változatlanok.

Források: [Espressif Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html), [Energizer NiMH Handbook – voltage-based SoC limitations](https://data.energizer.com/wp-content/uploads/2020/11/nimhhandbook_ver2-2.pdf).
