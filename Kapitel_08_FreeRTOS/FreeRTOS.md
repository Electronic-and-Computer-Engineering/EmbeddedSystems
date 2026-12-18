[⬅ Zurück zu Einheit 8](README.md)
# FreeRTOS am MSP430

Dieses Unterkapitel erklärt nur, was im Labor verwendet wird. Die Codebeispiele stammen aus den Dateien, die Sie einbinden. Es ist nach den fünf Aufgaben gegliedert – lesen Sie jeden Teil direkt vor seiner Aufgabe:

| Teil | vor | Inhalt |
|---|---|---|
| [Teil 1](#teil-1-freertos-einbinden) | Aufgabe 1 | was FreeRTOS tut, was portabel ist, welche Dateien dazugehören |
| [Teil 2](#teil-2-main-und-tasks) | Aufgabe 2 | was in `main()` passiert, Tick und Timer A2, Tasks anlegen, Zustände, die vorgegebenen Tasks |
| [Teil 3](#teil-3-start-und-stopp) | Aufgabe 3 | Queue, aus der ISR in die Queue, Starten und Stoppen |
| [Teil 4](#teil-4-kommandos-vom-pc) | Aufgabe 4 | Empfangen im Hintergrund, `receiveTask` |
| [Teil 5](#teil-5-ein-eigener-task) | Aufgabe 5 | `driveTask`, Zeitablauf, Überlast |
| [Nachschlagen](#nachschlagen) | bei Bedarf | Konfiguration, Fehler-Hooks, Stack, Debuggen, Fehlerbilder |

Jeder Abschnitt endet mit ↩, das führt zurück zur Aufgabe im README.

## Inhalt
- [Teil 1: FreeRTOS einbinden](#teil-1-freertos-einbinden)
  - [Was FreeRTOS hier tut](#was-freertos-hier-tut)
  - [Was portabel ist](#was-portabel-ist)
  - [Die Dateien im Projekt](#die-dateien-im-projekt)
- [Teil 2: Main und Tasks](#teil-2-main-und-tasks)
  - [Innen: `alTasksCreate()`](#innen-altaskscreate)
  - [Innen: `vTaskStartScheduler()` und der Tick](#innen-vtaskstartscheduler-und-der-tick)
  - [Tasks anlegen](#tasks-anlegen)
  - [Zustände und Prioritäten](#zustände-und-prioritäten)
  - [Warten im festen Takt](#warten-im-festen-takt)
  - [Die vorgegebenen Tasks](#die-vorgegebenen-tasks)
  - [Kritischer Abschnitt](#kritischer-abschnitt)
- [Teil 3: Start und Stopp](#teil-3-start-und-stopp)
  - [Queue](#queue)
  - [Aus der ISR in die Queue](#aus-der-isr-in-die-queue)
  - [Starten und Stoppen](#starten-und-stoppen)
  - [Ablauf des `startStopTask`](#ablauf-des-startstoptask)
- [Teil 4: Kommandos vom PC](#teil-4-kommandos-vom-pc)
  - [Empfangen im Hintergrund](#empfangen-im-hintergrund)
  - [Ablauf des `receiveTask`](#ablauf-des-receivetask)
- [Teil 5: Ein eigener Task](#teil-5-ein-eigener-task)
  - [Ablauf des `driveTask`](#ablauf-des-drivetask)
  - [Der Zeitablauf](#der-zeitablauf)
  - [Wenn die Zeit nicht reicht](#wenn-die-zeit-nicht-reicht)
- [Nachschlagen](#nachschlagen)
  - [Die Konfiguration](#die-konfiguration)
  - [Fehler-Hooks](#fehler-hooks)
  - [Stack prüfen](#stack-prüfen)
  - [Debuggen mit FreeRTOS](#debuggen-mit-freertos)
  - [Was vorgegeben ist](#was-vorgegeben-ist)
  - [Fehlerbilder](#fehlerbilder)

---

## Teil 1: FreeRTOS einbinden

### Was FreeRTOS hier tut

Bis Einheit 7 hat eine einzige Schleife alles nacheinander erledigt, und ein langsamer Teil hat alle anderen aufgehalten. FreeRTOS teilt die Arbeit auf **Tasks** auf. Jeder Task ist eine eigene Endlosschleife mit eigenem Stack. Der **Scheduler** entscheidet, welcher Task gerade die CPU bekommt:

- Es läuft immer der Task mit der **höchsten Priorität**, der gerade arbeiten kann.
- Ein Task gibt die CPU ab, sobald er **wartet** – auf eine Zeit oder auf Daten in einer Queue.
- Wird ein Task mit höherer Priorität bereit, unterbricht er den laufenden sofort. Das heißt **präemptiv**.
- Den Takt gibt der **Tick**, ein Timer-Interrupt jede Millisekunde. Bei jedem Tick prüft der Scheduler, ob eine Wartezeit abgelaufen ist.

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden)

---

### Was portabel ist

<p align="center">
  <img src="./media/schichtenPortabel.png" alt="Schichten: AL und FreeRTOS-Kernel gleich auf jedem Controller, Port, Treiber und Hardware MSP430-spezifisch" width="400">
</p>

FreeRTOS gibt es für fast jeden Mikrocontroller, und die Aufrufe sind überall dieselben: `xTaskCreate()`, `vTaskDelayUntil()`, `xQueueReceive()`. Deshalb lassen sich zwei Schichten auf einen anderen Controller übertragen, ohne eine Zeile zu ändern:

- **AL:** `alTasks.c` und `alAlgorithm.c` rufen nur FreeRTOS und Ihre Driver-Funktionen auf. Gibt es auf dem neuen Controller dieselben Driver-Funktionen, bleiben Tasks und Algorithmus gleich.
- **FreeRTOS-Kernel:** `tasks.c`, `queue.c` und die anderen Kernel-Dateien sind in reinem C geschrieben.

MSP430-spezifisch ist alles darunter: der Port, die Einstellungen, die Hooks mit Timer A2 und Ihre Treiber. Genau diese Teile binden Sie in Aufgabe 1 ein.

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden)

---

### Die Dateien im Projekt

| Datei | Aufgabe |
|---|---|
| `tasks.c` | Scheduler, Tasks, Wartezeiten |
| `queue.c` | Queues |
| `list.c` | Listen, mit denen der Kernel Tasks verwaltet |
| `timers.c` | Software-Timer; im Labor nicht verwendet, der Kernel legt aber einen Timer-Task an |
| `heap_4.c` | Speicherverwaltung: Stacks und Queues kommen aus einem festen Heap |
| `freeRTOSConfig.h` | alle Einstellungen, siehe [Die Konfiguration](#die-konfiguration) |
| `include/` | Header: `FreeRTOS.h`, `task.h`, `queue.h` |
| `portable/port.c`, `portext.asm`, `portmacro.h`, `data_model.h` | Port für den MSP430X: Taskwechsel in Assembler, Tick-ISR, Datentypen |
| `HAL/halFreeRTOSHooks.c` | Ihre Seite: Timer A2 für den Tick einrichten, Fehler-Hooks |

`FreeRTOS.h` bindet `freeRTOSConfig.h` und `portmacro.h` ein. Deshalb braucht es alle drei Include-Pfade.

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden)

---

## Teil 2: Main und Tasks

`main()` besteht aus vier Blöcken – das Bild steht im README bei [Main und Tasks](README.md#main-und-tasks). `halInit()` und `driverInit()` kennen Sie aus Einheit 1 bis 7. Neu ist nur, **wann** die Interrupts frei sind: `halInit()` gibt sie am Ende frei, und `driverInit()` braucht sie, weil I2C und UART über Interrupts laufen. Die beiden neuen Blöcke zeigen die nächsten zwei Abschnitte von innen.

### Innen: `alTasksCreate()`

<p align="center">
  <img src="./media/tasksAnlegen.png" alt="alTasksCreate legt zwei Queues und fünf Tasks an und hält den Fahr-Task an" width="420">
</p>

`alTasksCreate()` legt alles an, was später läuft – Zeile für Zeile, von oben nach unten:

| Zeile | legt an | Aufgabe |
|---|---|---|
| `xQueueCreate()` | `sensorQueue`, ein Platz für eine Messung | vorgegeben |
| `xQueueCreate()` | `buttonQueue`, Plätze für Tasten | TODO 2 |
| `xTaskCreate()` | `fetchSensorsTask`, `sendDataTask` | vorgegeben |
| `xTaskCreate()` | den Fahr-Task: `demoTask`, ab Aufgabe 5 `driveTask` | vorgegeben, TODO 9 |
| `xTaskCreate()` | `startStopTask`, `receiveTask` | TODO 3, TODO 6 |
| `vTaskSuspend(driveHandle)` | – hält den Fahr-Task an, bis START kommt | vorgegeben |

Angelegt heißt noch nicht gelaufen: Die Tasks sind bereit, laufen aber erst nach `vTaskStartScheduler()`. Ab dem ersten FreeRTOS-Aufruf, hier `xQueueCreate()`, sind die Interrupts gesperrt. Der Grund liegt im Port: Diese Aufrufe arbeiten in einem kritischen Abschnitt, und dessen Zähler startet nicht bei 0. Erst der Scheduler setzt ihn auf 0 und gibt die Interrupts wieder frei.

Alles, was hier angelegt wird, kommt aus dem Heap: je Task ein Verwaltungsblock (TCB, etwa 60 Byte) und der Stack, dazu die Queues. Mit allen Tasks belegt das knapp 3 kB der 6 kB.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Innen: `vTaskStartScheduler()` und der Tick

<p align="center">
  <img src="./media/schedulerStart.png" alt="vTaskStartScheduler: Idle- und Timer-Task anlegen, Timer A2 einrichten, ersten Task starten; danach jede Millisekunde Timer A2, Tick-ISR, Scheduler, Task" width="400">
</p>

**Einmal beim Start** legt `vTaskStartScheduler()` zwei eigene Tasks an: den Idle-Task mit Priorität 0, der läuft, wenn sonst niemand will, und den Timer-Task. Dann ruft er `vApplicationSetupTimerInterrupt()` auf und startet den ersten Task. Die Funktion kehrt nie zurück.

**Müssen Sie den Timer selbst aufsetzen? Nein.** Den Timer für den Tick legt die Anwendung fest – hier Timer A2. Eingerichtet wird er in `halFreeRTOSHooks.c`, aufgerufen vom Scheduler:

```c
void vApplicationSetupTimerInterrupt(void)
{
    TA2CCR0  = (SMCLK_FREQU / configTICK_RATE_HZ) - 1;      // 2499 -> 1 ms
    TA2CCTL0 = CCIE;                                        // Interrupt bei CCR0
    TA2CTL   = TASSEL__SMCLK | MC__UP | TACLR;              // SMCLK, Up-Mode, starten
}
```

Das Prinzip kennen Sie aus Einheit 3: Up-Mode, CCR0 als Periode, Interrupt bei CCR0. Nur die ISR schreiben Sie diesmal nicht selbst – sie liegt im Port, weil sie zwischen Tasks umschalten muss.

**Danach jede Millisekunde:** Timer A2 erreicht 2499 und löst den CCR0-Interrupt aus. Die Tick-ISR im Port zählt den Tickzähler um 1 weiter. Der Scheduler prüft, für welche Tasks die Wartezeit abgelaufen ist, und macht sie bereit. Ist ein bereiter Task höher priorisiert als der laufende, wechselt er sofort.

Die Timer im Projekt nach Einheit 8:

| Timer | Einheit | Aufgabe |
|---|---|---|
| Timer A0 | 4 | Drehzahl messen |
| Timer A1 | 4 | PWM für Lenkung und Gas |
| Timer B0 | 3, 7 | seit Einheit 7: löst den ADC mit 120 Hz aus |
| Timer A2 | 8 | Tick für FreeRTOS – nur für FreeRTOS |

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden) · [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Tasks anlegen

Ein Task besteht aus zwei Teilen: der **Task-Funktion** und dem **Aufruf, der sie anlegt**. Das Muster zeigt `fetchSensorsTask` aus `alTasks.c`:

```c
void fetchSensorsTask(void *pvParameters)
{
    SensorData s;
    TickType_t lastWake = xTaskGetTickCount();             // Startzeitpunkt merken

    (void)pvParameters;

    for (;;)
    {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FETCH_PERIOD_MS));   // fester Takt

        s = driverSensorsFetch();                           // Einheit 7

        alSensorData = s;                                   // Kopie fuer sendDataTask
        xQueueOverwrite(sensorQueue, &s);                   // weckt driveTask
    }
}
```

| Teil | hier | Regel |
|---|---|---|
| Signatur | `void fetchSensorsTask(void *pvParameters)` | immer `void` mit einem `void *`-Parameter |
| vor der Schleife | `lastWake`, lokale Variablen | läuft einmal, wenn der Task zum ersten Mal drankommt |
| `(void)pvParameters;` | | Parameter nicht benutzt – verhindert eine Warnung |
| `for (;;)` | | Endlosschleife; die Funktion kehrt nie zurück |
| Warten | `vTaskDelayUntil()` | **in jedem Durchlauf**, sonst kommt kein Task niedrigerer Priorität mehr dran |
| Arbeiten | `driverSensorsFetch()` … | normale Funktionsaufrufe |

Angelegt wird der Task in `alTasksCreate()`:

```c
xTaskCreate(fetchSensorsTask, "fetch", TASK_STACK_FETCH, NULL, TASK_PRIO_FETCH, NULL);
```

| Parameter | hier | Bedeutung |
|---|---|---|
| Funktion | `fetchSensorsTask` | die Task-Funktion |
| Name | `"fetch"` | nur für den Debugger, höchstens 11 Zeichen |
| Stack | `TASK_STACK_FETCH` | Stackgröße in Words (1 Word = 2 Byte), in `alTasks.h` |
| Parameter | `NULL` | wird als `pvParameters` übergeben, im Labor nicht benutzt |
| Priorität | `TASK_PRIO_FETCH` | 1 bis 4; 0 hat der Idle-Task, in `alTasks.h` |
| Handle | `NULL` oder `&driveHandle` | Der Handle ist der Name des Tasks für spätere Aufrufe. `xTaskCreate()` schreibt ihn in die Variable, deren Adresse Sie übergeben. Nötig nur, wenn man den Task später ansprechen will – beim Fahr-Task, um ihn mit `vTaskSuspend()` anzuhalten und mit `vTaskResume()` fortzusetzen. |

**Einen neuen Task hinzufügen** heißt also immer:

1. Takt, Stack und Priorität als `#define` in `alTasks.h`, dazu der Prototyp.
2. Die Task-Funktion nach dem Muster oben in `alTasks.c`.
3. Eine Zeile `xTaskCreate()` in `alTasksCreate()`.

Genau so entstehen `startStopTask`, `receiveTask` und `driveTask` in Aufgabe 3 bis 5.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Zustände und Prioritäten

<p align="center">
  <img src="./media/taskZustaende.png" alt="Task-Zustände Ready, Running, Blocked, Suspended und die Aufrufe, die sie wechseln" width="400">
</p>

| Zustand | Bedeutung |
|---|---|
| **Running** | hat die CPU – immer genau ein Task |
| **Ready** | könnte arbeiten, ein anderer mit gleicher oder höherer Priorität ist dran |
| **Blocked** | wartet auf eine Zeit oder auf Daten und braucht keine CPU |
| **Suspended** | angehalten mit `vTaskSuspend()`, läuft erst nach `vTaskResume()` wieder |

Daraus folgen drei Regeln:

- **Jeder Task muss warten.** Ein Task, der nie wartet, bleibt Running, und alle Tasks mit niedrigerer Priorität kommen nie mehr dran – auch der Idle-Task nicht.
- **Gleiche Priorität teilt sich die CPU.** Sind zwei Tasks gleicher Priorität bereit, wechselt der Scheduler bei jedem Tick.
- **Höhere Priorität heißt nicht wichtiger, sondern: darf unterbrechen.** Ein Task mit hoher Priorität, der fast immer wartet, stört niemanden – und ist sofort da, wenn er gebraucht wird.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Warten im festen Takt

Aus `fetchSensorsTask`:

```c
TickType_t lastWake = xTaskGetTickCount();             // Startzeitpunkt merken
...
vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FETCH_PERIOD_MS));   // fester Takt
```

`pdMS_TO_TICKS()` rechnet Millisekunden in Ticks um; bei 1000 Hz ist das dieselbe Zahl.

`vTaskDelayUntil()` wartet bis zu einem **festen Zeitpunkt**: `lastWake` plus Periode. Danach setzt es `lastWake` selbst weiter. Wie lange die Arbeit dauert, spielt keine Rolle – der Task startet genau alle 17 ms.

`vTaskDelay()` wartet dagegen eine Zeit **ab jetzt**. Die Periode ist dann Wartezeit plus Dauer der Arbeit. Der `demoTask` verwendet es trotzdem, aus gutem Grund: Er wird angehalten und fortgesetzt. Nach einer langen Pause liegt `lastWake` weit zurück, und `vTaskDelayUntil()` würde die versäumten Durchläufe ohne Warten nachholen – die Lenkung würde ein paar Mal hintereinander zucken. `vTaskDelay()` fängt einfach neu an.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Die vorgegebenen Tasks

**`fetchSensorsTask`** – alle 17 ms, Priorität 3. Holt mit `driverSensorsFetch()` alle Messwerte aus Einheit 7, legt sie in die `sensorQueue` für den `driveTask` und kopiert sie nach `alSensorData` für den `sendDataTask`. Der Code steht oben bei [Tasks anlegen](#tasks-anlegen).

**`sendDataTask`** – alle 100 ms, Priorität 1. Kopiert `alSensorData` und schickt ToF links, Mitte, rechts und die Batteriespannung an den PC:

```c
taskENTER_CRITICAL();                               // fetchSensorsTask darf jetzt
s = alSensorData;                                   // nicht dazwischenschreiben
taskEXIT_CRITICAL();

values[0] = s.tofLeft;                              // Reihenfolge wie am PC
values[1] = s.tofMid;
values[2] = s.tofRight;
values[3] = s.uBatMv;

driverComSend(values);                              // Einheit 6
```

**`demoTask`** – Platzhalter für den Fahr-Task bis Aufgabe 5. Braucht weder Sensoren noch UART, nur die Aktorik aus Einheit 4. Er läuft nur zwischen START und STOPP und lenkt dann alle 500 ms abwechselnd nach links und rechts:

```c
vTaskDelay(pdMS_TO_TICKS(DEMO_PERIOD_MS));          // kein fester Takt noetig
steer = -steer;                                     // links, rechts, links ...
driverSetSteering(steer);                           // Einheit 4
```

**`driveControl()`** in `alAlgorithm.c` ist kein Task, sondern der Platzhalter für den Fahralgorithmus bis Einheit 9. Er lenkt nach der Differenz der ToF-Abstände links und rechts, fährt mit konstantem Gas und hält vor einem Hindernis an. Er kennt FreeRTOS nicht – der Algorithmus bleibt eine normale Funktion und lässt sich ohne Tasks testen.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Kritischer Abschnitt

`alSensorData` ist eine Struktur aus acht Werten, also 16 Byte. `fetchSensorsTask` schreibt sie, `sendDataTask` liest sie. Würde `fetchSensorsTask` (Priorität 3) den `sendDataTask` (Priorität 1) mitten im Kopieren unterbrechen, hätte `sendDataTask` halb alte und halb neue Werte.

`taskENTER_CRITICAL()` sperrt die Interrupts und damit auch den Tick, `taskEXIT_CRITICAL()` gibt sie wieder frei. Dazwischen gibt es keinen Taskwechsel. Der Abschnitt muss deshalb so kurz wie möglich sein – eine Kopie, keine Berechnung, kein Senden.

`driveSpeed` braucht keinen kritischen Abschnitt: Es ist ein Byte, und ein Byte liest und schreibt der MSP430 in einem Befehl.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

## Teil 3: Start und Stopp

### Queue

Eine Queue ist eine Warteschlange zwischen Tasks – oder zwischen einer ISR und einem Task. Einer legt hinein, ein anderer holt heraus. Die Queue **kopiert** dabei die Daten, der Empfänger bekommt seine eigene Kopie.

| Aufruf | tut |
|---|---|
| `xQueueCreate(laenge, groesse)` | legt eine Queue mit `laenge` Plätzen zu je `groesse` Byte an |
| `xQueueSend(queue, &wert, 0)` | legt `wert` hinten an; ist sie voll, wird nicht gewartet und nichts eingetragen |
| `xQueueOverwrite(queue, &wert)` | nur für Länge 1: überschreibt, was drin ist |
| `xQueueReceive(queue, &wert, portMAX_DELAY)` | wartet, bis etwas drin ist, und holt den ältesten Eintrag heraus |

Wer mit `xQueueReceive()` wartet, ist Blocked und braucht keine CPU. Kommt ein Eintrag, wird er sofort bereit. Die Queue überträgt also Daten **und** weckt den Empfänger.

Im Projekt gibt es zwei Queues:

| Queue | Länge | wer legt hinein | wer holt heraus |
|---|---|---|---|
| `sensorQueue` | 1, wird überschrieben | `fetchSensorsTask` | `driveTask` – bekommt immer die neueste Messung |
| `buttonQueue` | `BUTTON_QUEUE_LEN` = 4 | Port-ISR und `receiveTask` | `startStopTask` – eine Taste nach der anderen |

**Warum für die Tasten eine Queue und kein Flag oder Semaphor?** Ein Flag wie `CCButton.active` müsste ein Task dauernd abfragen – er würde nie warten. Ein Semaphor ist ein Signal ohne Inhalt, das nur meldet, *dass* etwas passiert ist. Die Queue meldet auch, *welche* Taste – und sammelt mehrere Quellen an einer Stelle: Die Port-ISR und der `receiveTask` legen hinein, nur der `startStopTask` holt heraus.

↩ Zurück zu [[AUFGABE] Start und Stopp einbinden](README.md#aufgabe-start-und-stopp-einbinden)

---

### Aus der ISR in die Queue

```c
unsigned char button;                           // am Anfang der ISR
...
button = CCButton.button;                       // Kopie der Tastennummer
if (buttonQueue != NULL)                        // erst nach alTasksCreate() vorhanden
{
    xQueueSendFromISR(buttonQueue, &button, NULL);
}
```

**In einer ISR immer die `FromISR`-Variante.** Eine ISR darf nie warten. `xQueueSend()` könnte das, `xQueueSendFromISR()` nie: Ist die Queue voll, geht der Eintrag verloren.

**Warum eine Kopie?** `CCButton` ist `volatile`, und `xQueueSendFromISR()` nimmt nur einen gewöhnlichen Zeiger. Die lokale Variable `button` ist der einfachste Weg.

**Der dritte Parameter ist `NULL`.** Damit wechselt FreeRTOS nicht schon am Ende der ISR zum geweckten Task, sondern erst beim nächsten Tick – spätestens nach 1 ms. Für eine Taste ist das schnell genug, und die ISR bleibt eine ganz normale ISR aus Einheit 2.

**Die Abfrage `buttonQueue != NULL`** schützt die Zeit zwischen `halInit()` und `alTasksCreate()`. Die Interrupts sind dann schon frei, die Queue existiert aber noch nicht.

**Prellen.** Eine prellende Taste löst die ISR mehrmals aus, und jedes Mal landet ein Eintrag in der Queue. Das schadet nicht: `alDriveStart()` und `alDriveStop()` tun beim zweiten Aufruf nichts mehr. Ist die Queue voll, gehen weitere Preller verloren.

↩ Zurück zu [[AUFGABE] Start und Stopp einbinden](README.md#aufgabe-start-und-stopp-einbinden)

---

### Starten und Stoppen

STOPP muss sofort wirken: Motor aus, Lenkung gerade, Algorithmus zurück auf Anfang. Ein Flag, das der Fahr-Task beim nächsten Durchlauf liest, reicht dafür nicht. Stattdessen wird der Fahr-Task **angehalten** – mit `vTaskSuspend()` über seinen Handle `driveHandle`. Beides erledigen zwei vorgegebene Funktionen in `alTasks.c`:

```c
void alDriveStart(void)
{
    if (driveRunning) return;                               // laeuft schon: nichts tun

    driveReset();                                           // Algorithmus von vorn
    driveRunning = 1;
    vTaskResume(driveHandle);                               // zuletzt: ab jetzt wird gefahren
}

void alDriveStop(void)
{
    if (!driveRunning) return;                              // steht schon: nichts tun

    vTaskSuspend(driveHandle);                              // zuerst: Fahr-Task schreibt nicht mehr
    driveRunning = 0;
    driverSetThrottle(0);                                   // Motor aus
    driverSetSteering(0);                                   // Lenkung gerade
    driveReset();                                           // Algorithmus zuruecksetzen
}
```

Worauf es ankommt:

- **Einmalig.** `driveRunning` merkt sich, ob gefahren wird. Ein zweites START oder STOPP tut nichts – auch nicht bei prellenden Tasten.
- **Die Reihenfolge.** STOPP hält zuerst den Fahr-Task an und setzt *danach* Gas und Lenkung auf 0. Andersherum könnte der Fahr-Task mitten in `driveControl()` stehen und die 0 gleich wieder überschreiben. START setzt zuerst zurück und lässt den Fahr-Task *zuletzt* weiterlaufen.
- **Nur ein Aufrufer.** Beide Funktionen ruft ausschließlich der `startStopTask` auf. Würden auch andere Tasks sie aufrufen, könnten sie sich gegenseitig unterbrechen – im ungünstigsten Fall fährt das Auto nach STOPP weiter. Deshalb legt auch der `receiveTask` nur eine Taste in die Queue.
- **`driveReset()`** in `alAlgorithm.c` ist jetzt noch leer. In Einheit 9 setzt es den Zustand Ihres Algorithmus zurück.

↩ Zurück zu [[AUFGABE] Start und Stopp einbinden](README.md#aufgabe-start-und-stopp-einbinden)

---

### Ablauf des `startStopTask`

Das Diagramm im README bei TODO 4 ist die Vorlage. Jeder Block wird zu einem Stück Code:

| Block | Code |
|---|---|
| `xQueueReceive(…)` | ein Aufruf; danach steht die Tastennummer in `button` |
| Starttaste? | `if (button == …)` mit Ihrer Starttaste aus Einheit 2, dann `alDriveStart()` |
| Stopptaste? | `if (button == …)` mit Ihrer Stopptaste, dann `alDriveStop()` |
| Pfeil zurück nach oben | Ende des Schleifenkörpers von `for (;;)` |

Der Task wartet ohne Zeitgrenze (`portMAX_DELAY`): Ohne Taste gibt es für ihn nichts zu tun. Deshalb stört seine hohe Priorität niemanden.

↩ Zurück zu [[AUFGABE] Start und Stopp einbinden](README.md#aufgabe-start-und-stopp-einbinden)

---

## Teil 4: Kommandos vom PC

### Empfangen im Hintergrund

Das Empfangen kennen Sie aus Einheit 6, und unter FreeRTOS ändert sich daran nichts:

- Die UART-ISR (`USCI_A1_VECTOR`) sammelt jedes Byte, sobald es ankommt. Eine ISR unterbricht jeden Task, dafür muss FreeRTOS nichts tun.
- Ist ein Frame vollständig, setzt die ISR `uartRxComplete = 1`.
- `driverComReceive()` holt einen fertigen Frame ab und liefert 1. Ist keiner da, liefert es 0 – es wartet nicht.

Unter FreeRTOS muss nur **jemand regelmäßig nachfragen**. Das ist der `receiveTask`, alle 20 ms. Ein Kommando wird also spätestens nach 20 ms erkannt.

Es gibt nur einen Puffer für einen Frame. Kommt ein zweiter, bevor der erste abgeholt ist, überschreibt er ihn. Bei 20 ms und Kommandos, die ein Mensch schickt, spielt das keine Rolle.

↩ Zurück zu [[AUFGABE] receiveTask anlegen](README.md#aufgabe-receivetask-anlegen)

---

### Ablauf des `receiveTask`

Das Diagramm im README bei TODO 7 ist die Vorlage. Der Task ist ein periodischer Task wie `fetchSensorsTask`:

| | `fetchSensorsTask` | `receiveTask` |
|---|---|---|
| wartet mit | `vTaskDelayUntil(&lastWake, … FETCH_PERIOD_MS)` | `vTaskDelayUntil(&lastWake, … RECEIVE_PERIOD_MS)` |
| arbeitet | `driverSensorsFetch()` | `driverComReceive(&cmd, &val)`, bei 1 ein `switch (cmd)` |
| Ergebnis | in die `sensorQueue` | START und STOPP als Taste in die `buttonQueue`, SPEED nach `driveSpeed` |

**Der PC drückt die Taste.** Bei `CMD_START` legt der Task die Nummer Ihrer Starttaste in die `buttonQueue`, bei `CMD_STOP` die der Stopptaste. Für den `startStopTask` sieht ein Kommando vom PC genauso aus wie ein Tastendruck.

**`xQueueSend(buttonQueue, &button, 0)`:** Die 0 heißt, nicht warten, wenn die Queue voll ist. Der `receiveTask` soll seinen 20-ms-Takt nicht verlieren.

↩ Zurück zu [[AUFGABE] receiveTask anlegen](README.md#aufgabe-receivetask-anlegen)

---

## Teil 5: Ein eigener Task

### Ablauf des `driveTask`

Das Diagramm im README bei TODO 10 ist die Vorlage. Der Task ist ein ereignisgesteuerter Task wie der `startStopTask` – nur wartet er auf Messungen statt auf Tasten:

| | `startStopTask` | `driveTask` |
|---|---|---|
| wartet mit | `xQueueReceive(buttonQueue, &button, portMAX_DELAY)` | `xQueueReceive(sensorQueue, &s, portMAX_DELAY)` |
| läuft | bei jeder Taste | nach jeder Messung, also alle 17 ms |
| arbeitet | `alDriveStart()` oder `alDriveStop()` | `driveControl(s, driveSpeed)` |

Die `sensorQueue` hat Länge 1 und wird überschrieben. Der `driveTask` bekommt deshalb immer die neueste Messung und braucht keinen eigenen Takt und keinen kritischen Abschnitt.

Zwischen STOPP und START ist der `driveTask` Suspended. Wird er fortgesetzt, holt er die nächste Messung aus der Queue und fährt weiter.

↩ Zurück zu [[AUFGABE] driveTask anlegen](README.md#aufgabe-drivetask-anlegen)

---

### Der Zeitablauf

<p align="center">
  <img src="./media/zeitablauf.png" alt="Zeitablauf über 100 ms, Zeit nach unten: fetch und drive alle 17 ms, recv alle 20 ms, send einmal, start nach der Taste, sonst Idle" width="420">
</p>

Die Zeit läuft nach unten, jede Spalte ist ein Task. `fetch` und `drive` laufen alle 17 ms direkt nacheinander, `recv` alle 20 ms, `send` einmal in 100 ms. Nach der Taste läuft `start` beim nächsten Tick. Die meiste Zeit läuft der Idle-Task: Die CPU hat noch viel Luft für den Fahralgorithmus in Einheit 9.

↩ Zurück zu [[AUFGABE] driveTask anlegen](README.md#aufgabe-drivetask-anlegen)

---

### Wenn die Zeit nicht reicht

<p align="center">
  <img src="./media/zeitablaufUeberlast.png" alt="Überlast: drive braucht 20 ms, gemessen wird alle 17 ms; recv und send kommen nicht dran; nach der Stopptaste ist drive angehalten" width="420">
</p>

Im Experiment braucht `driveControl()` 20 ms, gemessen wird aber alle 17 ms. Wenn der `driveTask` fertig ist, liegt schon die nächste Messung in der Queue – er wartet nie mehr. Zusammen mit `fetchSensorsTask` belegt er mit Priorität 3 die ganze CPU:

- Der `receiveTask` (Priorität 2) und der `sendDataTask` (Priorität 1) kommen nicht dran. Am PC kommt nichts an, und STOPP vom PC bleibt ungelesen.
- Der `startStopTask` hat Priorität 4 und kommt trotzdem dran. **Die Stopptaste wirkt** und hält den `driveTask` an.
- Danach ist die CPU wieder frei: `recv` und `send` holen auf, und der Idle-Task läuft wieder.

Daraus folgen zwei Regeln. Der Algorithmus muss schneller sein als die Messperiode. Und was immer wirken muss, bekommt eine höhere Priorität als alles, was sich verrechnen kann.

↩ Zurück zu [[AUFGABE] driveTask anlegen](README.md#aufgabe-drivetask-anlegen)

---

## Nachschlagen

Nicht vorab lesen – erst, wenn Sie etwas einstellen wollen oder etwas nicht läuft.

### Die Konfiguration

`freeRTOSConfig.h` ist vorgegeben. Die Einstellungen, die Sie kennen sollten:

| Einstellung | Wert | Bedeutung |
|---|---|---|
| `configUSE_PREEMPTION` | 1 | präemptiv: höhere Priorität unterbricht sofort |
| `configCPU_CLOCK_HZ` | `MCLK_FREQU` (20 MHz) | aus `halUCS.h` |
| `configTICK_RATE_HZ` | 1000 | Tick jede Millisekunde, 1 Tick = 1 ms |
| `configMAX_PRIORITIES` | 5 | Prioritäten 0 bis 4; 0 hat der Idle-Task |
| `configMINIMAL_STACK_SIZE` | 90 | Stack des Idle-Tasks in Words |
| `configTOTAL_HEAP_SIZE` | 6 kB | von 18 kB RAM |
| `configUSE_16_BIT_TICKS` | 1 | Tickzähler mit 16 Bit, passt zum MSP430 |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | prüft bei jedem Taskwechsel, ob ein Stack übergelaufen ist |
| `configUSE_MALLOC_FAILED_HOOK` | 1 | meldet, wenn der Heap nicht reicht |
| `INCLUDE_vTaskSuspend` | 1 | erlaubt `vTaskSuspend()` und `vTaskResume()` |
| `configTICK_VECTOR` | `TIMER2_A0_VECTOR` | Tick über Timer A2, CCR0 |
| `configASSERT(x)` | Interrupts aus, Endlosschleife | hält bei einem Programmierfehler an |

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden)

---

### Fehler-Hooks

Zwei Funktionen in `halFreeRTOSHooks.c` ruft der Kernel auf, wenn etwas schiefgeht. Selbst aufgerufen wird keine davon.

| Funktion | wird aufgerufen | tut |
|---|---|---|
| `vApplicationStackOverflowHook()` | wenn ein Stack übergelaufen ist | Interrupts aus, Endlosschleife – hier einen Breakpoint setzen; `pcTaskName` nennt den Task |
| `vApplicationMallocFailedHook()` | wenn der Heap nicht reicht | Interrupts aus, Endlosschleife |

↩ Zurück zu [[AUFGABE] FreeRTOS einbinden](README.md#aufgabe-freertos-einbinden)

---

### Stack prüfen

Wie viel Stack ein Task braucht, lässt sich schwer vorausberechnen. FreeRTOS füllt jeden Stack beim Anlegen mit einem Muster und kann nachsehen, wie viel davon nie überschrieben wurde:

```c
UBaseType_t frei = uxTaskGetStackHighWaterMark(NULL);   // NULL = dieser Task, Ergebnis in Words
```

Den Aufruf vorübergehend in die Schleife des Tasks setzen und `frei` im Debugger beobachten, während der Task alles tut, was er kann – also Tasten drücken, Kommandos schicken, fahren. Bleiben weniger als etwa 20 Words frei, den Stack vergrößern; bleiben sehr viele frei, darf er kleiner werden.

↩ Zurück zu [[AUFGABE] Start und Stopp einbinden](README.md#aufgabe-start-und-stopp-einbinden) · [[AUFGABE] receiveTask anlegen](README.md#aufgabe-receivetask-anlegen) · [[AUFGABE] driveTask anlegen](README.md#aufgabe-drivetask-anlegen)

---

### Debuggen mit FreeRTOS

**Am Breakpoint steht der ganze Controller, auch der Tick.** Für FreeRTOS vergeht in dieser Zeit keine Zeit. Was von außen kommt, zum Beispiel Bytes vom PC, kann dabei verloren gehen.

**Kein Einzelschritt über einen wartenden Aufruf.** Ein *Step Over* über `vTaskDelayUntil()` oder `xQueueReceive()` landet im Kernel oder in einem anderen Task. Setzen Sie stattdessen einen Breakpoint in die Zeile nach dem Aufruf und lassen Sie mit *Resume* (F8) weiterlaufen.

**Welcher Task gerade läuft**, zeigt der Breakpoint selbst: Er steht in dessen Funktion. Gemeinsame Daten wie `alSensorData` oder `driveSpeed` beobachten Sie im Expressions-Fenster.

↩ Zurück zu [[AUFGABE] Main und Tasks übernehmen](README.md#aufgabe-main-und-tasks-übernehmen)

---

### Was vorgegeben ist

| Datei | vorgegeben | selbst |
|---|---|---|
| `extLib/freeRTOS/` | vollständig | – |
| `halFreeRTOSHooks.c` | vollständig | – |
| `alTasks.h` | Takte, Stacks, Prioritäten der vorgegebenen Tasks; Kommandos | TODO 1, 5, 8 |
| `alTasks.c` | `alDriveStart()`, `alDriveStop()`, `fetchSensorsTask`, `sendDataTask`, `demoTask`, `alTasksCreate()` bis auf die TODOs | TODO 2 bis 4, 6, 7, 9, 10 |
| `alAlgorithm.c/.h` | vollständig, Platzhalter bis Einheit 9 | – |
| `halGeneral.c` | aus Einheit 2 | `buttonQueue` anlegen |
| Port-ISR in `halGPIO.c` | aus Einheit 2 | Taste in die `buttonQueue` legen |

↩ Zurück zum [Inhalt von Einheit 8](README.md#inhalt)

---

### Fehlerbilder

| Beobachtung | Ursache |
|---|---|
| Linkerfehler: `TIMER2_A0_VECTOR` doppelt | eigene ISR auf Timer A2 – entfernen |
| `FreeRTOS.h` oder `freeRTOSConfig.h` nicht gefunden | Include-Pfad fehlt |
| Linkerfehler: `buttonQueue` nicht definiert | Schritt 3 in Aufgabe 2 fehlt |
| Programm hängt in `driverTofInit()` | `driverInit()` steht nach `alTasksCreate()` – die Interrupts sind gesperrt |
| Programm steht in `for (;;);` in `main()` | Heap zu klein: Stacks verkleinern |
| Programm steht in `vApplicationMallocFailedHook()` | Heap zu klein |
| Programm steht in `vApplicationStackOverflowHook()` | Stack des Tasks `pcTaskName` zu klein |
| Programm steht in `configASSERT` | Aufruf mit ungültigem Handle, z. B. `buttonQueue` nicht angelegt oder Task-Priorität 0 bzw. größer als 4 |
| Lenkung pendelt nicht nach START | `startStopTask` nicht angelegt, Taste nicht in der Queue, oder falsche Tastennummer im Vergleich |
| `sendDataTask` sendet nicht mehr | ein Task höherer Priorität wartet nie – fehlt in einem Task das Warten? Oder Überlast: ➡ [Wenn die Zeit nicht reicht](#wenn-die-zeit-nicht-reicht) |
| Kommandos vom PC ohne Wirkung | `receiveTask` nicht angelegt, `RECEIVE_PERIOD_MS` ist 0, oder `driverComReceive()` aus Einheit 6 erkennt den Frame nicht |
| Räder drehen nach START nicht | `driveTask` nicht angelegt, `demoTask` noch aktiv, oder `tofMid` kleiner als `DRIVE_STOP_DIST` |
| Lenkung arbeitet falsch herum | Vorzeichen von `DRIVE_KP` umdrehen |

↩ Zurück zum [Inhalt von Einheit 8](README.md#inhalt)
