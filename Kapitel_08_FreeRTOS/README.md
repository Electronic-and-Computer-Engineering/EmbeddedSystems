[⬅ Zurück zur Kapitelübersicht](../README.md#einheitsübersicht--aufgabenstellungen)
# FreeRTOS: Tasks, Queues und Start/Stopp

## Inhalt
- [Der Ablauf im Überblick](#der-ablauf-im-überblick)
- [Die Unterkapitel](#die-unterkapitel)
- [FreeRTOS im Projekt](#freertos-im-projekt)
- [Main und Tasks](#main-und-tasks)
- [Start und Stopp](#start-und-stopp)
- [Kommandos vom PC](#kommandos-vom-pc)
- [Ein eigener Task: der Algorithmus](#ein-eigener-task-der-algorithmus)
- [Referenzen](#referenzen)

**Zu erreichende Ziele**

Messen, Fahren, Senden und Bedienen laufen ab jetzt als eigene Tasks, jeder in seinem Takt und mit seiner Priorität. Gefahren wird nur zwischen START und STOPP.

- [ ] FreeRTOS ist eingebunden, der Tick läuft über Timer A2.
- [ ] `main()` startet den Scheduler; `fetchSensorsTask` und `sendDataTask` laufen.
- [ ] Start- und Stopptaste starten und stoppen das Fahren über die `buttonQueue` und den `startStopTask`.
- [ ] START und STOPP wirken auch als Kommando vom PC, über den `receiveTask`.
- [ ] Der `driveTask` ruft nach jeder Messung den Fahralgorithmus auf.

**Tests:** keine in dieser Einheit.

**Laborübung**

- [FreeRTOS](https://www.freertos.org) · [FreeRTOS-Kernel auf GitHub](https://github.com/FreeRTOS/FreeRTOS-Kernel), Version V11.3.1
- Crazy Car Controller FHJ Schaltplan [Crazy Car Schematic](https://fhjoanneum-my.sharepoint.com/:b:/g/personal/florian_mayer_fh-joanneum_at/EfXYu-rqsLRErJbybsbN4AEB_RUMizJhwpb5D_ysimZehA?e=Ti7PtO)
- Fahrzeug aufgebockt, PC mit der Gegenstelle aus Einheit 6

**Wissensüberprüfung**

- Recherche: Was heißt präemptiv? Was ist eine Queue?
- Unterkapitel [FreeRTOS am MSP430](FreeRTOS.md)

> **VORSICHT:** Ab `alTasksCreate()` sind die Interrupts bis zum Start des Schedulers gesperrt. Alles, was Interrupts braucht (I2C, UART), muss vorher in `driverInit()` fertig sein. Testen Sie Start und Stopp nur mit aufgebocktem Fahrzeug.

> **Einheit 6 oder 7 läuft noch nicht?** Setzen Sie FreeRTOS trotzdem auf, im [Minimalaufbau](#minimalaufbau). Aufgabe 1 bis 3 gehen damit; Aufgabe 4 braucht Einheit 6, Aufgabe 5 braucht Einheit 7.

**Video**
 - folgt

### Durchzuführende Aufgaben
- [[AUFGABE] FreeRTOS einbinden](#aufgabe-freertos-einbinden)
- [[AUFGABE] Main und Tasks übernehmen](#aufgabe-main-und-tasks-übernehmen)
- [[AUFGABE] Start und Stopp einbinden](#aufgabe-start-und-stopp-einbinden)
- [[AUFGABE] receiveTask anlegen](#aufgabe-receivetask-anlegen)
- [[AUFGABE] driveTask anlegen](#aufgabe-drivetask-anlegen)

---

Bis Einheit 7 lief alles in einer Schleife in `main()`. Ab jetzt teilt FreeRTOS die Arbeit auf Tasks auf. Kernel, Port und die Tasks zum Messen und Senden sind vorgegeben. Drei Tasks schreiben Sie selbst: `startStopTask`, `receiveTask` und `driveTask`.

| Datei im Kapitelordner | kommt nach | eingebunden in | Ihre Aufgabe |
|---|---|---|---|
| `extLib/freeRTOS/` | Projektordner, **neben** `extLib/VL53L1X/` | Include-Pfade | einbinden |
| `HAL/halFreeRTOSHooks.c` | `HAL/` | wird vom Kernel aufgerufen | einbinden |
| `AL/alTasks.c/.h` | `AL/` | `main()` | TODO 1 bis 10 |
| `AL/alAlgorithm.c/.h` | `AL/` | `driveTask` | einbinden – Platzhalter bis Einheit 9 |

Nach jedem Kopieren **F5** im Projektbaum.

Die Tasks im AL hängen nicht am MSP430: Auf einem anderen Controller mit FreeRTOS bleiben `alTasks.c` und `alAlgorithm.c` gleich. Neu sind dort nur der Port und Ihre Treiber. ➡ [Was portabel ist](FreeRTOS.md#was-portabel-ist)

---

## Der Ablauf im Überblick

<p align="center">
  <img src="./media/ablaufUeberblick.png" alt="Überblick: nach dem Einschalten laufen Messen, Algorithmus und Senden zyklisch; START setzt das Fahren fort, STOPP hält es an" width="420">
</p>

So soll sich das Auto verhalten:

- **Nach dem Einschalten** misst es dauernd, alle 17 ms, und sendet die Werte alle 100 ms an den PC – auch im Stand.
- **START** über die Taste oder den PC lässt den Algorithmus laufen: Er bekommt jede neue Messung und lenkt und gibt Gas.
- **STOPP** über die Taste oder den PC hält den Algorithmus an und setzt Gas 0, Lenkung gerade und den Algorithmus zurück.

Jedes Kästchen im Bild ist ein Task. Alle Tasks dieser Einheit:

| Task | läuft | Priorität | tut | von |
|---|---|---|---|---|
| `fetchSensorsTask` | alle 17 ms | 3 | misst, legt die Messung in die `sensorQueue` | vorgegeben |
| `sendDataTask` | alle 100 ms | 1 | schickt vier Werte an den PC | vorgegeben |
| `demoTask` | alle 500 ms | 1 | Platzhalter für den Algorithmus: Lenkung pendelt | vorgegeben, bis Aufgabe 5 |
| `startStopTask` | bei jeder Taste | Ihre Wahl | führt START und STOPP aus | Aufgabe 3 |
| `receiveTask` | alle 20 ms | Ihre Wahl | holt Kommandos vom PC ab | Aufgabe 4 |
| `driveTask` | nach jeder Messung | Ihre Wahl | ruft den Algorithmus auf | Aufgabe 5 |

---

## Die Unterkapitel

Das Unterkapitel ➡ **[FreeRTOS am MSP430](FreeRTOS.md)** ist nach den Aufgaben gegliedert. Lesen Sie jeden Teil direkt vor seiner Aufgabe:

| vor | lesen |
|---|---|
| [[AUFGABE] FreeRTOS einbinden](#aufgabe-freertos-einbinden) | ➡ [Teil 1: FreeRTOS einbinden](FreeRTOS.md#teil-1-freertos-einbinden) |
| [[AUFGABE] Main und Tasks übernehmen](#aufgabe-main-und-tasks-übernehmen) | ➡ [Teil 2: Main und Tasks](FreeRTOS.md#teil-2-main-und-tasks) |
| [[AUFGABE] Start und Stopp einbinden](#aufgabe-start-und-stopp-einbinden) | ➡ [Teil 3: Start und Stopp](FreeRTOS.md#teil-3-start-und-stopp) |
| [[AUFGABE] receiveTask anlegen](#aufgabe-receivetask-anlegen) | ➡ [Teil 4: Kommandos vom PC](FreeRTOS.md#teil-4-kommandos-vom-pc) |
| [[AUFGABE] driveTask anlegen](#aufgabe-drivetask-anlegen) | ➡ [Teil 5: Ein eigener Task](FreeRTOS.md#teil-5-ein-eigener-task) |

Der Teil [Nachschlagen](FreeRTOS.md#nachschlagen) ist für später: Konfiguration, Stack, Debuggen, Fehlerbilder. Jeder Abschnitt dort führt mit ↩ zurück zur Aufgabe.

---

## FreeRTOS im Projekt

Kernel, Speicherverwaltung und Port für den MSP430X liegen in `extLib/freeRTOS/`, eingestellt wird in `freeRTOSConfig.h`. Den Takt für FreeRTOS, den **Tick**, liefert Timer A2 jede Millisekunde. Diesen Timer richtet FreeRTOS selbst ein – Sie setzen ihn nicht auf.

> **Vorher lesen:** ➡ [Teil 1: FreeRTOS einbinden](FreeRTOS.md#teil-1-freertos-einbinden)

### [AUFGABE] FreeRTOS einbinden

1. **Dateien übernehmen:** `extLib/freeRTOS/` in den Projektordner neben `extLib/VL53L1X/`, `halFreeRTOSHooks.c` nach `HAL/`.

2. **Include-Pfade:** *Properties → Build → MSP430 Compiler → Include Options* → hinzufügen:

   | Pfad | enthält |
   |---|---|
   | `${PROJECT_ROOT}/extLib/freeRTOS` | `freeRTOSConfig.h` |
   | `${PROJECT_ROOT}/extLib/freeRTOS/include` | `FreeRTOS.h`, `task.h`, `queue.h` |
   | `${PROJECT_ROOT}/extLib/freeRTOS/portable` | `portmacro.h`, `data_model.h` |

3. **Processor Options prüfen:** *Silicon version* `mspx`, *data model* `small`. Für diese Einstellung ist der Port geschrieben.

4. **Timer A2 freihalten:** In `halInit()` kein `TA2…`-Register setzen und keine eigene ISR auf `TIMER2_A0_VECTOR` schreiben. Den Timer richtet `vApplicationSetupTimerInterrupt()` in `halFreeRTOSHooks.c` ein, die ISR liegt im Port. ➡ [Was beim Start passiert](FreeRTOS.md#innen-vtaskstartscheduler-und-der-tick)

5. **Prüfen:** Das Projekt übersetzt ohne Fehler. Gestartet wird FreeRTOS erst in der nächsten Aufgabe. Bei Fehlern ➡ [Fehlerbilder](FreeRTOS.md#fehlerbilder).

---

## Main und Tasks

<p align="center">
  <img src="./media/mainBloecke.png" alt="main() als vier Blöcke: halInit, driverInit, alTasksCreate, vTaskStartScheduler; danach laufen nur noch Tasks" width="400">
</p>

`main()` besteht nur noch aus vier Aufrufen. Danach ist `main()` zu Ende, und die Tasks übernehmen.

| Block | was passiert | genauer |
|---|---|---|
| `halInit()` | wie bisher; am Ende werden die Interrupts frei | – |
| `driverInit()` | wie bisher; LCD, Kommunikation, Aktorik, ToF brauchen die Interrupts | – |
| `alTasksCreate()` | legt die Queues und alle Tasks an; der Fahr-Task startet angehalten | ➡ [Bild](FreeRTOS.md#innen-altaskscreate) |
| `vTaskStartScheduler()` | startet den Tick über Timer A2 und den ersten Task | ➡ [Bild](FreeRTOS.md#innen-vtaskstartscheduler-und-der-tick) |

> **Vorher lesen:** ➡ [Teil 2: Main und Tasks](FreeRTOS.md#teil-2-main-und-tasks)

### [AUFGABE] Main und Tasks übernehmen

1. **Dateien übernehmen:** `alTasks.c/.h` und `alAlgorithm.c/.h` nach `AL/`.

2. **`main()` ersetzen.** Die Hauptschleife aus Einheit 7 mit `delayMsBlocked()` entfällt; Ihre Includes bleiben:

   ```c
   #include "FreeRTOS.h"
   #include "task.h"
   #include "alTasks.h"

   void main(void)
   {
       halInit();                  // HAL komplett, Interrupts an
       driverInit();               // LCD, Com, ToF: alles vor dem Scheduler
       alTasksCreate();            // ab hier sind die Interrupts bis zum Start gesperrt
       vTaskStartScheduler();      // kehrt nie zurueck
       for (;;);                   // nur erreichbar, wenn der Heap nicht reicht
   }
   ```

3. **Queue-Variable für die Tasten anlegen** – in `halGeneral.c`, neben `CCButton`. `alTasks.c` braucht sie zum Übersetzen, verwendet wird sie in Aufgabe 3:

   ```c
   #include "FreeRTOS.h"
   #include "queue.h"

   QueueHandle_t buttonQueue = NULL;
   ```

4. <a id="minimalaufbau"></a>**Minimalaufbau – nur wenn Einheit 6 oder 7 noch nicht läuft.** In `alTasksCreate()` die Zeilen für Messen und Senden auskommentieren:

   ```c
   // xTaskCreate(fetchSensorsTask, "fetch", TASK_STACK_FETCH, NULL, TASK_PRIO_FETCH, NULL);
   // xTaskCreate(sendDataTask,     "send",  TASK_STACK_SEND,  NULL, TASK_PRIO_SEND,  NULL);
   ```

   Die Dateien aus Einheit 6 und 7 müssen trotzdem im Projekt sein, damit alles übersetzt – sie müssen nur noch nicht funktionieren. Hängt `driverInit()` bei den ToF-Sensoren, deren Initialisierung dort auskommentieren.

5. **Prüfen:**
   - Ein Breakpoint in `vApplicationSetupTimerInterrupt()` hält genau einmal an – der Tick wird eingerichtet.
   - Ein Breakpoint in `fetchSensorsTask` und in `sendDataTask` hält an, `alSensorData` ändert sich laufend, am PC kommen alle 100 ms vier Werte an.
   - Die Lenkung steht still: Der `demoTask` ist angelegt, aber angehalten, bis START kommt.

   Vor dem ersten Breakpoint ➡ [Debuggen mit FreeRTOS](FreeRTOS.md#debuggen-mit-freertos).

6. **[Meilensteinüberprüfung]** Warum muss `driverInit()` vor `alTasksCreate()` stehen? Warum liest `sendDataTask` die Variable `alSensorData` in einem kritischen Abschnitt?

---

## Start und Stopp

<p align="center">
  <img src="./media/startStoppAblauf.png" alt="Funktionsablauf Start und Stopp: Taste über Port-ISR und PC über receiveTask in die buttonQueue, startStopTask ruft alDriveStart oder alDriveStop auf" width="420">
</p>

So kommt eine Taste beim Fahr-Task an:

1. Die Taste löst wie in Einheit 2 den Port-Interrupt aus. Die Port-ISR legt zusätzlich die Nummer der Taste in die `buttonQueue`.
2. Der `startStopTask` wartet auf die `buttonQueue`. Er hat die höchste Priorität und läuft deshalb spätestens beim nächsten Tick, nach höchstens 1 ms.
3. Bei der Starttaste ruft er `alDriveStart()` auf, bei der Stopptaste `alDriveStop()`. Beide sind vorgegeben: START setzt den Fahr-Task fort, STOPP hält ihn an und setzt Gas 0, Lenkung gerade und den Algorithmus zurück.
4. Bis Aufgabe 5 ist der Fahr-Task der `demoTask`: Nach START pendelt die Lenkung.

Der rechte Strang im Bild, die Kommandos vom PC, folgt in Aufgabe 4. Er endet in derselben `buttonQueue`: Der PC „drückt“ die Taste.

> **Vorher lesen:** ➡ [Teil 3: Start und Stopp](FreeRTOS.md#teil-3-start-und-stopp)

### [AUFGABE] Start und Stopp einbinden

1. **TODO 1 – Werte festlegen** in `alTasks.h`:

   | Makro | Anforderung |
   |---|---|
   | `TASK_PRIO_STARTSTOP` | STOPP muss immer wirken, auch wenn alle anderen Tasks beschäftigt sind |
   | `TASK_STACK_STARTSTOP` | Startwert 120, danach ➡ [Stack prüfen](FreeRTOS.md#stack-prüfen) |

2. **TODO 2 – `buttonQueue` anlegen** in `alTasksCreate()`. Vorbild ist die Zeile darüber:

   ```c
   sensorQueue = xQueueCreate(1, sizeof(SensorData));      // ein Platz, immer der neueste Wert
   ```

   Die `buttonQueue` hat `BUTTON_QUEUE_LEN` Plätze zu je einem `unsigned char`.

3. **TODO 3 – Task anlegen** in `alTasksCreate()`. Vorbild ist:

   ```c
   xTaskCreate(fetchSensorsTask, "fetch", TASK_STACK_FETCH, NULL, TASK_PRIO_FETCH, NULL);
   ```

4. **Port-ISR ergänzen** – in `halGPIO.c`, an der Stelle, an der Sie `CCButton.button` setzen:

   ```c
   #include "FreeRTOS.h"
   #include "queue.h"

   extern QueueHandle_t buttonQueue;

   // am Anfang der ISR, bei den anderen Variablen:
   unsigned char button;

   // nach CCButton.active und CCButton.button:
   button = CCButton.button;                   // Kopie der Tastennummer
   if (buttonQueue != NULL)                    // erst nach alTasksCreate() vorhanden
   {
       xQueueSendFromISR(buttonQueue, &button, NULL);
   }
   ```

   ➡ [Warum so](FreeRTOS.md#aus-der-isr-in-die-queue)

5. **TODO 4 – `startStopTask()` nach diesem Diagramm schreiben** in `alTasks.c`:

   <p align="center">
     <img src="./media/startStopTaskAblauf.png" alt="Ablauf des startStopTask: auf buttonQueue warten, Starttaste: alDriveStart, Stopptaste: alDriveStop" width="400">
   </p>

   | Aufruf | wenn … | dann |
   |---|---|---|
   | `xQueueReceive(buttonQueue, &button, portMAX_DELAY)` | kehrt zurück, sobald eine Taste da ist | – |
   | `button` | Nummer der Starttaste | `alDriveStart()` |
   | `button` | Nummer der Stopptaste | `alDriveStop()` |

   Die Nummern sind die Werte, die Ihre ISR aus Einheit 2 in `CCButton.button` schreibt.

   ➡ [Wie aus dem Diagramm Code wird](FreeRTOS.md#ablauf-des-startstoptask)

6. **Prüfen:** Starttaste – die Lenkung pendelt. Stopptaste – sie steht gerade. Ein zweites START oder STOPP ändert nichts. Danach ➡ [Stack prüfen](FreeRTOS.md#stack-prüfen).

7. **[Meilensteinüberprüfung]** Warum eine Queue und kein Flag oder Semaphor? Was passiert, wenn die Taste prellt? Warum hält `alDriveStop()` den Fahr-Task an, *bevor* es Gas und Lenkung auf 0 setzt?

---

## Kommandos vom PC

Empfangen läuft im Hintergrund: Die UART-ISR aus Einheit 6 sammelt jedes Byte, sobald es ankommt, auch während ein Task läuft. `driverComReceive()` holt nur einen fertigen Frame ab und wartet nicht. Jemand muss die Funktion also regelmäßig aufrufen – das macht der `receiveTask` alle 20 ms.

Bei START und STOPP ruft er nicht selbst `alDriveStart()` oder `alDriveStop()` auf, sondern legt die passende Taste in die `buttonQueue`. Damit startet und stoppt immer nur der `startStopTask`, egal woher das Kommando kommt.

> **Vorher lesen:** ➡ [Teil 4: Kommandos vom PC](FreeRTOS.md#teil-4-kommandos-vom-pc)

### [AUFGABE] receiveTask anlegen

1. **TODO 5 – Werte festlegen** in `alTasks.h`:

   | Makro | Anforderung |
   |---|---|
   | `RECEIVE_PERIOD_MS` | ein Kommando wird spätestens nach 20 ms erkannt |
   | `TASK_PRIO_RECEIVE` | über `sendDataTask`, unter `fetchSensorsTask` |
   | `TASK_STACK_RECEIVE` | Startwert 150, danach ➡ [Stack prüfen](FreeRTOS.md#stack-prüfen) |

2. **TODO 6 – Task anlegen** in `alTasksCreate()`, wie in TODO 3.

3. **TODO 7 – `receiveTask()` nach diesem Diagramm schreiben** in `alTasks.c`. Vorbild für den festen Takt ist `fetchSensorsTask`:

   <p align="center">
     <img src="./media/receiveTaskAblauf.png" alt="Ablauf des receiveTask: alle 20 ms driverComReceive, bei START oder STOPP die Taste in die buttonQueue legen" width="400">
   </p>

   | Aufruf | wenn … | dann |
   |---|---|---|
   | `vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(RECEIVE_PERIOD_MS))` | – | wartet bis zum nächsten 20-ms-Zeitpunkt |
   | `driverComReceive(&cmd, &val)` | Rückgabe 1 | `cmd` auswerten, sonst nichts tun |
   | `cmd` | `CMD_START` | `button` = Ihre Starttaste, `xQueueSend(buttonQueue, &button, 0)` |
   | `cmd` | `CMD_STOP` | `button` = Ihre Stopptaste, `xQueueSend(buttonQueue, &button, 0)` |
   | `cmd` | `CMD_SPEED` | `driveSpeed = val`, höchstens `DRIVE_SPEED_MAX` |

   ➡ [Wie aus dem Diagramm Code wird](FreeRTOS.md#ablauf-des-receivetask)

4. **Prüfen:** Im Abschnitt *Kommando an das Auto schicken* von `crazyCarCom.m` (Einheit 6) `cmd = 1` (START) und danach `cmd = 2` (STOPP) schicken – die Lenkung pendelt und steht wie mit den Tasten. Taste und PC lassen sich mischen: START am PC, STOPP mit der Taste.

5. **[Meilensteinüberprüfung]** Warum legt der `receiveTask` eine Taste in die Queue, statt `alDriveStart()` selbst aufzurufen?

---

## Ein eigener Task: der Algorithmus

Der `driveTask` ersetzt den `demoTask`. Er wartet auf die nächste Messung in der `sensorQueue` und ruft dann den Algorithmus `driveControl()` auf – er läuft also genau so oft, wie gemessen wird. Zwischen STOPP und START ist er angehalten. In Einheit 9 ersetzen Sie nur `driveControl()`, der Task bleibt, wie er ist.

> **Vorher lesen:** ➡ [Teil 5: Ein eigener Task](FreeRTOS.md#teil-5-ein-eigener-task)

### [AUFGABE] driveTask anlegen

1. **TODO 8 – Werte festlegen** in `alTasks.h`:

   | Makro | Anforderung |
   |---|---|
   | `TASK_PRIO_DRIVE` | Fahren folgt direkt auf das Messen und wird von Empfangen und Senden nicht verzögert – STOPP muss es aber unterbrechen können |
   | `TASK_STACK_DRIVE` | Startwert 200, danach ➡ [Stack prüfen](FreeRTOS.md#stack-prüfen) |

2. **TODO 9 – `demoTask` durch `driveTask` ersetzen** in `alTasksCreate()`: Die Zeile mit `demoTask` wird zur Zeile mit `driveTask`, mit Name, Stack und Priorität aus TODO 8. Der letzte Parameter bleibt `&driveHandle` – über ihn halten `alDriveStart()` und `alDriveStop()` den Fahr-Task an und setzen ihn fort. Es darf nur einen Fahr-Task geben.

3. **TODO 10 – `driveTask()` nach diesem Diagramm schreiben** in `alTasks.c`:

   <p align="center">
     <img src="./media/driveTaskAblauf.png" alt="Ablauf des driveTask: auf sensorQueue warten, driveControl aufrufen" width="400">
   </p>

   | Aufruf | dann |
   |---|---|
   | `xQueueReceive(sensorQueue, &s, portMAX_DELAY)` | kehrt zurück, sobald eine neue Messung da ist |
   | `driveControl(s, driveSpeed)` | lenkt und gibt Gas |

   ➡ [Wie aus dem Diagramm Code wird](FreeRTOS.md#ablauf-des-drivetask)

4. **Prüfen, aufgebockt:** Starttaste – die Räder drehen. Eine Hand links oder rechts vor den ToF-Sensoren – die Lenkung weicht aus. Eine Hand vor dem mittleren Sensor – das Gas geht auf 0. Stopptaste – Räder und Lenkung stehen.

5. **Experiment – wenn die Zeit nicht reicht:** Setzen Sie an den Anfang von `driveControl()` vorübergehend `delayMsBlocked(20);` (dazu `#include "halUCS.h"`). Drücken Sie START, beobachten Sie den PC, schicken Sie dann STOPP vom PC und drücken Sie zuletzt die Stopptaste. Danach die Zeile wieder entfernen. ➡ [Wenn die Zeit nicht reicht](FreeRTOS.md#wenn-die-zeit-nicht-reicht)

6. **[Meilensteinüberprüfung]** Warum kommen im Experiment keine Werte mehr am PC an, und warum wirkt STOPP vom PC nicht, die Stopptaste aber schon? Was ändert sich nach der Stopptaste?

---

## Referenzen

- FreeRTOS Kernel V11.3.1, [freertos.org](https://www.freertos.org), Quellcode: [github.com/FreeRTOS/FreeRTOS-Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel)
- *MSP430x5xx and MSP430x6xx Family User Guide Rev. O* (SLAU208O), Kapitel Timer_A
- *MSP430F533x Mixed-Signal Microcontrollers* (SLAS721F), Interruptvektoren

[⬆ Zurück zum Hauptverzeichnis](../README.md#einheitsübersicht--aufgabenstellungen)
