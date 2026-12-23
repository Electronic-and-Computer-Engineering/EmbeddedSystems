[⬅ Zurück zur Kapitelübersicht](../README.md#einheitsübersicht--aufgabenstellungen)
# Fahralgorithmus: Tipps und Ideen

Ab dieser Einheit fahren Sie selbst. Wie Ihr Algorithmus aussieht, entscheiden Sie. Dieses Kapitel ist eine Sammlung von Tipps und ein vollständiges Beispiel – nichts davon ist Pflicht, nichts davon wird abgeprüft.

## Simulator für Test und Entwicklung

Ein **Open-Source-Simulator** wurde für die Studierenden entwickelt:  
**CrazyCarSim**: [https://github.com/Electronic-and-Computer-Engineering/CrazyCarSim](https://github.com/Electronic-and-Computer-Engineering/CrazyCarSim)

Features:

- Simulierte Sensorwerte (IR, Drehzahl)
- Konfigurierbare Streckenführung
- Integration eigener Algorithmen
- Echtzeit-Auswertung und Visualisierung

> Empfohlen zur Validierung der Algorithmen **vor dem Einsatz auf echter Hardware**.

## Inhalt
- [Das Reglement in Kürze](#das-reglement-in-kürze)
- [Das Beispiel: ein Wandfolger](#das-beispiel-ein-wandfolger)
- [Der Ablauf je Messung](#der-ablauf-je-messung)
- [Tipps im Überblick](#tipps-im-überblick)
- [Das Beispiel einbinden](#das-beispiel-einbinden)
- [Mitlesen, was das Auto tut](#mitlesen-was-das-auto-tut)
- [Ein Weg zur ersten Runde](#ein-weg-zur-ersten-runde)
- [Referenzen](#referenzen)

> **VORSICHT:** Neues zuerst aufgebockt prüfen. Auf der Strecke mit kleinem Gas beginnen und die Stopptaste in Reichweite haben: Das Fahrzeug fährt, bis STOPP kommt.

## Video
- [Crazy Car Algorithmic Video](https://youtu.be/BgQ-2mav-24?si=Hhmz0GyEwqejlKwW)

---

## Das Reglement in Kürze

Was für jeden Algorithmus gilt:

- **Immer mit Karosserie fahren.**
- **Kein Funkmodul** am Auto – es fährt allein.
- **Beide Richtungen:** im und gegen den Uhrzeigersinn. Behandeln Sie links und rechts gleich, statt eine Seite fest einzubauen.

Wie das Turnier abläuft, erklären wir im Labor. Das vollständige Reglement mit Rennablauf und Wertungen: ➡ **[Reglement und Rennablauf](Reglement.md)** (Original als [PDF](Reglement-und-Rennablauf_2025.pdf))

---

## Das Beispiel: ein Wandfolger

<p align="center">
  <img src="./media/simRunde.png" alt="Simulator: eine Runde gegen den Uhrzeigersinn, die Spur farbig nach Zustand: Gerade, Innenkurve, Außenkurve; 12,7 s, keine Berührung" width="380">
</p>

Als Beispiel liegt ein vollständiger Algorithmus bei: der Wandfolger, den Sie aus CrazyCarSim kennen, umgebaut zu einem Zustandsautomaten und auf 16 Bit umgerechnet. Im Simulator fährt er Runden in knapp 13 s ohne Berührung, in beide Richtungen.

Sie können ihn übernehmen und abstimmen, einzelne Ideen herausnehmen oder etwas ganz anderes bauen. Die Werte in `alParams.h` sind Startwerte – auf Ihrem Fahrzeug und Ihrer Strecke müssen Sie sie anpassen.

| Datei im Kapitelordner | kommt nach | Inhalt |
|---|---|---|
| `AL/alAlgorithm.c/.h` | `AL/`, ersetzt den Platzhalter aus Einheit 8 | Zustandsautomat, Lenkung, Gas |
| `AL/alDrive.c` | `AL/` | `driveControl()`: Sensoren hinein, Lenkung und Gas hinaus |
| `AL/alFilter.c/.h` | `AL/` | Tiefpass und Median, 16-Bit-fest |
| `AL/alParams.h` | `AL/` | alle Stellschrauben |
| `tools/crazyCarSim/algo.c` | **nicht** ins Projekt | Adapter für CrazyCarSim |

`alAlgorithm.c` läuft im `driveTask` aus Einheit 8, ruft selbst aber weder Treiber- noch FreeRTOS-Funktionen auf. Dieselbe Datei läuft deshalb unverändert auch im Simulator. ➡ [Fahrzeug und Simulator](Fahralgorithmus.md#fahrzeug-und-simulator)

---

## Der Ablauf je Messung

<p align="center">
  <img src="./media/algoAblauf.png" alt="Ablauf je Messung: driveTask ruft driveControl auf, das die Sensoren in AlInput übersetzt und alAlgorithmStep aufruft; dort begrenzen und filtern, Zustand erkennen, lenken, Gas geben; danach Lenkung und Gas an die Treiber" width="420">
</p>

Nach jeder Messung, alle 17 ms, läuft genau ein Schritt:

1. `driveControl()` in `alDrive.c` übersetzt die Messung in einen `AlInput`: Abstand vorne, schräg links, schräg rechts, Geschwindigkeit.
2. `alAlgorithmStep()` begrenzt und filtert die Abstände, erkennt den Zustand, berechnet Lenkung und Gas und gibt beides als `DriveCmd` zurück.
3. `driveControl()` gibt Lenkung und Gas an die Treiber aus Einheit 4 und merkt sich den Schritt in `alTelemetry`.

Diese Aufteilung lohnt sich auch für einen eigenen Algorithmus: Eine Funktion ohne Treiber lässt sich im Simulator ausprobieren und am PC testen.

---

## Tipps im Überblick

Alle Tipps stehen im Unterkapitel ➡ **[Fahralgorithmus am MSP430](Fahralgorithmus.md)**. Jeder Abschnitt steht für sich – lesen Sie, was Sie gerade brauchen:

| Thema | worum es geht |
|---|---|
| ➡ [Rechnen ohne float](Fahralgorithmus.md#rechnen-ohne-float) | `int` hat 16 Bit, Kommazahlen hochskalieren, Produkte klein halten |
| ➡ [Was der Algorithmus sieht](Fahralgorithmus.md#was-der-algorithmus-sieht) | Sensorgeometrie, Messbereich, ungültige Messwerte |
| ➡ [Fahrzeug und Simulator](Fahralgorithmus.md#fahrzeug-und-simulator) | eine Funktion für beide, was sich unterscheidet |
| ➡ [Mitte halten oder Wand folgen?](Fahralgorithmus.md#mitte-halten-oder-wand-folgen) | warum die Mitte in Kurven scheitert |
| ➡ [Kurven erkennen](Fahralgorithmus.md#kurven-erkennen) | Zustandsautomat, wann sich Zustände lohnen, Hysterese, Start, Festfahren, Deadlock |
| ➡ [Streckenelemente](Fahralgorithmus.md#streckenelemente) | Gerade, 90°-Kurve, enge 180°-Kehre, abgeschrägte Banden – woran man sie erkennt |
| ➡ [Lenken](Fahralgorithmus.md#lenken) | Regelkreis, digital regeln, Filter, PD-Regler, warum kein I-Anteil, Innenkurve |
| ➡ [Gas geben](Fahralgorithmus.md#gas-geben) | Gas nach Platz vorne, Kurven, linear in Ganzzahl |
| ➡ [Telemetrie lesen](Fahralgorithmus.md#telemetrie-lesen) | was eine Aufzeichnung zeigt und was nicht |
| ➡ [Abstimmen](Fahralgorithmus.md#abstimmen) | Reihenfolge, Fehlerbilder |
| ➡ [Im Simulator ausprobieren](Fahralgorithmus.md#im-simulator-ausprobieren) | das Beispiel in CrazyCarSim |
| ➡ [Weitere Ideen](Fahralgorithmus.md#weitere-ideen) | Geschwindigkeitsregler, Akku, Strecke lernen |

---

## Das Beispiel einbinden

Wer das Beispiel verwenden will, baut es so ein:

1. **Dateien übernehmen:** `alAlgorithm.c/.h` ersetzen die Platzhalter aus Einheit 8. `alDrive.c`, `alFilter.c/.h` und `alParams.h` kommen neu nach `AL/`. Danach **F5** im Projektbaum. `alTasks.c` bleibt, wie es ist: `driveControl()`, `driveReset()`, `DRIVE_SPEED_DEFAULT` und `DRIVE_SPEED_MAX` gibt es weiterhin.

2. **Sensoren zuordnen** – in `alDrive.c`, Funktion `alInputFromSensors()`:

   | Eingang | vorgegeben | Anforderung |
   |---|---|---|
   | `in.front` | `s.tofMid` | Abstand geradeaus in mm |
   | `in.left` | `s.tofLeft` | schräg nach vorn links, etwa 45° |
   | `in.right` | `s.tofRight` | schräg nach vorn rechts, etwa 45° |
   | `in.speed` | `s.speed` | mm/s aus Einheit 4 – liefert Ihr Treiber noch nichts, vorübergehend `1000` eintragen, sonst fährt das Auto alle 0,8 s rückwärts |

   Schauen Ihre Seitensensoren steiler oder flacher, ändert sich nur `WALL_TARGET`. Misst der mittlere ToF im Kurzmodus, sieht er nur 1,3 m weit: `FRONT_MAX` in `alParams.h` auf `1300`. ➡ [Was der Algorithmus sieht](Fahralgorithmus.md#was-der-algorithmus-sieht)

3. **Aufgebockt prüfen.** Dafür in `alParams.h` `FOLLOW_SIDE` auf `1` setzen – dann folgt das Auto immer der rechten Wand. Ein Brett rechts neben das Auto halten und START drücken:
   - Die ersten 0,4 s geradeaus, kleines Gas.
   - Brett näher als etwa 30 cm – Lenkung nach links, weiter weg – nach rechts.
   - Brett ganz weg – Außenkurve, Lenkung voll nach rechts. Der Wert rechts muss dabei groß werden und darf **nicht** stehen bleiben.
   - Hand vor den mittleren Sensor, näher als 1,1 m – Innenkurve, Lenkung nach links, das Gas sinkt.

   Danach `FOLLOW_SIDE` wieder auf `0`: Dann entscheidet das Auto nach START selbst, welcher Wand es folgt.

---

## Mitlesen, was das Auto tut

Abstimmen ohne Messwerte ist Raten. Der `sendDataTask` aus Einheit 8 schickt vier Werte. Mit drei weiteren aus `alTelemetry` sehen Sie am PC auch, was der Algorithmus entschieden hat:

1. In `driverCom.h` (Einheit 6) `COM_TX_VAL_COUNT` von 4 auf **7**.

2. Im `sendDataTask` (`alTasks.c`) die Telemetrie im selben kritischen Abschnitt kopieren wie die Messung:

   ```c
   SensorData   s;
   AlTelemetry  t;                                     // << neu
   ...
   taskENTER_CRITICAL();
   s = alSensorData;
   t = alTelemetry;                                    // << neu
   taskEXIT_CRITICAL();

   values[0] = s.tofLeft;
   values[1] = s.tofMid;
   values[2] = s.tofRight;
   values[3] = s.uBatMv;
   values[4] = t.state;                                // 0 START, 1 GERADE, 2 INNEN, 3 AUSSEN, 4 RUECKW.
   values[5] = (unsigned int)t.steer;                  // negativ: am PC vorzeichenbehaftet lesen
   values[6] = (unsigned int)t.throttle;
   ```

3. Am PC in `crazyCarCom.m` `NUM_VALS = 7` und `SIGNED = [0 0 0 0 0 1 1]`, in `ccMonitor.py` sieben `NAMEN` und `VORZEICHEN = [0, 0, 0, 0, 0, 1, 1]`.

Wie man eine solche Aufzeichnung liest: ➡ [Telemetrie lesen](Fahralgorithmus.md#telemetrie-lesen)

---

## Ein Weg zur ersten Runde

Ein Vorschlag, wie Sie vom Einbinden zu ganzen Runden kommen – mit dem Beispiel oder mit einem eigenen Algorithmus:

1. **Aufgebockt** jeden Zustand einmal auslösen und in der Telemetrie nachsehen.
2. **Langsam auf der Strecke**, eine Runde in jede Richtung. Das Auto darf anstoßen – es soll aber an jeder Kurve den richtigen Zustand zeigen.
3. **Gasgrenzen finden:** das kleinste Gas, bei dem das Auto auf dem Boden gerade noch anfährt.
4. **Abstand und Regler abstimmen**, auf einer langen Geraden mit kleinem Gas.
5. **Kurvenschwellen** an jeder Kurve in der Telemetrie nachsehen.
6. **Schneller werden**, in kleinen Schritten, und nach jedem Schritt die Kurven wieder prüfen.

Immer nur eine Stellschraube auf einmal. Die Reihenfolge im Detail und was hilft, wenn etwas schiefgeht: ➡ [Abstimmen](Fahralgorithmus.md#abstimmen)

---

## Referenzen

- CrazyCarSim: [github.com/Electronic-and-Computer-Engineering/CrazyCarSim](https://github.com/Electronic-and-Computer-Engineering/CrazyCarSim), Wandfolger in `+algorithm/c_files/`
- *MSP430 Optimizing C/C++ Compiler User's Guide* (SLAU132), Datentypen
- K. J. Åström, R. M. Murray: *Feedback Systems*, Princeton University Press, Kapitel PID-Regelung, [online](https://fbswiki.org)

[⬆ Zurück zum Hauptverzeichnis](../README.md#einheitsübersicht--aufgabenstellungen)
