[⬅ Zurück zur Aufgabenstellung](../README.md)

# Testing – Sensorik

> Die Einrichtung des Testframeworks ist in [Einheit 2](../../Kapitel_02_GPIO/Testing/Testing.md) beschrieben, das Anlegen eines neuen Testmoduls in [Einheit 3](../../Kapitel_03_TimerB0/Testing/Testing.md).

> **Optional.** Diese Einheit ist eine Integrationseinheit; der Nachweis läuft über Debugger und Analog Discovery. Die Tests unten sind ein kleiner Zusatz – vor allem der Überlauffall der Batteriespannung lohnt sich.

## Inhalt

- [Was sich prüfen lässt](#was-sich-prüfen-lässt)
- [Anforderungen an Ihre Testmodule](#anforderungen-an-ihre-testmodule)
- [[AUFGABE] Testmodule schreiben (optional)](#aufgabe-testmodule-schreiben-optional)

---

## Was sich prüfen lässt

| | prüfbar |
|---|---|
| Konfiguration von ADC und DMA | ja, über die Register |
| ob der Messwert stimmt | nein – dafür bräuchte es eine bekannte Spannung am Pin |
| Batteriespannung in mV | ja, vollständig – reine Rechnerei |
| `driverSensorsFetch()` | nein – braucht die ToF-Sensoren am Bus; Nachweis am Analog Discovery |

---

## Anforderungen an Ihre Testmodule

```
test/tstDL/testDLSensors.c/.h   Batteriespannung
test/tstHAL/testHalADC12.c/.h   Konfiguration von ADC und DMA
```

### `testDLSensors` – 3 Fälle

- Rohwert `0` ergibt 0 mV.
- Rohwert `ADC_MAX_VALUE` ergibt die volle Spannung – **hier** zeigt sich ein Überlauf.
- `driverSensorsBatteryLow()` schaltet genau an `VBAT_WARN_MV` um.

Den Rohwert schreiben Sie direkt nach `sensor_Data.ADCFiltered[ADC_CH_VBAT]`. Damit die DMA ihn nicht sofort überschreibt, schalten Sie sie während des Tests ab (`DMAEN` in `DMA0CTL`) und danach wieder ein.

### `testHalADC12` – 2 Fälle

- Der Auslöser des ADC ist `TB0.1`, nicht das Softwarebit.
- Der Auslöser von DMA-Kanal 0 ist das ADC12-Flag.

Verglichen wird gegen die `#define` aus `halADC12.h`, `driverSensors.h` und `msp430.h`, nie gegen abgeschriebene Zahlen.

---

## [AUFGABE] Testmodule schreiben (optional)

1. `testDLSensors` und `testHalADC12` anlegen und in `testHalGeneral.c` einhängen.
2. Die fünf Fälle umsetzen.
3. Die gesamte Suite laufen lassen. Die Fälle aus den bisherigen Einheiten bestehen weiterhin – der TimerB0-Test ist dafür schon in der ersten Aufgabe an die neue Periode angepasst.

> **Bei der Überprüfung** sprechen wir über Ihre Testfälle: **warum** Sie etwas **wie** geprüft haben.

↩ Zurück zu [Testing in Einheit 7](../README.md#testing)

---

[⬆ Zurück zur Aufgabenstellung](../README.md)
