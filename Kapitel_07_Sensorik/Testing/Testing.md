[⬅ Zurück zur Aufgabenstellung](../README.md)

# Testing – Sensorik

> Die Einrichtung des Testframeworks ist in [Einheit 2](../../Kapitel_02_GPIO/Testing/Testing.md) beschrieben, das Anlegen eines neuen Testmoduls in [Einheit 3](../../Kapitel_03_TimerB0/Testing/Testing.md).

## Inhalt

- [Was sich prüfen lässt](#was-sich-prüfen-lässt)
- [Anforderungen an Ihre Testmodule](#anforderungen-an-ihre-testmodule)
- [Aufräumen](#aufräumen)
- [[AUFGABE] Testmodule schreiben](#aufgabe-testmodule-schreiben)

---

## Was sich prüfen lässt

| | prüfbar |
|---|---|
| Konfiguration von ADC und DMA | ja, über die Register |
| ob der Messwert stimmt | nein – dafür bräuchte es eine bekannte Spannung am Pin |
| Umrechnung in mV und mm | ja, vollständig – reine Rechnerei |
| `driverSensorsFetch()` | nein – braucht die ToF-Sensoren am Bus; Nachweis am Analog Discovery |

`halADC12.c` ist vorgegeben, der Konfigurationstest lohnt sich trotzdem: Wer für jede Einstellung einen Fall schreibt, muss sie verstanden haben.

---

## Anforderungen an Ihre Testmodule

```
test/tstHAL/testHalADC12.c/.h   Konfiguration von ADC und DMA
test/tstDL/testDLSensors.c/.h   Batteriespannung und IR-Umrechnung
```

### `testHalADC12` – mindestens 4 Fälle

- Referenz und Auflösung stehen auf den gewählten Werten.
- Der Auslöser ist `TB0.1`, nicht das Softwarebit.
- Nur `ADC12MCTL3` trägt `ADC12EOS`.
- Nach `halDMAInit()` stimmen Transfermodus, Auslöser und Blockgröße, und die Zieladresse zeigt auf `sensor_Data.ADCBuffer`.

### `testDLSensors` – mindestens 6 Fälle

**Batterie:**

- Rohwert `0` ergibt 0 mV.
- Rohwert `ADC_MAX_VALUE` ergibt die volle Spannung – **hier** zeigt sich ein Überlauf.
- `driverSensorsBatteryLow()` schaltet genau an `VBAT_WARN_MV` um.

**IR-Umrechnung:**

- Rohwert `0` liefert den ersten Eintrag der Tabelle in `irLut[kanal]`.
- Rohwert `ADC_MAX_VALUE` liefert den letzten Eintrag – nicht den Speicher dahinter.
- `ADC_CH_VBAT` und jeder ungültige Kanal liefern `0`.

Für die Rohwerte schreiben Sie bekannte Werte direkt nach `sensor_Data.ADCFiltered[]`. Damit die DMA sie nicht sofort überschreibt, muss sie während des Tests stehen. Wie Sie das sauber lösen, ist Teil der Aufgabe.

### Allgemeine Anforderungen

- Jeder Testfall prüft **eine** Aussage und stellt seinen Ausgangszustand selbst her.
- Verglichen wird gegen die `#define` aus `halADC12.h`, `driverSensors.h` und `driverSensorsLUT.h` und gegen `irLut[][]`, nie gegen abgeschriebene Zahlen.

---

## Aufräumen

Nach einem Lauf stehen Testwerte in `ADCBuffer` und `ADCFiltered`, `ADCrdy` kann gesetzt sein, und die DMA ist eventuell gestoppt. Stellen Sie den Ausgangszustand in `testHalCleanUp.c` wieder her.

---

## [AUFGABE] Testmodule schreiben

1. Den TimerB0-Testfall aus Einheit 3 an die neue Periode anpassen.
2. `testHalADC12` und `testDLSensors` anlegen und in `testHalGeneral.c` einhängen.
3. Die Anforderungen umsetzen.
4. Die gesamte Suite laufen lassen. Die Fälle aus den bisherigen Einheiten bestehen weiterhin.
5. Das Aufräumen ergänzen.

> **Bei der Überprüfung** sprechen wir über Ihre Testfälle: **warum** Sie etwas **wie** geprüft haben und welche Fälle Vorrang haben.

---

[⬆ Zurück zur Aufgabenstellung](../README.md)
