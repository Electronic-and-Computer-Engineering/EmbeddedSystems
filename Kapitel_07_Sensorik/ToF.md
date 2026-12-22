[⬅ Zurück zur Aufgabenstellung](README.md)

# Die ToF-Sensoren

## Inhalt
- [Laufzeitmessung](#laufzeitmessung)
- [Der VL53L1X](#der-vl53l1x)
- [Drei Sensoren, eine Adresse](#drei-sensoren-eine-adresse)
- [Die Bibliothek von ST](#die-bibliothek-von-st)
- [Der Messzyklus](#der-messzyklus)
- [Einstellungen nach dem Init](#einstellungen-nach-dem-init)
- [Was vorgegeben ist](#was-vorgegeben-ist)

**Datenblatt:** [VL53L1X](https://www.st.com/resource/en/datasheet/vl53l1x.pdf) · **API:** [UM2356](https://www.st.com/resource/en/user_manual/um2356-vl53l1x-api-user-manual-stmicroelectronics.pdf) · **ROI:** [UM2555](https://www.st.com/resource/en/user_manual/um2555-vl53l1x-ultra-lite-driver-multiple-zone-implementation-stmicroelectronics.pdf)

---

## Laufzeitmessung

Ein Time-of-Flight-Sensor (ToF) sendet einen kurzen Infrarot-Lichtimpuls aus und misst, wie lange das reflektierte Licht braucht. Aus der Laufzeit *t* und der Lichtgeschwindigkeit *c* folgt die Entfernung:

<p align="center">
  <img src="./media/tofPrinzip.png" alt="Laufzeitmessung: Lichtimpuls vom Sender zum Hindernis und zurück zum Empfänger, d = c·t/2" width="500">
</p>

Der Faktor 2, weil das Licht hin und zurück läuft. Für 1 m sind das rund 6,7 ns. Der Sensor erledigt die Messung und die Rechnung selbst und liefert die Entfernung in Millimetern.

Im Unterschied zu den Sharp-Sensoren gibt es keine Kennlinie, keine Mehrdeutigkeit im Nahbereich, und eine ungültige Messung wird als Status gemeldet.

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

## Der VL53L1X

| | |
|---|---|
| Messbereich | bis 1,3 m (Kurzmodus) bzw. bis 4 m (Langmodus) |
| Messdauer | einstellbares *Timing Budget*, 15 … 500 ms |
| Sichtfeld | 27°, über die *Region of Interest* (ROI) verkleinerbar |
| Schnittstelle | I2C, höchstens 400 kHz |
| Adresse ab Werk | `0x29` (7 Bit) |
| XSHUT | LOW = Sensor aus, HIGH = Sensor läuft |

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

## Drei Sensoren, eine Adresse

Alle drei Sensoren antworten ab Werk auf `0x29`. Am selben Bus würden sie gleichzeitig antworten. Die Adresse lässt sich ändern – aber nur, wenn genau ein Sensor auf `0x29` hört.

Dafür hat jeder Sensor eine **XSHUT**-Leitung. Ein Sensor mit XSHUT auf LOW ist vom Bus verschwunden. `driverTofSetAllAddresses()` nutzt das:

<p align="center">
  <img src="./media/tofAdressen.png" alt="Zeitverlauf: alle XSHUT LOW, dann nacheinander links, Mitte, rechts auf HIGH; jeweils Adresse 0x29 auf 0x30, 0x31, 0x32" width="650">
</p>

1. Alle drei XSHUT auf LOW.
2. Sensor links auf HIGH, warten, bis er gebootet hat.
3. Ihm die Adresse `0x30` geben – `0x29` ist wieder frei.
4. Sensor Mitte auf HIGH, warten, Adresse `0x31`.
5. Sensor rechts auf HIGH, warten, Adresse `0x32`.

Antwortet ein Sensor nicht, kommt er zurück auf LOW und bekommt ein Fehlerbit. Bliebe er an, würde er beim nächsten Sensor ebenfalls auf `0x29` antworten.

Die neue Adresse steht in einem Register, nicht im Flash. Nach jedem Einschalten und nach jedem XSHUT-LOW gilt wieder `0x29`.

> `VL53L1X_SetI2CAddress()` erwartet die neue Adresse als **8-Bit-Wert**, also um eins nach links geschoben. Alle anderen Funktionen bekommen die 7-Bit-Adresse.

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

## Die Bibliothek von ST

Die Bibliothek (*Ultra Lite Driver*, ULD) kennt keinen Mikrocontroller. Für den Zugriff auf den Bus ruft sie acht Funktionen auf, die jede Plattform selbst bereitstellen muss. Diese stehen in `vl53l1_platform.c` und rufen Ihren I2C-HAL aus Einheit 5:

<p align="center">
  <img src="./media/tofBlock.png" alt="Funktionsblockdiagramm: driverTof, ST-Bibliothek, halUSCIB0 und halGPIO, drei VL53L1X an I2C und XSHUT" width="650">
</p>

| Plattformfunktion | ruft |
|---|---|
| `VL53L1_WrByte()`, `WrWord()`, `WrDWord()`, `WriteMulti()` | `halI2CWrite()` |
| `VL53L1_RdByte()`, `RdWord()`, `RdDWord()`, `ReadMulti()` | `halI2CWriteRead()` |
| `VL53L1_WaitMs()` | `delayMsBlocked()` |

Die Registeradressen des Sensors sind 16 Bit breit, und der Sensor ist Big Endian. Beides gleicht die Plattformschicht aus.

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

## Der Messzyklus

Nach `VL53L1X_StartRanging()` misst der Sensor fortlaufend. Abgeholt wird so:

1. `VL53L1X_CheckForDataReady()` – liegt noch nichts vor, später wiederkommen.
2. `VL53L1X_GetRangeStatus()` – ungleich 0 heißt: Messung ungültig.
3. `VL53L1X_GetDistance()` – Entfernung in mm.
4. `VL53L1X_ClearInterrupt()` – quittieren. Ohne Quittung beginnt keine neue Messung.

Genau das macht `driverTofGetDistance()`:

| Rückgabe | bedeutet | `*distance` |
|---|---|---|
| `0` | neuer, gültiger Wert | wird geschrieben |
| `1` | noch keine neue Messung | bleibt |
| `2` | Messung ungültig, z. B. nichts in Reichweite | bleibt |

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

## Einstellungen nach dem Init

`driverTofInit()` stellt jeden Sensor einmal ein. Die Werte stehen in `driverTof.h`. Drei sinnvolle Varianten – **eingestellt ist B**:

| Variante | Mitte | links, rechts | Eigenschaft |
|---|---|---|---|
| A | lang, 33 ms (ca. 30 Hz) | kurz, 20 ms (50 Hz) | genauer, Mitte sieht am weitesten, seltener neue Werte |
| **B** | **lang, 20 ms (50 Hz)** | **kurz, 15 ms (ca. 66 Hz)** | schnell, Mitte bleibt im Langmodus, etwas mehr Rauschen |
| C | kurz, 15 ms (ca. 66 Hz) | kurz, 15 ms (ca. 66 Hz) | am schnellsten, Mitte nur noch bis 1,3 m |

Das Sichtfeld ist in allen Varianten gleich: Mitte 4 × 4 (schmal, kein Boden), Seiten 10 × 10. Längere Timing Budgets messen genauer und weiter, liefern aber seltener einen neuen Wert; 15 ms gibt es nur im Kurzmodus. Umgestellt wird über `TOF_MID_DIST_MODE`, `TOF_MID_TIMING_MS`, `TOF_SIDE_DIST_MODE` und `TOF_SIDE_TIMING_MS` in `driverTof.h`.

Alles lässt sich danach ändern. Sicher geht es so: **Messung stoppen, ändern, neu starten.** Für Modus, Timing Budget und Sichtfeld erledigt `driverTofStartSensor()` die Schritte nach dem Stopp in der richtigen Reihenfolge:

```c
VL53L1X_StopRanging(TOF_ADDR_MID);
driverTofStartSensor(TOF_ADDR_MID, 2, 50, 6, 6);    // lang, 50 ms, ROI 6 x 6
```

Einzelne Werte setzen Sie mit den Befehlen der Bibliothek, ebenfalls bei gestoppter Messung und danach `VL53L1X_StartRanging()`. Die Aufrufe gehören in den Driver Layer, nicht in `main()`.

| Einstellung | Befehl | Werte, Hinweise |
|---|---|---|
| Messung anhalten / starten | `VL53L1X_StopRanging(addr)` / `VL53L1X_StartRanging(addr)` | vor und nach jeder Änderung |
| Messmodus | `VL53L1X_SetDistanceMode(addr, mode)` | 1 = kurz, bis 1,3 m, unempfindlicher gegen Fremdlicht; 2 = lang, bis 4 m |
| Timing Budget | `VL53L1X_SetTimingBudgetInMs(addr, ms)` | 15 (nur kurz), 20, 33, 50, 100, 200, 500; nach dem Modus setzen |
| Messabstand | `VL53L1X_SetInterMeasurementInMs(addr, ms)` | mindestens das Timing Budget – die Bibliothek prüft das nicht |
| Sichtfeld | `VL53L1X_SetROI(addr, x, y)` | 4 … 16 SPADs je Achse, mittig |
| Sichtfeld verschieben | `VL53L1X_SetROICenter(addr, spad)` | nach `SetROI`; SPAD-Nummern in UM2555 |
| Offset | `VL53L1X_SetOffset(addr, mm)` | konstante Korrektur in mm |
| Offset kalibrieren | `VL53L1X_CalibrateOffset(addr, 100, &offset)` | graues Ziel in 100 mm, misst selbst und setzt den Offset |
| Abdeckscheibe | `VL53L1X_CalibrateXtalk(addr, mm, &xtalk)` / `VL53L1X_SetXtalk(addr, cps)` | nur mit Scheibe vor dem Sensor |
| Gültigkeit | `VL53L1X_SetSignalThreshold(addr, kcps)` / `VL53L1X_SetSigmaThreshold(addr, mm)` | Standard 1024 kcps und 15 mm; strenger = weniger, aber sicherere Werte |
| Temperatur | `VL53L1X_StartTemperatureUpdate(addr)` | nach einer Änderung um mehr als 8 °C ohne Messung |

Jede Funktion hat ein `Get`-Gegenstück, z. B. `VL53L1X_GetTimingBudgetInMs()`, mit dem Sie im Debugger prüfen, was wirklich eingestellt ist. Die Kalibrierfunktionen stehen in `VL53L1X_calibration.h`.

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden) · [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Was vorgegeben ist

| | |
|---|---|
| `extLib/VL53L1X/` | Bibliothek von ST und Plattformschicht |
| `driverTof.c/.h` | vollständig, inklusive Adressvergabe |

**Ihre Arbeit:** die drei XSHUT-Leitungen im HAL und `halToFSetShut()`, das Einbinden und der Nachweis, dass alle drei Sensoren messen.

↩ Zurück zu [[AUFGABE] ToF-Sensoren einbinden](README.md#aufgabe-tof-sensoren-einbinden)

---

[⬆ Zurück zur Aufgabenstellung](README.md)
