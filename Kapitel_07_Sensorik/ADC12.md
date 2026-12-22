[⬅ Zurück zur Aufgabenstellung](README.md)

# Der ADC12_A am MSP430

## Inhalt
- [SAR-Prinzip](#sar-prinzip)
- [Sample and Hold](#sample-and-hold)
- [Referenz und Auflösung](#referenz-und-auflösung)
- [Sequenz und Auslöser](#sequenz-und-auslöser)
- [Register](#register)
- [Die Sharp-Sensoren](#die-sharp-sensoren)
- [Kennlinien](#kennlinien)
- [Lookup-Table](#lookup-table)
- [Kalibrieren mit MATLAB](#kalibrieren-mit-matlab)
- [Spannungsteiler](#spannungsteiler)
- [Was vorgegeben ist](#was-vorgegeben-ist)

**Family User Guide**, Kapitel 28: 28.1 Introduction · 28.2.5 Sample and Conversion Timing · 28.2.7 Conversion Modes · 28.3 Register

---

## SAR-Prinzip

Der ADC12_A ist ein **SAR-Wandler** (Successive Approximation Register). Er vergleicht die Eingangsspannung bitweise mit einer intern erzeugten Spannung, beginnend beim höchstwertigen Bit: Ist die Vergleichsspannung zu groß, wird das Bit wieder gelöscht, sonst bleibt es stehen. Nach zwölf Schritten steht das Ergebnis fest; eine Wandlung dauert **13 ADC12CLK-Takte**.

<p align="center">
  <img src="./media/SARExample.png" alt="SAR-Wandlung">
</p>

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Sample and Hold

Während der zwölf Vergleiche darf sich die Eingangsspannung nicht ändern. Deshalb lädt der Wandler zuerst einen kleinen Kondensator auf die Eingangsspannung (**Sample**) und trennt ihn dann vom Eingang (**Hold**).

Wie lange geladen werden muss, hängt vom Innenwiderstand der Quelle ab. Je hochohmiger die Quelle, desto länger die Sample-Zeit. Die Formel und die Werte für den Eingang stehen im Family User Guide, Abschnitt *Sample Timing Considerations*. Eingestellt wird die Zeit über `ADC12SHT0x` und `ADC12SHT1x` in Takten von ADC12CLK.

Zu kurz abgetastet heißt: zu klein gemessen, und der Wert hängt vom vorher gemessenen Kanal ab.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Referenz und Auflösung

Der Rohwert ist das Verhältnis der Eingangsspannung zur Referenz:

$$U_{\text{ein}} = \frac{\text{Rohwert} \cdot U_{\text{ref}}}{4095}$$

Verwendet wird die interne Referenz mit 2,5 V. Was darüber liegt, ergibt 4095.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Sequenz und Auslöser

Im Modus **Sequence-of-Channels** (`ADC12CONSEQ_1`) wandelt der ADC mehrere Kanäle nacheinander. Jeder Kanal hat ein eigenes Steuer- und Ergebnisregister: `ADC12MCTLx` legt den Eingang fest, `ADC12MEMx` nimmt das Ergebnis auf. Das Bit `ADC12EOS` markiert das letzte Register der Sequenz.

| Speicher | Eingang | Signal |
|---|---|---|
| `ADC12MEM0` | A0 | IR1 |
| `ADC12MEM1` | A1 | IR2 |
| `ADC12MEM2` | A2 | IR3 |
| `ADC12MEM3` | A3 | Batterie, `ADC12EOS` |

Gestartet wird die Sequenz über `ADC12SHSx`:

| `ADC12SHSx` | Auslöser |
|---|---|
| 0 | Softwarebit `ADC12SC` |
| 1 | TA0 CCR1 |
| 2 | TB0 CCR0 |
| 3 | **TB0 CCR1** – am Crazy Car |

Mit `ADC12MSC` genügt eine Flanke für die ganze Sequenz. Danach muss `ADC12ENC` einmal gelöscht und wieder gesetzt werden, sonst nimmt der Wandler keinen neuen Auslöser an. Das erledigt die DMA-ISR.

↩ Zurück zu [[AUFGABE] Modifikationen für ADC und DMA: Pins und TB0.1 einrichten](README.md#aufgabe-modifikationen-für-adc-und-dma-pins-und-tb01-einrichten) · [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Register

<p align="center">
  <img src="./media/ADCBlock.png" alt="Blockdiagramm ADC12_A">
</p>

| Register | Bits | Bedeutung |
|---|---|---|
| `REFCTL0` | `REFON`, `REFVSELx` | interne Referenz ein, Spannung |
| `ADC12CTL0` | `ADC12SHT0x`, `ADC12SHT1x` | Sample-Zeit |
| | `ADC12MSC` | Folgewandlungen ohne neuen Auslöser |
| | `ADC12ON` | Wandler ein |
| | `ADC12ENC` | Freigabe – zum Konfigurieren gelöscht |
| `ADC12CTL1` | `ADC12SHSx` | Auslöser |
| | `ADC12SHP` | Sample-Zeit aus dem Sampling-Timer |
| | `ADC12SSELx`, `ADC12DIVx` | Taktquelle und Teiler |
| | `ADC12CONSEQx` | Wandlungsmodus |
| `ADC12CTL2` | `ADC12RES_2` | 12 Bit |
| `ADC12MCTLx` | `ADC12INCHx`, `ADC12SREFx`, `ADC12EOS` | Eingang, Referenz, Sequenzende |
| `ADC12MEMx` | – | Ergebnis |

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Die Sharp-Sensoren

Die IR-Sensoren arbeiten mit **Triangulation**: Der reflektierte Lichtstrahl trifft je nach Entfernung an einer anderen Stelle auf einen positionsempfindlichen Detektor. Ausgegeben wird eine analoge Spannung.

<p align="center">
  <img src="./media/triangulation.png" alt="Triangulationsprinzip" width="500">
</p>

Am Crazy Car gibt es zwei Typen:

| | GP2Y0A02YK0F | GP2Y0A21YK0F |
|---|---|---|
| Messbereich | 20 … 150 cm | 10 … 80 cm |
| Ausgang im Messbereich | ca. 2,45 V (20 cm) … 0,4 V (150 cm) | ca. 2,3 V (10 cm) … 0,4 V (80 cm) |
| Spitze unterhalb des Messbereichs | ca. 2,8 V bei 15 cm | ca. 3,1 V bei 6 cm |
| neuer Wert alle | 38,3 ms ± 9,6 ms laut Datenblatt, am Crazy Car rund 23 Hz | wie links |
| Einsatz | weit: vorne, hinten | nah: seitlich |

Welcher Typ an welchem Kanal hängt, steht auf dem Sensor.

↩ Zurück zu [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Kennlinien

<p align="center">
  <img src="./media/kennlinie.png" alt="Kennlinie GP2Y0A02YK0F: Ausgangsspannung über der Entfernung, 20 bis 150 cm" width="420">
  <img src="./media/kennlinieGP2Y0A21.png" alt="Kennlinie GP2Y0A21YK0F: Ausgangsspannung über der Entfernung, 10 bis 80 cm" width="420">
</p>

*Links GP2Y0A02YK0F, rechts GP2Y0A21YK0F – aus den Datenblättern.*

Beide Kennlinien haben dieselbe Form, und daraus folgt alles Weitere:

- **Nichtlinear.** Die Spannung fällt ungefähr mit dem Kehrwert der Entfernung. Das Datenblatt des GP2Y0A21 zeigt dazu ein zweites Diagramm über 1/L: Dort ist der Verlauf im Messbereich fast eine Gerade.
- **Die Auflösung nimmt mit der Entfernung ab.** Beim GP2Y0A21 fällt die Spannung zwischen 10 und 20 cm um etwa 1 V, zwischen 60 und 80 cm nur noch um etwa 0,1 V. Bei 0,61 mV je Rohwert sind das rund 1600 Rohwerte für die ersten 10 cm, aber nur rund 160 für die letzten 20 cm.
- **Mehrdeutig unterhalb des Messbereichs.** Unter der Mindestentfernung fällt die Spannung wieder. Ein Hindernis direkt vor dem Sensor liefert denselben Wert wie eines weiter weg.
- **Über der Referenz ist Schluss.** Was über 2,5 V liegt, wandelt der ADC zu 4095. Beim GP2Y0A21 ist das unter etwa 9 cm der Fall.
- **Die Farbe spielt kaum eine Rolle.** Die Kurven für weißes (90 %) und graues Papier (18 %) liegen im Datenblatt fast übereinander.
- **Jeder Sensor ist etwas anders.** Exemplarstreuung, Einbauhöhe, Neigung und ein Ausschnitt in der Karosserie verschieben die Kurve. Deshalb wird jeder Sensor in seiner Einbaulage kalibriert.
- **Sensortakt und Abtasttakt sind verschieden.** Der Sensor selbst liefert nur rund 23-mal je Sekunde einen neuen Wert, der ADC tastet mit 120 Hz ab – jeder Sensorwert wird also etwa fünfmal gewandelt. Dazwischen rauscht der Ausgang; die DMA-ISR mittelt deshalb.

↩ Zurück zu [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Lookup-Table

Statt einer Formel wird die Kennlinie als Tabelle abgelegt. Ein Eintrag je Rohwert wären 4096 Einträge; es genügen 256, der Index ist der Rohwert um 4 Stellen nach rechts geschoben (`LUT_SHIFT`). Der Eintrag ist der Abstand in mm.

| Rohwert | Index (`>> 4`) | Eintrag |
|---|---|---|
| 0 … 15 | 0 | größter Abstand |
| … | … | … |
| 4080 … 4095 | 255 | kleinster Abstand |

Die Tabellen in `driverSensorsLUT.c` gelten für den Sensortyp **und** die Einbaulage, in der gemessen wurde. In `irLut[]` bekommt jeder Kanal seine Tabelle.

↩ Zurück zu [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Kalibrieren mit MATLAB

Wer einen IR-Sensor umbaut oder genauer messen will, erzeugt seine Tabelle selbst. Dafür gibt es im Ordner `tools/` ein MATLAB-Skript:

| Datei | Inhalt |
|---|---|
| `tools/crazyCarSensoren.m` | Gegenstelle: nimmt die Rohwerte über UART auf und schreibt die Messdatei |
| `tools/polynomial_ES.m` | Skript: Polynom anpassen, Plot, C-Array ausgeben |
| `tools/messungen/vorlage.m` | Vorlage für die Messdaten **eines** Sensors |
| `tools/messungen/GP2Y0A02_referenz.m` | Beispiel: Referenzmessung eines GP2Y0A02 |

Je Sensor gibt es eine eigene Messdatei; das Skript bearbeitet immer genau einen Sensor.

1. **Messen.** Sensor in seiner endgültigen Einbaulage, helles mattes Hindernis in festen Abständen davor, nur im Messbereich laut Datenblatt.
2. **Messdatei anlegen** – auf einem von zwei Wegen:
   - **mit der Gegenstelle:** Das Auto schickt in `tele[]` die Rohwerte (`driverSensorsGetRaw()`). In `crazyCarSensoren.m` `MODUS = "kalibrieren"`, `KANAL`, `SENSOR`, `DATEI`, `LUT_NAME` und `DISTANZ_MM` setzen und starten. Das Skript fordert Abstand für Abstand dazu auf, das Hindernis zu stellen, mittelt je Abstand `MITTELN` Frames und schreibt `messungen/<DATEI>.m`.
   - **von Hand:** je Abstand `sensor_Data.ADCFiltered[kanal]` im Expressions-Fenster ablesen, `messungen/vorlage.m` kopieren, z. B. als `IR1_hinten.m`, und `sensorName`, `lutName`, `distanz_mm` und `rohwert` eintragen.
3. **Skript ausführen.** In `polynomial_ES.m` bei `MESSUNG` den Dateinamen eintragen, ausführen. Der Plot zeigt Messpunkte und Tabelle; im Command Window steht die größte Abweichung an den Messpunkten. Ist sie größer als einige Zentimeter, `POLY_ORDER` von 3 auf 4 erhöhen oder die Messpunkte prüfen.
4. **Einfügen.** Das ausgegebene Array – im Command Window und in `<lutName>.txt` – in `driverSensorsLUT.c` einfügen, in `driverSensorsLUT.h` mit `extern` bekannt machen und in `irLut[]` dem Kanal zuweisen.

Außerhalb der Messpunkte setzt das Skript den kleinsten bzw. größten gemessenen Abstand ein, statt das Polynom weiterzuführen.

↩ Zurück zu [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Spannungsteiler

Die Akkuspannung liegt über der Referenz. Ein Spannungsteiler aus R1 und R2 setzt sie herab:

$$U_{\text{ADC}} = U_{\text{Bat}} \cdot \frac{R_2}{R_1 + R_2}$$

Der Teiler ist hochohmig ausgelegt, damit er den Akku kaum belastet. Die Werte von R1 und R2 stehen im Schaltplan.

↩ Zurück zu [[AUFGABE] driverSensors erweitern](README.md#aufgabe-driversensors-erweitern)

## Was vorgegeben ist

| | |
|---|---|
| `halADC12.c/.h` | vollständig |
| `driverSensorsLUT.c/.h` | Tabellen und Zuordnung `irLut[]` |
| `tools/polynomial_ES.m`, `tools/messungen/` | Tabelle neu erzeugen |

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

---

[⬆ Zurück zur Aufgabenstellung](README.md)
