[⬅ Zurück zur Kapitelübersicht](../README.md#einheitsübersicht--aufgabenstellungen)
# Abstandssensoren, ADC und DMA

## Inhalt
- [Die Unterkapitel](#die-unterkapitel)
- [Pins und Auslöser im HAL](#pins-und-auslöser-im-hal)
- [ADC und DMA](#adc-und-dma)
- [ToF-Sensoren](#tof-sensoren)
- [Messwerte im Driver Layer](#messwerte-im-driver-layer)
- [Verifikation mit dem Analog Discovery](#verifikation-mit-dem-analog-discovery)
- [Testing](#testing)

**Zu erreichende Ziele**

Am Ende dieser Einheit liefert ein einziger Aufruf alle Messwerte des Fahrzeugs: drei IR-Abstände,
drei ToF-Abstände und die Batteriespannung, in Millimetern und Millivolt.

- [ ] Analogpins und XSHUT sind in `halGPIO` angelegt, `halToFSetShut()` ist geschrieben.
- [ ] `TB0.1` löst den ADC mit 120 Hz aus.
- [ ] `halADC12` ist eingebunden, `halDMAInit()` ist implementiert; `sensor_Data.ADCFiltered` ändert sich laufend.
- [ ] Alle drei ToF-Sensoren melden sich mit ihrer Model-ID.
- [ ] `driverSensorsFetch()` füllt `SensorData`; Batterie gegen Multimeter, Abstände gegen Maßband geprüft.
- [ ] Adressvergabe, Abtasttakt und Abfragedauer sind am Analog Discovery gemessen.

**Tests:** optional – drei DL-Tests für die Batteriespannung, zwei Konfigurationstests für ADC und DMA.

**Laborübung**

- *MSP430x5xx and MSP430x6xx Family User Guide Rev. O* – Kapitel 28 [ADC12_A](https://e2e.ti.com/cfs-file/__key/communityserver-discussions-components-files/166/MSP430x6-Family-User-Guide.pdf#page=737), Kapitel 11 [DMA](https://e2e.ti.com/cfs-file/__key/communityserver-discussions-components-files/166/MSP430x6-Family-User-Guide.pdf#page=349)
- [VL53L1X Datasheet](https://www.st.com/resource/en/datasheet/vl53l1x.pdf) · Sharp [GP2Y0A02YK0F](./GP2Y0A02YK0F.pdf) · Sharp [GP2Y0A21YK0F](./GP2Y0A21YK0F.pdf)
- Crazy Car Controller FHJ Schaltplan [Crazy Car Schematic](https://fhjoanneum-my.sharepoint.com/:b:/g/personal/florian_mayer_fh-joanneum_at/EfXYu-rqsLRErJbybsbN4AEB_RUMizJhwpb5D_ysimZehA?e=Ti7PtO)
- Analog Discovery, Multimeter, Maßband

**Wissensüberprüfung**

- Recherche:
  - Wie arbeitet ein SAR-Wandler, und wozu dient Sample and Hold?
  - Was ist DMA, und welche Arbeit nimmt sie der CPU ab?
  - Wie misst ein Time-of-Flight-Sensor eine Entfernung?
  - Warum stören sich gleiche I2C-Teilnehmer, und wie hilft XSHUT?
- Arbeiten Sie die drei Unterkapitel durch – siehe unten.

> **VORSICHT:** Den Kapitelordner **nicht** über Ihr Projekt kopieren. `driverSensors.c/.h` stammen aus Einheit 4 und werden nur ergänzt.

**Video**
 - [Einführungsvideo - Einheit 7](https://youtu.be/Kqj5Kz5QIhg)

### Durchzuführende Aufgaben
- [[AUFGABE] Pins und TB0.1 einrichten](#aufgabe-modifikationen-für-adc-und-dma-pins-und-tb01-einrichten)
- [[AUFGABE] ADC und DMA einbinden](#aufgabe-adc-und-dma-einbinden)
- [[AUFGABE] ToF-Sensoren einbinden](#aufgabe-tof-sensoren-einbinden)
- [[AUFGABE] driverSensors erweitern](#aufgabe-driversensors-erweitern)
- [[AUFGABE] Messen am Analog Discovery](#aufgabe-messen-am-analog-discovery)

---

Diese Einheit ist eine Integrationseinheit: ADC und ToF-Treiber sind vorgegeben und werden eingebunden. Selbst geschrieben werden die Pins im HAL, `halDMAInit()` und die Batteriespannung im Driver Layer.

| Datei im Kapitelordner | kommt nach | eingebunden in | Ihre Aufgabe |
|---|---|---|---|
| `HAL/halADC12.c/.h` | `HAL/` | `halInit()` | einbinden |
| `HAL/halDMA.c/.h` | `HAL/` | `halInit()` | `halDMAInit()` implementieren |
| `extLib/VL53L1X/` | Projektordner, **neben** `HAL/` und `DL/` | Include-Pfad | einbinden |
| `DL/driverTof.c/.h` | `DL/` | `driverInit()` | einbinden |
| `DL/driverSensorsLUT.c/.h` | `DL/` | `driverSensors.h` | Kanäle zuordnen |
| `tools/crazyCarSensoren.m` | bleibt am PC | – | Gegenstelle: Sensorwerte anzeigen, Kalibrierung aufnehmen |
| `tools/polynomial_ES.m`, `tools/messungen/` | bleibt am PC | – | Lookup-Table aus einer Messung erzeugen |

Nach jedem Kopieren **F5** im Projektbaum.

---

## Die Unterkapitel

| | Inhalt |
|---|---|
| ➡ **[Der ADC12_A am MSP430](ADC12.md)** | SAR, Sample and Hold, Sequenz, Auslöser, Register, Sharp-Sensoren, Kennlinien, Lookup-Table, Kalibrieren mit MATLAB, Spannungsteiler |
| ➡ **[DMA am MSP430](DMA.md)** | Transfermodi, Adressmodi, Auslöser, Register, Kopplung an den ADC |
| ➡ **[Die ToF-Sensoren](ToF.md)** | Laufzeitmessung, Adressvergabe über XSHUT, ST-Bibliothek, Messzyklus |

---

## Pins und Auslöser im HAL

Die vorgegebenen Module brauchen Pins und eine Funktion, die es in Ihrem HAL noch nicht gibt. Den ADC löst künftig `TB0.1` aus; der CCR0-Interrupt aus Einheit 3 entfällt damit.

> **Vorher lesen:** ➡ [Sequenz und Auslöser](ADC12.md#sequenz-und-auslöser)

### [AUFGABE] Modifikationen für ADC und DMA: Pins und TB0.1 einrichten

1. **Pins aus dem Schaltplan** ermitteln, in `halGPIO.h` als Makros anlegen und in `halGPIOInit()` konfigurieren:

   | Signal | Makro | Konfiguration |
   |---|---|---|
   | A0, A1, A2 (IR-Sensoren), A3 (Batterie) | nach Schaltplan zu erstellen | nur `PxSEL` |
   | XSHUT ToF links, Mitte, rechts (siehe Schaltplan) | `TOF_XSHUT_LEFT`, `TOF_XSHUT_MID`, `TOF_XSHUT_RIGHT` | Ausgang, LOW |

   Die XSHUT-Namen sind fest, `driverTof.c` verwendet sie.

2. **`halToFSetShut()` schreiben** – in `halGPIO.c`, Prototyp in `halGPIO.h`:

   ```c
   void halToFSetShut(unsigned char xshutPin, unsigned char level)
   {
       // TODO: level == 1 -> Pin HIGH, level == 0 -> Pin LOW
   }
   ```

3. **`halTimerB0Init()` ergänzen** – diese Zeilen ans Ende, die ISR aus Einheit 3 auskommentieren:

   ```c
   TB0CCTL0 &= ~CCIE;          // CCR0-Interrupt aus Einheit 3 aus
   TB0CCTL1  = OUTMOD_7;       // eine Flanke je Periode auf TB0.1
   TB0CCR0   = TB0_ADC_CCR0;   // 120 Hz
   TB0CCR1   = 1;
   ```

4. **`TB0_ADC_CCR0` berechnen** und als `#define` mit Rechnung in `halTimerB0.h` ablegen (SMCLK 2,5 MHz, Teiler 8 und 8, Ziel 120 Hz). Den Timer-Test aus Einheit 3 anpassen.

5. **[Meilensteinüberprüfung]** Eine Frage als Dauerbrenner: "Welche Frequenz ergibt sich mit Ihrem Wert genau, und warum muss `TB0CCR1` kleiner als `TB0CCR0` sein?"

---

## ADC und DMA

Der ADC wandelt bei jeder Flanke von `TB0.1` die Kanäle A0 bis A3. Die DMA kopiert die vier Ergebnisse nach `sensor_Data.ADCBuffer`, die vorgegebene DMA-ISR mittelt nach `ADCFiltered`. Gelesen wird nur über `halADC12GetValue(kanal)`, mit `ADC_CH_IR1` … `ADC_CH_IR3` und `ADC_CH_VBAT`.

> **Vorher lesen:** ➡ [Der ADC12_A am MSP430](ADC12.md) · ➡ [DMA am MSP430](DMA.md)

### [AUFGABE] ADC und DMA einbinden

1. **Dateien übernehmen:** `halADC12.c/.h` und `halDMA.c/.h` nach `HAL/`.

2. **Globale Variable** in `halGeneral.c` anlegen (halGeneral.c bietet sich als Knotenpunkt für alle globalen Variablen des HAL-Layers an), `#include "halADC12.h"` ergänzen:

   ```c
   volatile ADC12Com sensor_Data;
   ```

3. **`halADC12Init()` in `halInit()`** eintragen, nach `halGPIOInit()` und `halTimerB0Init()`. Im Debugger stehen danach vier Werte in `ADC12MEM0` … `ADC12MEM3` – und ändern sich nicht mehr. Das ist richtig; die nächste Sequenz startet erst die DMA-ISR.

4. **`halDMAInit()` implementieren** – in `halDMA.c`, TODO 1 bis 7: (geht recht straight forward)

   | TODO | Register | Einzustellen |
   |---|---|---|
   | 1 | `DMA0CTL` | wiederholter Blocktransfer |
   | 2 | `DMA0CTL` | Quell- und Zieladresse erhöhen |
   | 3 | `DMA0CTL` | Interrupt frei, Flag löschen |
   | 4 | `DMACTL0` | Auslöser: ADC12 |
   | 5 | `DMA0SA`, `DMA0DA` | `ADC12MEM0` → `sensor_Data.ADCBuffer[0]` |
   | 6 | `DMA0SZ` | `DMA_BLOCK_SIZE` |
   | 7 | `DMA0CTL` | einschalten |

5. **`halDMAInit()` in `halInit()`** eintragen, **nach** `halADC12Init()`. Eine ISR für `ADC12_VECTOR` darf es nicht geben.

6. **Prüfen:** `sensor_Data` im Expressions-Fenster, *Continuous Refresh* ein. Hand vor einen IR-Sensor – nur dessen Wert ändert sich. Geht natürlich auch mit einem Brake-Point.

---

## ToF-Sensoren

Die drei VL53L1X liefern den Abstand in mm über I2C. Der vorgegebene Treiber vergibt beim Start über XSHUT jedem Sensor eine eigene Adresse und nutzt dafür Ihr `halToFSetShut()`.

<p align="center">
  <img src="./media/tofBlock.png" alt="Funktionsblockdiagramm: driverTof, ST-Bibliothek, halUSCIB0 und halGPIO, drei VL53L1X an I2C und XSHUT" width="650">
</p>

> **Vorher lesen:** ➡ [Die ToF-Sensoren](ToF.md)

### [AUFGABE] ToF-Sensoren einbinden

1. **Dateien übernehmen:** `extLib/VL53L1X/` in den Projektordner (neben `HAL/` und `DL/`), `driverTof.c/.h` nach `DL/`.

2. **Include-Pfad:** *Properties → Build → MSP430 Compiler → Include Options* → `${PROJECT_ROOT}` hinzufügen.

3. **I2C:** `halUSCIB0Init()` aus Einheit 5 muss in `halInit()` stehen, Busfrequenz **höchstens 400 kHz**.

4. **`driverTofInit()` in `driverInit()`** eintragen (`driverGeneral.c`, `#include "driverTof.h"`).

5. **Prüfen:** Für `TOF_ADDR_LEFT`, `TOF_ADDR_MID`, `TOF_ADDR_RIGHT` einmal `driverTofGetSensorId()` aufrufen – jede muss `TOF_SENSOR_ID` liefern.

6. **Einstellungen nach dem Init.** `driverTofInit()` setzt Messmodus, Timing Budget und Sichtfeld aus `driverTof.h`. Drei sinnvolle Varianten für Modus und Timing Budget – **eingestellt ist B**:

   | Variante | Mitte | links, rechts | Eigenschaft |
   |---|---|---|---|
   | A | lang, 33 ms (ca. 30 Hz) | kurz, 20 ms (50 Hz) | genauer, Mitte sieht am weitesten, seltener neue Werte |
   | **B** | **lang, 20 ms (50 Hz)** | **kurz, 15 ms (ca. 66 Hz)** | schnell, Mitte bleibt im Langmodus, etwas mehr Rauschen |
   | C | kurz, 15 ms (ca. 66 Hz) | kurz, 15 ms (ca. 66 Hz) | am schnellsten, Mitte nur noch bis 1,3 m |

   Umstellen: `TOF_MID_DIST_MODE`, `TOF_MID_TIMING_MS`, `TOF_SIDE_DIST_MODE`, `TOF_SIDE_TIMING_MS` in `driverTof.h`. 15 ms gibt es nur im Kurzmodus.

   Andere Werte zur Laufzeit: Messung stoppen, ändern, neu starten – im Driver Layer:

   ```c
   VL53L1X_StopRanging(TOF_ADDR_MID);
   driverTofStartSensor(TOF_ADDR_MID, 1, 20, 16, 16);  // kurz, 20 ms, volles Sichtfeld
   ```

   | Einstellung | Befehl | Werte |
   |---|---|---|
   | Messmodus | `VL53L1X_SetDistanceMode(addr, mode)` | 1 = kurz (bis 1,3 m), 2 = lang (bis 4 m) |
   | Messdauer | `VL53L1X_SetTimingBudgetInMs(addr, ms)` | 15 (nur kurz), 20, 33, 50, 100, 200, 500 |
   | Messabstand | `VL53L1X_SetInterMeasurementInMs(addr, ms)` | mindestens Timing Budget |
   | Sichtfeld | `VL53L1X_SetROI(addr, x, y)` | 4 … 16 je Achse |
   | Offset | `VL53L1X_SetOffset(addr, mm)` | Korrektur in mm |

   Alle Befehle: ➡ [ToF.md – Einstellungen nach dem Init](ToF.md#einstellungen-nach-dem-init)

7. **[Meilensteinüberprüfung]** Erklären Sie den Ablauf in `driverTofSetAllAddresses()`: Warum erst alle in Reset, warum danach warten, warum einen ausgefallenen Sensor wieder in Reset?

---

## Messwerte im Driver Layer

`driverSensorsFetch()` holt alle Messwerte in eine Struktur `SensorData`. Die Anwendung kennt danach weder ADC noch I2C; in Einheit 8 wird dieser Aufruf zum FreeRTOS-Task.

| Funktion | |
|---|---|
| `driverSensorsIrToMm(channel)` | vorgegeben – Rohwert → Lookup-Table → mm |
| `driverSensorsGetRaw(channel)` | vorgegeben – Rohwert, zum Kalibrieren |
| `driverSensorsFetch()` | vorgegeben – holt alle Messwerte in `SensorData` |
| `driverSensorsGetBatteryMv()` | **selbst** (TODO 1 bis 3) |
| `driverSensorsBatteryLow()` | **selbst** (TODO 4) |

Die IR-Abstände werden über die vorgegebenen Lookup-Tables umgerechnet. Sie gelten für die Einbaulage, in der gemessen wurde – wer einen IR-Sensor umbaut, kalibriert ihn mit dem MATLAB-Skript neu ([ADC12.md – Kalibrieren mit MATLAB](ADC12.md#kalibrieren-mit-matlab)).

> **Vorher lesen:** ➡ [Die Sharp-Sensoren](ADC12.md#die-sharp-sensoren) · ➡ [Lookup-Table](ADC12.md#lookup-table) · ➡ [Kalibrieren mit MATLAB](ADC12.md#kalibrieren-mit-matlab) · ➡ [Spannungsteiler](ADC12.md#spannungsteiler) · ➡ [ToF: Einstellungen nach dem Init](ToF.md#einstellungen-nach-dem-init)

### [AUFGABE] driverSensors erweitern

1. **Dateien übernehmen:** `driverSensorsLUT.c/.h` nach `DL/`.

2. **In `driverSensors.h` einfügen:**

   ```c
   #include "driverSensorsLUT.h"

   #define VBAT_DIVIDER_NUM    1       // TODO: R1 + R2 aus dem Schaltplan
   #define VBAT_DIVIDER_DEN    1       // TODO: R2
   #define VBAT_WARN_MV        6600    // darunter: Akku leer
   #define FETCH_PERIOD_MS     17      // 60 Hz, Takt des Fahralgorithmus ab Einheit 8

   typedef struct {
       unsigned int ir1, ir2, ir3;             // mm
       unsigned int tofLeft, tofMid, tofRight; // mm
       unsigned int uBatMv;                    // mV
       unsigned int speed;                     // mm/s, Einheit 4
   } SensorData;

   unsigned int  driverSensorsGetBatteryMv(void);
   unsigned char driverSensorsBatteryLow(void);
   unsigned int  driverSensorsIrToMm(unsigned char channel);
   unsigned int  driverSensorsGetRaw(unsigned char channel);
   SensorData    driverSensorsFetch(void);
   ```

3. **In `driverSensors.c` einfügen** – unter Ihre Funktionen aus Einheit 4 – und die TODOs ausfüllen:

   ```c
   /* driverSensors.c – Ergaenzung Einheit 7
      Vorgegeben: driverSensorsGetRaw(), driverSensorsIrToMm(),
      driverSensorsFetch(). Ihre Arbeit: TODO 1 bis 4. */

   #include "halADC12.h"
   #include "driverTof.h"

   /* ---- Batteriespannung ------------------------------------------- */

   unsigned int driverSensorsGetBatteryMv(void)
   {
       unsigned long raw    = 0;     // Rohwert 0 .. 4095
       unsigned long uAdcMv = 0;     // Spannung am Pin A3 in mV
       unsigned long uBatMv = 0;     // Spannung vor dem Teiler in mV

       // TODO 1: Rohwert des Batteriekanals holen:
       //         halADC12GetValue() mit ADC_CH_VBAT

       // TODO 2: Rohwert -> Spannung am Pin:
       //         uAdcMv = raw * ADC_VREF_MV / ADC_MAX_VALUE
       //         (raw ist unsigned long: 4095 * 2500 passt nicht in 16 Bit)

       // TODO 3: Spannung am Pin -> Batteriespannung:
       //         uBatMv = uAdcMv * VBAT_DIVIDER_NUM / VBAT_DIVIDER_DEN

       return (unsigned int)uBatMv;
   }

   unsigned char driverSensorsBatteryLow(void)
   {
       // TODO 4: 1 zurueckgeben, wenn driverSensorsGetBatteryMv() kleiner
       //         als VBAT_WARN_MV ist, sonst 0.

       return 0;
   }

   /* ---- IR-Abstand (vorgegeben) ------------------------------------ */

   unsigned int driverSensorsGetRaw(unsigned char channel)
   {
       return halADC12GetValue(channel);
   }

   unsigned int driverSensorsIrToMm(unsigned char channel)
   {
       if (channel > ADC_CH_IR3) return 0;     // nur IR1 .. IR3
       return irLut[channel][halADC12GetValue(channel) >> LUT_SHIFT];
   }

   /* ---- Alle Messwerte (vorgegeben) -------------------------------- */

   static SensorData sensData;     // bleibt zwischen den Aufrufen erhalten

   SensorData driverSensorsFetch(void)
   {
       sensData.ir1    = driverSensorsIrToMm(ADC_CH_IR1);
       sensData.ir2    = driverSensorsIrToMm(ADC_CH_IR2);
       sensData.ir3    = driverSensorsIrToMm(ADC_CH_IR3);
       sensData.uBatMv = driverSensorsGetBatteryMv();
       sensData.speed  = driverGetSpeed();      // Ihr Name aus Einheit 4, ggf. anpassen

       // ToF: schreibt nur bei gueltigem Wert (Rueckgabe 0),
       // sonst bleibt der letzte gueltige Wert in sensData stehen.
       driverTofGetDistance(TOF_ADDR_LEFT,  &sensData.tofLeft);
       driverTofGetDistance(TOF_ADDR_MID,   &sensData.tofMid);
       driverTofGetDistance(TOF_ADDR_RIGHT, &sensData.tofRight);

       return sensData;            // Kopie fuer den Aufrufer
   }
   ```

4. **Kanäle zuordnen:** In `driverSensorsLUT.c` in `irLut[]` prüfen, welcher Sensortyp an welchem Kanal hängt, und die Position am Fahrzeug eintragen.

5. **In `main()` aufrufen** – am Anfang der Hauptschleife:

   ```c
   SensorData sens;

   while (1)
   {
       sens = driverSensorsFetch();
       // ... ab hier nur sens verwenden
       delayMsBlocked(FETCH_PERIOD_MS);
   }
   ```

   17 ms sind der Takt, mit dem ab Einheit 8 der Fahralgorithmus läuft – die Messwerte sollen vor jedem Durchlauf bereitstehen. Die Sensoren haben aber ihren eigenen Takt.

   **Überlegung zum Update der Sensorwerte.** Füllen Sie die Tabelle aus. Die Angaben finden Sie in `driverTof.h`, [ToF.md](ToF.md#einstellungen-nach-dem-init) und [ADC12.md](ADC12.md#die-sharp-sensoren).

   | Sensor | neuer Wert alle … ms | neuer Wert bei jeder Abfrage? | wie alt kann der Wert in `sens` höchstens sein? |
   |---|---|---|---|
   | ToF Mitte | | | |
   | ToF links, rechts | | | |
   | IR (Sharp) | | | |
   | Batterie (ADC, DMA) | | | |

6. **Prüfen:** `uBatMv` gegen das Multimeter, je Sensor drei Abstände gegen das Maßband.

7. **An den PC senden** – sofern `driverCom` aus Einheit 6 läuft. In der Hauptschleife `tele[]` füllen und mit `driverComSend(tele)` schicken:

   ```c
   tele[0] = sens.ir1;     tele[1] = sens.ir2;
   tele[2] = sens.ir3;     tele[3] = sens.uBatMv;
   driverComSend(tele);
   ```

   Am PC zeigt `tools/crazyCarSensoren.m` mit `MODUS = "anzeigen"` die Werte. Zum Kalibrieren schicken Sie statt Millimetern die Rohwerte (`driverSensorsGetRaw(ADC_CH_IR1)` …) und starten das Skript mit `MODUS = "kalibrieren"`: ➡ [ADC12.md – Kalibrieren mit MATLAB](ADC12.md#kalibrieren-mit-matlab)

8. **[Meilensteinüberprüfung]** Warum ist der Spannungsteiler hochohmig, und was verlangt das vom Sample and Hold? Welche Zeile in `halADC12.c` trägt dem Rechnung?

9. **[Meilensteinüberprüfung]** Ihre Tabelle zum Update der Sensorwerte: Was passiert in `driverSensorsFetch()`, wenn ein Sensor noch keinen neuen Wert hat? Was bedeutet das Alter der Werte für einen Fahralgorithmus mit 60 Hz – und was gewinnen und verlieren Sie, wenn Sie ein Timing Budget verlängern?

---

## Verifikation mit dem Analog Discovery

> ➡ **[Messen mit dem Analog Discovery](../Kapitel_05_Schnittstellen/AnalogDiscovery.md)** aus Einheit 5

Für die Schritte 2 und 3 legen Sie einen freien, abgreifbaren Ausgang als Messpin an. Die zwei Zeilen dafür dürfen ausnahmsweise in die vorgegebene DMA-ISR.

### [AUFGABE] Messen am Analog Discovery

1. **Adressvergabe:** SDA und SCL aufzeichnen, Controller zurücksetzen. Erst Zugriffe auf `0x29`, danach nur noch auf `0x30`, `0x31`, `0x32`.

   *In WaveForms:* **Logic** → *Protocol* → **I2C**, Trigger auf Start.

2. **Abtasttakt:** Messpin am Anfang der DMA-ISR setzen, am Ende löschen. Frequenz und Pulsbreite messen.

3. **Abfragedauer:** Messpin um `driverSensorsFetch()` setzen und löschen. Pulsbreite und Periode messen.

   *In WaveForms:* **Logic**, Trigger auf steigende Flanke, Cursor.

**Zu dokumentieren**

4. Je ein Screenshot zu 1 bis 3 und eine Tabelle Maßband/Multimeter gegen Messwerte.
5. **[Meilensteinüberprüfung]** Die Schleife soll alle 17 ms laufen. Wie lang ist ein Durchlauf wirklich – und was müsste sich ändern, damit der Abstand nicht von der Abfragedauer abhängt?

---

## Testing

Optional: drei Tests für die Batteriespannung, zwei für die Konfiguration von ADC und DMA.

➡ **[Testing – Sensorik](Testing/Testing.md)**

## Referenzen

- **MSP430x5xx and MSP430x6xx Family User Guide**, Texas Instruments, SLAU208O, Rev. O, April 2019. [https://www.ti.com/lit/pdf/slau208](https://www.ti.com/lit/pdf/slau208)
- **MSP430F533x Datasheet**, Texas Instruments, SLAS721F, Rev. F, September 2020. [https://www.ti.com/lit/gpn/msp430f5335](https://www.ti.com/lit/gpn/msp430f5335)
- **VL53L1X Datasheet**, STMicroelectronics, DS12385. [https://www.st.com/resource/en/datasheet/vl53l1x.pdf](https://www.st.com/resource/en/datasheet/vl53l1x.pdf)
- **UM2356 – VL53L1X Ultra Lite Driver API user manual**, STMicroelectronics. [https://www.st.com/resource/en/user_manual/um2356-vl53l1x-api-user-manual-stmicroelectronics.pdf](https://www.st.com/resource/en/user_manual/um2356-vl53l1x-api-user-manual-stmicroelectronics.pdf)
- **GP2Y0A02YK0F**, **GP2Y0A21YK0F**, Sharp Corporation – im Kapitelordner.

[⬆ Zurück zum Hauptverzeichnis](../README.md#einheitsübersicht--aufgabenstellungen)
