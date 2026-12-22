[⬅ Zurück zur Aufgabenstellung](README.md)

# DMA am MSP430

## Inhalt
- [Wozu DMA](#wozu-dma)
- [Transfermodi](#transfermodi)
- [Adressmodi](#adressmodi)
- [Auslöser](#auslöser)
- [Register](#register)
- [Kopplung an den ADC](#kopplung-an-den-adc)
- [Was vorgegeben ist](#was-vorgegeben-ist)
- [[AUFGABE] DMA ohne ADC (optional)](#aufgabe-dma-ohne-adc-optional)

**Family User Guide**, Kapitel 11: 11.1 Introduction · 11.2.1 Addressing Modes · 11.2.2 Transfer Modes
**Datenblatt MSP430F5335** (SLAS721F): Tabelle 9-11 *DMA Trigger Assignments*

---

## Wozu DMA

Der DMA-Controller (Direct Memory Access) kopiert Daten zwischen zwei Adressen, ohne dass dafür Code läuft. Ausgelöst wird er von einem Ereignis, etwa dem Interrupt-Flag einer Peripherie. Der MSP430F5335 hat sechs Kanäle, DMA0 bis DMA5.

Ein Kanal braucht vier Angaben: **Quelle**, **Ziel**, **Anzahl** der Wörter und **Auslöser**.

Jeder Transfer dauert zwei MCLK-Takte. In dieser Zeit ist die CPU angehalten – gewonnen wird, dass dafür weder eine Schleife noch eine Serviceroutine je Wert nötig ist.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Transfermodi

Feld `DMADT` in `DMAxCTL`:

| `DMADT` | Modus | je Auslöser |
|---|---|---|
| 0 | Single | ein Wort |
| 1 | Block | ganzer Block |
| 2, 3 | Burst-Block | ganzer Block, CPU läuft zwischendurch |
| 4 | Repeated Single | ein Wort, Kanal bleibt aktiv |
| 5 | **Repeated Block** | ganzer Block, Kanal bleibt aktiv |
| 6, 7 | Repeated Burst-Block | wie Burst-Block, Kanal bleibt aktiv |

Bei den nicht wiederholten Modi schaltet sich der Kanal nach dem Block ab und muss neu freigegeben werden.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Adressmodi

Felder `DMASRCINCR` und `DMADSTINCR` in `DMAxCTL`:

| Wert | Adresse |
|---|---|
| 0, 1 | bleibt gleich |
| 2 | wird verringert |
| 3 | wird erhöht |

`DMASRCBYTE` und `DMADSTBYTE` gelöscht bedeutet Wortbreite – der Reset-Zustand.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Auslöser

Der Auslöser steht nicht in `DMAxCTL`, sondern in `DMACTL0` bis `DMACTL2`, Feld `DMAxTSEL`. Jede Nummer steht für ein Interrupt-Flag einer Peripherie: Wird das Flag gesetzt, startet der Transfer.

**DMA-Auslöser des MSP430F5335** (Datenblatt SLAS721F, Tabelle 9-11 *DMA Trigger Assignments*):

| `DMAxTSEL` | Auslöser | Modul |
|---|---|---|
| 0 | `DMAREQ` | Software |
| 1 | `TA0CCR0` CCIFG | TimerA0 |
| 2 | `TA0CCR2` CCIFG | TimerA0 |
| 3 | `TA1CCR0` CCIFG | TimerA1 |
| 4 | `TA1CCR2` CCIFG | TimerA1 |
| 5 | `TA2CCR0` CCIFG | TimerA2 |
| 6 | `TA2CCR2` CCIFG | TimerA2 |
| 7 | `TBCCR0` CCIFG | TimerB0 |
| 8 | `TBCCR2` CCIFG | TimerB0 |
| 9 … 15 | reserviert | – |
| 16 | `UCA0RXIFG` | USCI A0 – UART Debug |
| 17 | `UCA0TXIFG` | USCI A0 – UART Debug |
| 18 | `UCB0RXIFG` | USCI B0 – I2C |
| 19 | `UCB0TXIFG` | USCI B0 – I2C |
| 20 | `UCA1RXIFG` | USCI A1 – UART AUX |
| 21 | `UCA1TXIFG` | USCI A1 – UART AUX |
| 22 | `UCB1RXIFG` | USCI B1 – SPI Display |
| 23 | `UCB1TXIFG` | USCI B1 – SPI Display |
| **24** | **`ADC12IFGx`** | **ADC12_A – am Crazy Car verwendet** |
| 25, 26 | `DAC12_0IFG`, `DAC12_1IFG` | nur bei Bausteinen mit DAC12_A, sonst reserviert |
| 27, 28 | reserviert | – |
| 29 | MPY ready | Hardware-Multiplizierer |
| 30 | `DMAxIFG` des vorigen Kanals | Kanal 0: `DMA5IFG`, Kanal 1: `DMA0IFG`, Kanal 2: `DMA1IFG` … |
| 31 | `DMAE0` | externer Pin |

Ein reservierter Auslöser löst nichts aus. Mit Nummer 30 lassen sich Kanäle verketten: Ist der eine fertig, startet der nächste.

Im Sequenzbetrieb des ADC kommt der Auslöser nach der **letzten** Wandlung der Sequenz. Die DMA liest dann die Ergebnisregister und löscht damit deren Flags.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Register

| Register | Bits | Bedeutung |
|---|---|---|
| `DMAxCTL` | `DMADTx` | Transfermodus |
| | `DMASRCINCRx`, `DMADSTINCRx` | Adressmodus |
| | `DMAEN` | Kanal ein |
| | `DMAIE`, `DMAIFG` | Interrupt nach vollständigem Block |
| | `DMAREQ` | Softwareauslöser |
| `DMAxSA`, `DMAxDA` | – | Quell- und Zieladresse, 20 Bit |
| `DMAxSZ` | – | Anzahl der Transfers je Block |
| `DMACTL0` … `2` | `DMAxTSELx` | Auslöser |

Die Adressregister sind 20 Bit breit. Die Zuweisung braucht eine Typumwandlung:

```c
DMA0SA = (__SFR_FARPTR)&ADC12MEM0;
```

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Kopplung an den ADC

1. `TB0.1` startet die Sequenz, der ADC wandelt A0 … A3.
2. Nach der letzten Wandlung löst das ADC-Flag DMA0 aus.
3. DMA0 kopiert vier Wörter nach `sensor_Data.ADCBuffer`.
4. Der Block ist voll, die DMA-ISR läuft: Mittelwert nach `ADCFiltered`, `ADCrdy` setzen, `ADC12ENC` aus und wieder ein.

Fehlt in Schritt 4 das Umschalten von `ADC12ENC`, stehen plausible Werte im Puffer, die sich nie wieder ändern.

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

## Was vorgegeben ist

| | |
|---|---|
| `halDMA.h` | Prototyp, `DMA_BLOCK_SIZE` |
| `halDMA.c`, Serviceroutine | vollständig |
| `halDMA.c`, `halDMAInit()` | **Ihre Arbeit** – TODO 1 bis 7 |

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

---

## [AUFGABE] DMA ohne ADC (optional)

Die DMA kann auch Speicher in Speicher kopieren, ausgelöst von der Software.

1. Zwei Arrays mit je 64 `unsigned int` anlegen, das erste mit Testwerten füllen.
2. Mit einer `for`-Schleife ins zweite kopieren. Messpin davor setzen, danach löschen, Dauer am Analog Discovery messen.
3. Dasselbe mit DMA-Kanal 1: Blocktransfer, beide Adressen erhöhen, Auslöser `DMAREQ`, 64 Wörter. Kanal einschalten, mit `DMAREQ` in `DMA1CTL` starten, Dauer messen.
4. **[Meilensteinüberprüfung]** Die CPU ist während des Blocktransfers angehalten. Was gewinnt man trotzdem gegenüber der Schleife?

↩ Zurück zu [[AUFGABE] ADC und DMA einbinden](README.md#aufgabe-adc-und-dma-einbinden)

---

[⬆ Zurück zur Aufgabenstellung](README.md)
