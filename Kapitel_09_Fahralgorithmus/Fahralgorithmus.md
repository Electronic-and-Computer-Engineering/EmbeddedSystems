[⬅ Zurück zu Einheit 9](README.md)
# Fahralgorithmus am MSP430

Tipps für einen eigenen Fahralgorithmus. Jeder Abschnitt steht für sich. Die Codebeispiele stammen aus dem Beispiel-Wandfolger in `AL/` und aus dem Wandfolger in CrazyCarSim. Jeder Abschnitt endet mit ↩, das führt zurück zur [Übersicht im README](README.md#tipps-im-überblick).

## Inhalt
- [Rechnen ohne float](#rechnen-ohne-float)
- [Was der Algorithmus sieht](#was-der-algorithmus-sieht)
- [Fahrzeug und Simulator](#fahrzeug-und-simulator)
- [Mitte halten oder Wand folgen?](#mitte-halten-oder-wand-folgen)
- [Kurven erkennen](#kurven-erkennen)
  - [Drei Situationen](#drei-situationen)
  - [Der Zustandsautomat](#der-zustandsautomat)
  - [Hysterese](#hysterese)
  - [Wann lohnen sich Zustände?](#wann-lohnen-sich-zustände)
  - [Welche Wand? Der Start](#welche-wand-der-start)
  - [Festfahren und Befreien](#festfahren-und-befreien)
  - [Deadlock](#deadlock)
- [Streckenelemente](#streckenelemente)
  - [Geradeaus fahren](#geradeaus-fahren)
  - [90°-Kurve](#90-kurve)
  - [Enge 180°-Kehre](#enge-180-kehre)
  - [180° mit abgeschrägten Banden](#180-mit-abgeschrägten-banden)
- [Lenken](#lenken)
  - [Der Regelkreis](#der-regelkreis)
  - [Digital geregelt](#digital-geregelt)
  - [Filter](#filter)
  - [PD-Regler](#pd-regler)
  - [Braucht die Lenkung einen I-Anteil?](#braucht-die-lenkung-einen-i-anteil)
  - [Innenkurve und Gegenwand](#innenkurve-und-gegenwand)
- [Gas geben](#gas-geben)
  - [Gas nach Platz vorne](#gas-nach-platz-vorne)
  - [Gas in der Kurve](#gas-in-der-kurve)
- [Telemetrie lesen](#telemetrie-lesen)
- [Abstimmen](#abstimmen)
  - [Reihenfolge](#reihenfolge)
  - [Fehlerbilder](#fehlerbilder)
- [Im Simulator ausprobieren](#im-simulator-ausprobieren)
- [Weitere Ideen](#weitere-ideen)

---

## Rechnen ohne float

Der MSP430 hat keine Gleitkomma-Einheit. Jedes `float` rechnet eine Bibliothek in Software nach, das kostet viel Zeit und Speicher. Mit ganzen Zahlen geht alles, was ein Fahralgorithmus braucht – wenn man fünf Regeln beachtet.

**1. Wie groß ein Typ ist, hängt vom Controller ab.**

| Typ | MSP430 | PC, Simulator |
|---|---|---|
| `int` | 16 Bit, -32768 bis 32767 | 32 Bit |
| `long` | 32 Bit | 32 oder 64 Bit |

Was am PC richtig rechnet, kann am MSP430 überlaufen – ohne Fehlermeldung.

**2. Kommazahlen hochskalieren.** `KP_X100` = 25 bedeutet 0,25. Gerechnet wird mit 25, am Ende wird durch 100 geteilt. Wo Zehntel reichen, Zehntel: `KD_X10`, `FILT_X10`.

**3. Erst multiplizieren, dann teilen.** Ganzzahlige Division schneidet ab: `25 / 100` ist 0. Deshalb `KP_X100 * err / 100` und nie `KP_X100 / 100 * err`. Kleine Werte verschwinden trotzdem: Bei 3 mm Fehler ist `25 * 3 / 100` = 0. Das ist eine kleine Totzone, auf der Strecke spürt man sie nicht.

**4. Jedes Produkt nachrechnen.** Der Tiefpass im Simulator, `filter.c`:

```c
*state += FILT_X100 * (meas - *state) / 100;
```

Am PC richtig. Am MSP430 wird bei einem Sprung von 0 auf 1500 mm das Produkt 80 · 1500 = 120000 – das passt nicht in 16 Bit. Das Beispiel kommt ohne `long` aus, indem es die Zahlen klein hält:

- **Gröber skalieren.** Zehntel statt Hundertstel: 8 · 1500 = 12000 passt.

  ```c
  diff = meas - lpState[ch];                      // bis +-1500
  lpState[ch] += diff * FILT_X10 / 10;            // bis 15000: passt in int
  ```

- **Begrenzen.** Der Regelfehler wird auf ±`ERR_MAX` = 300 mm abgeschnitten, bevor er multipliziert wird: 25 · 300 = 7500.
- **In größerer Einheit rechnen.** Wo Millimeter nicht nötig sind, Zentimeter: Beim Gas sind es dann 50 · 80 = 4000 statt 50 · 800 = 40000.

`long` hätte 32 Bit und würde auch gehen, ist am MSP430 aber langsamer. Wer es braucht: **einen** Faktor vor der Multiplikation umwandeln, `(long)a * b`. `(long)(a * b)` ist zu spät – da ist der Überlauf schon passiert.

**5. Zähler begrenzen.** `stateMs` zählt die Zeit im aktuellen Zustand. Ohne Grenze wäre es nach 32,8 s übergelaufen und negativ:

```c
if (stateMs < 30000) stateMs += ALGO_PERIOD_MS;        // int hat am MSP430 nur 16 Bit
```

Zeiten am besten in ms statt in Zyklen. `ALGO_PERIOD_MS` sagt, wie lang ein Zyklus ist: 17 ms am Fahrzeug, 40 ms im Simulator. So bedeutet `STUCK_MS` = 800 überall 0,8 s.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Was der Algorithmus sieht

<p align="center">
  <img src="./media/wandfolger.png" alt="Wandfolger: das Auto mit drei Sensoren, vorne und je 45 Grad schräg links und rechts; der rechte Sensor misst 430 mm zur gefolgten Wand, das sind etwa 300 mm Abstand" width="380">
</p>

Das Beispiel nutzt drei Abstände, wie im Simulator:

| Sensor | Richtung | Bereich | wofür |
|---|---|---|---|
| vorne | geradeaus | bis `FRONT_MAX` = 1500 mm | Kurve voraus, Gas |
| links, rechts | je etwa 45° schräg nach vorn | bis `SIDE_MAX` = 800 mm | Abstand zur gefolgten Wand, Gegenwand |

Schräge Sensoren sehen die Wand etwas **vor** dem Auto. Der Regler merkt dadurch früher, dass die Wand näher kommt, als mit einem Sensor genau zur Seite. Ein Wert von 430 mm bei 45° sind etwa 430 · 0,71 ≈ 300 mm Abstand. Schaut Ihr Sensor anders, misst er für denselben Abstand einen anderen Wert – `WALL_TARGET` liest man deshalb am Fahrzeug ab, statt es zu berechnen.

Jeder Wert wird zuerst begrenzt. Was weiter weg ist als `SIDE_MAX`, zählt als „Wand weg“ – genauer muss es der Algorithmus nicht wissen:

```c
if (in.front > FRONT_MAX) in.front = FRONT_MAX;
if (in.left  > SIDE_MAX)  in.left  = SIDE_MAX;
if (in.right > SIDE_MAX)  in.right = SIDE_MAX;
```

**Kein gültiger Messwert.** Sieht ein ToF nichts in Reichweite, gibt `driverTofGetDistance()` 2 zurück, und `driverSensorsFetch()` aus Einheit 7 lässt den alten Wert stehen. Für die Seitensensoren ist das ungünstig: Der Algorithmus erkennt die Außenkurve daran, dass der Wert groß wird. Bleibt er bei 500 mm stehen, fährt das Auto geradeaus weiter. Abhilfe in `driverSensorsFetch()`, nur für links und rechts:

```c
if (driverTofGetDistance(TOF_ADDR_LEFT, &sensData.tofLeft) == 2)
{
    sensData.tofLeft = 4000;    // nichts in Reichweite: weit weg
}
```

Für den mittleren Sensor nicht: Eine ungültige Messung vorne kann auch „zu nah“ bedeuten, und „weit weg“ hieße dort Vollgas.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Fahrzeug und Simulator

<p align="center">
  <img src="./media/fahrzeugSimulator.png" alt="Fahrzeug und Simulator: am Fahrzeug ruft driveControl in alDrive.c den Algorithmus auf, im Simulator der Adapter cc_algorithm in algo.c; beide verwenden dieselben Dateien alAlgorithm.c, alFilter.c und alParams.h" width="420">
</p>

Der ganze Beispiel-Algorithmus ist eine Funktion: Messwerte hinein, Lenkung und Gas heraus.

```c
DriveCmd alAlgorithmStep(AlInput in, signed char thrMax);
```

| | Typ | Inhalt |
|---|---|---|
| Eingang | `AlInput` | `front`, `left`, `right` in mm, `speed` in mm/s |
| Grenze | `thrMax` | höchstes Gas, kommt als `driveSpeed` vom PC (Einheit 8) |
| Ausgang | `DriveCmd` | `steer` und `throttle`, je -100 bis 100; Lenkung + = rechts, wie in Einheit 4 |

`alAlgorithmStep()` ruft keinen Treiber auf und kennt kein Register. Was es sich zwischen zwei Aufrufen merken muss, steht in `static`-Variablen am Anfang von `alAlgorithm.c`; `alAlgorithmReset()` setzt sie bei START und STOPP zurück. Am Fahrzeug ruft `driveControl()` in `alDrive.c` die Funktion auf, im Simulator der Adapter `tools/crazyCarSim/algo.c`.

Vom Wandfolger in CrazyCarSim unterscheidet sich das Beispiel in drei Punkten. Wer den Simulator-Code selbst portiert, sollte genau auf sie achten:

| im Simulator | im Beispiel | warum |
|---|---|---|
| Kurven über ein Merker-Flag in `control_steer()` | ein Zustandsautomat mit fünf Zuständen | jeder Zustand ist sichtbar, in der Telemetrie und im Code |
| Zeiten in Zyklen | Zeiten in ms, `KD_X10` je Takt einmal für 17 und einmal für 40 ms | das Fahrzeug rechnet alle 17 ms, der Simulator alle 40 ms |
| `int` mit 32 Bit | jedes Produkt passt in 16 Bit | am MSP430 hat `int` nur 16 Bit ➡ [Rechnen ohne float](#rechnen-ohne-float) |

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Mitte halten oder Wand folgen?

<p align="center">
  <img src="./media/simMitteWand.png" alt="Simulator: links Mitte halten wie der Platzhalter aus Einheit 8, 58 Berührungen in 16 s; rechts Wand folgen, keine Berührung" width="420">
</p>

Der Platzhalter aus Einheit 8 hält die Mitte: Lenkung nach `rechts − links`. Das geht, solange beide Wände da sind. In jeder Kurve öffnet sich aber eine Seite. Der Sensor dort springt auf seinen größten Wert, die Differenz springt mit, und das Auto lenkt in die Öffnung – links im Bild.

Ein Wandfolger schaut auf **eine** Wand. Fehlt sie, ist das kein Messfehler, sondern eine Information: Hier ist eine Außenkurve. Die andere Seite dient nur noch als Sicherheit, wenn das Auto ihr zu nahe kommt.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Kurven erkennen

### Drei Situationen

<p align="center">
  <img src="./media/simSituationen.png" alt="Simulator, drei Ausschnitte mit Sensorstrahlen: Gerade mit der Wand rechts in 430 mm, Innenkurve mit der Wand vorne, Außenkurve mit dem rechten Sensor ins Leere" width="420">
</p>

| Situation | Sensorbild | Zustand |
|---|---|---|
| Gerade | Wand seitlich nah, vorne weit | GERADE |
| Die gefolgte Wand knickt zum Auto hin | vorne wird es eng, seitlich bleibt die Wand | INNENKURVE |
| Die gefolgte Wand knickt weg | seitlich auf einmal weit | AUSSENKURVE |

Ob eine Kurve INNEN oder AUSSEN ist, hängt also davon ab, welcher Wand das Auto folgt. Folgt es der Außenwand einer Runde, sind fast alle Kurven Innenkurven: Die Wand taucht früh vorne auf, das Auto hat Zeit zum Einlenken. Außenkurven kommen nur dort vor, wo die Außenwand zurückspringt.

### Der Zustandsautomat

<p align="center">
  <img src="./media/zustandsautomat.png" alt="Zustandsautomat: START nach 0,4 s zu GERADE; GERADE zu INNENKURVE, wenn vorne näher als FRONT_TURN, zurück über FRONT_CLEAR; GERADE und INNENKURVE zu AUSSENKURVE, wenn die Wand ab SIDE_LOST weg ist, zurück unter SIDE_FOUND; festgefahren zu RÜCKWÄRTS und nach REVERSE_MS zurück zu GERADE" width="420">
</p>

| Zustand | erkannt an | gelenkt wird |
|---|---|---|
| GERADE | – | PD-Regler hält `WALL_TARGET` |
| INNENKURVE | die Wand taucht vorne auf | PD-Regler und zusätzlich weg von der Wand, je näher vorne, desto mehr |
| AUSSENKURVE | die gefolgte Wand ist weg | voll zur Wand, Gas höchstens `THR_OUT` |

In C ist ein Zustandsautomat ein `switch` über den Zustand. In jedem `case` stehen die Übergänge **aus** diesem Zustand, als `if` – `else if`. Die erste Bedingung, die stimmt, gewinnt. So sieht das im Beispiel aus:

```c
static void detectState(int wall, int front)
{
    switch (state)
    {
    case ST_STRAIGHT:
        if (wall >= SIDE_LOST)        setState(ST_CURVE_OUT);
        else if (front < FRONT_TURN)  setState(ST_CURVE_IN);
        break;

    case ST_CURVE_IN:
        if (wall >= SIDE_LOST)        setState(ST_CURVE_OUT);
        else if (front > FRONT_CLEAR) setState(ST_STRAIGHT);
        break;

    case ST_CURVE_OUT:
        if (wall <= SIDE_FOUND)       setState(ST_STRAIGHT);
        break;

    default:
        break;
    }
}
```

Drei Regeln, die sich bewährt haben:

- **Übergänge und Verhalten trennen.** `detectState()` wechselt nur den Zustand. Was in einem Zustand gelenkt wird, steht in `steer()`, das Gas in `throttle()`.
- **Immer über eine Funktion wechseln.** `setState()` setzt auch `stateMs` zurück. Wer `state` direkt zuweist, vergisst das irgendwann.
- **Reihenfolge ist Priorität.** Ist die Wand weg **und** vorne eng, ist die Außenkurve wichtiger: Zur Wand zurück muss das Auto in jedem Fall.

### Wann lohnen sich Zustände?

Ein Zustand beschreibt, was das Auto gerade tut. Ein Übergang ist eine Bedingung auf Messwerte oder auf die Zeit. Wie viele Zustände sinnvoll sind, entscheidet das Verhalten, nicht die Zahl der Messbereiche:

| eigener Zustand, wenn … | besser kein Zustand, wenn … |
|---|---|
| das Verhalten grundsätzlich anders ist: in der Kurve voll lenken, auf der Geraden regeln | sich nur ein Wert ändert: Gas nach Platz vorne ist eine Formel |
| eine Situation länger dauert als eine Messung | jeder Messbereich einen Zustand bekommt – dann springt er |
| etwas nach Zeit abläuft: Start, Rückwärts | es mehr als fünf, sechs werden – dann wird es unübersichtlich |

So wenig Zustände wie möglich, so viele wie nötig. Das Beispiel kommt mit fünf aus.

### Hysterese

<p align="center">
  <img src="./media/hysterese.png" alt="Hysterese: verrauschter Abstand zur Wand über der Zeit; Wechsel zur Außenkurve erst über SIDE_LOST 760 mm, zurück zur Geraden erst unter SIDE_FOUND 650 mm, dazwischen bleibt der Zustand" width="420">
</p>

Ein Übergang mit nur einer Schwelle, etwa „Wand weg ab 700 mm“: Steht der Messwert bei 700 ± 20 mm, springt der Zustand bei jedem Rauschen zwischen GERADE und AUSSENKURVE – und die Lenkung zwischen Regeln und vollem Einschlag.

Mit zwei Schwellen passiert das nicht:

| | hinein | heraus | dazwischen |
|---|---|---|---|
| AUSSENKURVE | `wall >= SIDE_LOST` = 760 | `wall <= SIDE_FOUND` = 650 | bleibt, wie es ist |
| INNENKURVE | `front < FRONT_TURN` = 1100 | `front > FRONT_CLEAR` = 1250 | bleibt, wie es ist |

Der Abstand zwischen den Schwellen muss größer sein als das Rauschen nach dem Filter. Zu groß darf er nicht sein: Dann wechselt das Auto zu spät zurück und fährt den vollen Einschlag zu lange.

Eine zweite Möglichkeit ist eine **Mindestdauer**: Gewechselt wird erst, wenn die Bedingung einige Zyklen lang gilt. `stateMs` zählt die Zeit im Zustand schon mit.

### Welche Wand? Der Start

Im Zustand `ST_START` fährt das Auto `DETECT_MS` lang langsam geradeaus und summiert `rechts − links`. Danach folgt es der Wand, die im Mittel weiter weg war – an der Startlinie ist das die Außenwand:

```c
case ST_START:                                          // langsam geradeaus, Seite erkennen
    detectSum += right - left;
    if (stateMs >= DETECT_MS)
    {
        if (FOLLOW_SIDE != 0) side = FOLLOW_SIDE;
        else                  side = (detectSum >= 0) ? 1 : -1;   // Aussenwand ist weiter weg
        setState(ST_STRAIGHT);
    }
    cmd.throttle = THR_MIN;
    break;
```

Damit fährt derselbe Code in beiden Richtungen. `detectSum` ist ein `int`: 24 Zyklen zu je bis zu ±800 mm sind höchstens 19200. Wer `DETECT_MS` über 700 ms erhöht, muss nachrechnen.

`side` ist danach +1 (rechte Wand) oder -1 (linke). Jede Lenkung wird mit `side` multipliziert – so gibt es nur einen Regler für beide Seiten:

```c
wall = (side > 0) ? right : left;                   // Sensor zur gefolgten Wand
opp  = (side > 0) ? left  : right;                  // Sensor zur Gegenwand
```

### Festfahren und Befreien

Steht das Auto `STUCK_MS` lang, obwohl Gas gegeben wird, steckt es fest. Es fährt dann `REVERSE_MS` lang rückwärts:

```c
if (thrLast > 0 && in.speed < STUCK_SPEED) stuckMs += ALGO_PERIOD_MS;
else                                       stuckMs = 0;
```

Rückwärts mit Lenkung dreht die Nase zur anderen Seite – deshalb lenkt `ST_REVERSE` zur Seite mit **weniger** Platz, die Nase dreht dabei zur freieren:

```c
cmd.steer    = (left > right) ? 100 : -100;
```

Dafür braucht der Algorithmus die Geschwindigkeit aus Einheit 4. Liefert `s.speed` immer 0, hält er das Auto für festgefahren und fährt alle 0,8 s rückwärts.

### Deadlock

<p align="center">
  <img src="./media/deadlock.png" alt="Deadlock: INNENKURVE wechselt erst bei vorne über 1250 mm zurück zu GERADE; steht das Auto mit der Nase an der Wand, passiert das nie. Ausweg: steht es 0,8 s trotz Gas, RÜCKWÄRTS, nach 0,7 s zurück zu GERADE" width="380">
</p>

Ein Deadlock heißt: Das System wartet auf etwas, das nie eintritt. Im Zustandsautomaten passiert das, wenn ein Zustand nur über einen Sensorwert verlassen werden kann, den die Lage nicht mehr hergibt. Steht das Auto mit der Nase an der Wand, wartet INNENKURVE auf „vorne frei“ – für immer.

Deshalb braucht jeder Zustand einen Ausweg, der nicht nur vom Sensor abhängt: ein Zeitlimit oder eine Festfahr-Erkennung wie oben. `ST_REVERSE` endet bewusst nach Zeit, nicht nach einem Messwert.

Dasselbe gibt es bei FreeRTOS (Einheit 8): Warten zwei Tasks gegenseitig auf eine Ressource, die der andere hält, steht beides. Abhilfe dort: Wartezeiten begrenzen statt `portMAX_DELAY` und Ressourcen immer in derselben Reihenfolge nehmen.

Für jeden Zustand lohnt die Frage: Wie komme ich hier sicher wieder raus?

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Streckenelemente

Die Bilder in diesem Abschnitt stammen aus dem Simulator, auf eigenen Streckenstücken mit 70 cm Spurbreite. Das Beispiel folgt der rechten Wand. Oben sehen Sie das Auto an drei Stellen mit seinen Sensorstrahlen, unten die drei Abstände über den Weg. Die Spur und der Hintergrund unten sind nach Zustand gefärbt.

### Geradeaus fahren

<p align="center">
  <img src="./media/szGerade.png" alt="Simulator, Gerade: das Auto startet schräg und zu nah an der rechten Wand; der rechte Abstand steigt von 380 auf 430 mm und bleibt dort, vorne bleibt der Sensor am Anschlag" width="480">
</p>

Auf der Geraden ist vorne frei, der Frontsensor steht am Anschlag, die gefolgte Wand ist im Sollabstand. Geregelt wird nur auf diesen Seitenabstand – das hält auch die Richtung. Der schräge Sensor hilft dabei: Dreht das Auto zur Wand, sinkt sein Wert sofort, noch bevor sich der Abstand ändert, und der Regler reagiert früh. Im Bild startet das Auto schräg und zu nah und fährt nach etwa einem Meter ruhig im Sollabstand.

### 90°-Kurve

<p align="center">
  <img src="./media/szKurve90.png" alt="Simulator, 90-Grad-Kurve nach links: (1) vorne fällt der Abstand, (2) der linke Sensor verliert die Innenwand und springt auf 800 mm, INNENKURVE, (3) vorne wieder frei, GERADE" width="480">
</p>

1. **Vorne wird es eng.** Die Stirnwand kommt näher, unter `FRONT_TURN` beginnt die INNENKURVE.
2. **Innen wird es weit.** Der Sensor zur Kurveninnenseite verliert die Wand und steht am Anschlag. Gelenkt wird zur weiten Seite.
3. **Vorne wieder frei.** Über `FRONT_CLEAR` ist die Kurve vorbei.

Vorne eng und eine Seite weit: Das ist eine Kurve.

### Enge 180°-Kehre

<p align="center">
  <img src="./media/szKehre.png" alt="Simulator, 180-Grad-Kehre um das Ende einer Trennwand: vorne fällt der Abstand zweimal, links bleibt der Sensor lange am Anschlag, die Innenkurve dauert etwa doppelt so lang wie bei 90 Grad" width="480">
</p>

Eine Kehre beginnt wie eine 90°-Kurve – am Anfang sind beide nicht zu unterscheiden. Nach 90° wird vorne aber nicht frei: Die nächste Wand ist nur eine Spurbreite entfernt, der Abstand fällt ein zweites Mal. Innen bleibt es lange weit, die Lenkung steht am Anschlag.

Der Zustandsautomat muss das nicht wissen: Er bleibt in der INNENKURVE, bis vorne frei ist – das passt für 90° und 180°. Wer trotzdem unterscheiden will, etwa um die Strecke zu lernen, misst die Zeit im Zustand (`stateMs`) oder den Drehwinkel mit dem Gyroskop.

### 180° mit abgeschrägten Banden

<p align="center">
  <img src="./media/szSchraeg.png" alt="Simulator, 180-Grad-Kurve mit zwei abgeschrägten Ecken: der rechte Abstand bleibt fast gleich, vorne fällt der Abstand nur einmal und sanfter" width="480">
</p>

Die Schrägen machen aus zwei Ecken einen Bogen. Der schräge Seitensensor trifft eine 45°-Schräge senkrecht – sein Wert bleibt fast gleich, und der Wandfolger fährt der Schräge einfach nach. Vorne fällt der Abstand sanfter, die Lenkung bleibt ruhiger als in der Kehre.

Am Fahrzeug gibt es einen Haken, den der Simulator nicht zeigt: Der Frontsensor trifft die Schräge unter 45°. ToF- und IR-Sensoren messen bei so schrägem Auftreffen oft zu weit oder gar nichts. Ein plötzlicher Sprung vorne nach oben, mitten in der Kurve, ist dann kein freier Weg. ➡ [Was der Algorithmus sieht](#was-der-algorithmus-sieht)

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Lenken

### Der Regelkreis

<p align="center">
  <img src="./media/regelkette.png" alt="Regelkreis als Blockdiagramm: Sollwert w minus Messwert y_M ergibt die Regelabweichung e; Regler, Stellgröße u, Stellglied Servo, Strecke Fahrzeug mit Störgröße z, Regelgröße y; Messglied ToF schräg zurück zum Vergleich" width="560">
</p>

Regeln heißt: Istwert messen, mit dem Sollwert vergleichen, nachstellen – immer wieder. Beim Wandfolger ist die Regelgröße der Abstand zur Wand, die Stellgröße die Lenkung. Störgrößen sind alles, was den Abstand ändert, ohne dass der Regler es will: eine Kurve, ein schiefer Start, eine Bodenwelle.

Steuern dagegen hat keine Rückführung: etwa „in der Kurve 0,5 s voll links“. Jede Störung bleibt dann einfach stehen.

Im Code steht der Fehler umgekehrt, `wall - WALL_TARGET`: positiv heißt zu weit weg. Welche Lenkrichtung daraus wird, entscheidet `side`.

### Digital geregelt

<p align="center">
  <img src="./media/regelkreisDigital.png" alt="Digitaler Regelkreis: Sollwert, Vergleich und Regler laufen in Software einmal je Takt T; die PWM hält den Stellwert bis zum nächsten Takt; Servo, Fahrzeug und Sensor laufen dauernd; abgetastet wird alle 17 ms" width="380">
</p>

Am Mikrocontroller wird nur alle `T` gemessen und gerechnet, alle 17 ms. Dazwischen hält der Timer den letzten Stellwert. Das funktioniert, solange `T` kurz ist gegen die Bewegung: Bei 1,2 m/s fährt das Auto in 17 ms rund 2 cm.

Der Takt muss **gleichmäßig** sein. Der D-Anteil rechnet mit der Änderung je Takt – läuft der Regler einmal nach 17 und einmal nach 34 ms, sieht er doppelt so viel Änderung. Im Beispiel sorgt der `driveTask` aus Einheit 8 für den festen Takt.

### Filter

Jeder Abstand läuft im Beispiel durch einen Tiefpass erster Ordnung:

```c
diff = meas - lpState[ch];
lpState[ch] += diff * FILT_X10 / 10;
```

Jeder Schritt geht `FILT_X10` Zehntel des Wegs zum neuen Messwert. Bei 8 Zehnteln sind nach einem Sprung nach zwei Schritten 96 % erreicht, nach 34 ms. Stärker gefiltert, zum Beispiel ein Viertel je Schritt, wäre `lp = lp + (meas - lp) / 4;`. Kleiner heißt glatter, aber träger – und ein träger Sensor heißt: Die Kurve wird später erkannt.

| Filter | im Beispiel | gut gegen | kostet |
|---|---|---|---|
| Tiefpass 1. Ordnung | `alFilterLowpass()` | Rauschen | einen Speicher, wenig Verzögerung bei großem `FILT_X10` |
| Median aus drei | `alFilterMedian3()` | einzelne Ausreißer | einen Zyklus Verzögerung |
| gleitender Mittelwert | – | Rauschen | N Speicher, N/2 Zyklen Verzögerung |

`alFilterMedian3()` ist vorhanden, aber nicht eingebaut. Im Simulator hat es geschadet: Ein Zyklus mehr Verzögerung bei 40 ms hat in engen Kurven zu Berührungen geführt. Am Fahrzeug, mit 17 ms und echten Ausreißern, kann es helfen – vor dem Tiefpass, nicht statt ihm:

```c
front = alFilterLowpass(FILT_FRONT, alFilterMedian3(FILT_FRONT, (int)in.front));
```

### PD-Regler

<p align="center">
  <img src="./media/pdRegelkreis.png" alt="PD-Regelkreis: Sollwert WALL_TARGET minus gefilterter Istwert ergibt den Fehler; begrenzt, P- und D-Anteil addiert, mit der Seite multipliziert, begrenzt; Servo und Fahrzeug, Seitensensor, Tiefpass zurück zum Istwert" width="380">
</p>

Fehler ist, wie viel der Seitensensor mehr misst als `WALL_TARGET`. Positiv heißt: zu weit weg, zur Wand lenken.

```c
static int pd(int err)
{
    int p, d;

    err = clamp(err, -ERR_MAX, ERR_MAX);                // begrenzen haelt die Produkte klein
    p   = KP_X100 * err / 100;                          // 25 * 300 = 7500
    d   = KD_X10 * (err - errPrev) / 10;                // Aenderung je Takt, 5 * 600 = 3000
    errPrev = err;
    return p + d;
}
```

| Anteil | rechnet | Beispiel mit den Startwerten |
|---|---|---|
| P | Prozent Lenkung je mm Fehler | 100 mm zu weit weg: 25 % nach rechts |
| D | Prozent Lenkung je mm Annäherung in einem Takt | 4 mm näher in 17 ms: 5 · 4 / 10 = 2 % dagegen |

Der P-Anteil allein lenkt erst zurück, wenn das Auto schon zu weit draußen ist – und noch, wenn es schon wieder auf die Wand zufährt. Es pendelt. Der D-Anteil sieht, **wie schnell** sich der Abstand ändert, und bremst die Bewegung, bevor der Sollwert überschritten ist.

<p align="center">
  <img src="./media/simPD.png" alt="Simulator: nur P-Anteil mit KP 0,40 pendelt und berührt die Wand 14-mal in 25 s; mit D-Anteil KD 0,2 keine Berührung" width="420">
</p>

Weil der D-Anteil die Änderung **je Takt** nimmt, hängt `KD_X10` vom Takt ab. In `alParams.h` stehen deshalb zwei Werte: 2 für den Simulator mit 40 ms, 5 für das Fahrzeug mit 17 ms. Gleich stark sind beide, wenn `KD_X10 · ALGO_PERIOD_MS` gleich bleibt: 2 · 40 ≈ 5 · 17. Ändern Sie den Takt, stimmen Sie `KD_X10` neu ab.

Zwei Sonderfälle:

- **Begrenzung.** `ERR_MAX` schneidet große Fehler ab. Sonst würde ein Sprung von 430 auf 800 mm als riesige Geschwindigkeit in den D-Anteil gehen.
- **`errPrev` nach der Außenkurve.** In `ST_CURVE_OUT` wird `errPrev` auf `ERR_MAX` gesetzt. Kommt die Wand zurück, sieht der D-Anteil einen fallenden Fehler und bremst das Einlenken, statt einen Sprung zu machen.

### Braucht die Lenkung einen I-Anteil?

<p align="center">
  <img src="./media/lenkungIntegriert.png" alt="Lenkung als Kette: Regler, Servo, Lenkwinkel; das Fahrzeug dreht sich, die Fahrtrichtung ist das Integral des Lenkwinkels; das Fahrzeug fährt, der Abstand ist das Integral der Fahrtrichtung; zwei Integratoren stecken schon in der Strecke" width="400">
</p>

Ein I-Anteil beseitigt eine bleibende Abweichung zum Sollwert. Die gibt es beim Lenken nicht, denn die Strecke integriert schon selbst – sogar zweimal:

- Ein Lenkwinkel ändert die **Fahrtrichtung**, solange er ansteht. Die Richtung ist das Integral des Lenkwinkels.
- Eine schräge Fahrtrichtung ändert den **Abstand**, solange das Auto fährt. Der Abstand ist das Integral der Richtung.

Das Servo stellt dazu noch mit Verzögerung nach. Ein I-Anteil wäre der dritte Integrator: Das Auto schwingt über, und in jeder Kurve lädt er sich auf und lenkt danach in die falsche Richtung.

<p align="center">
  <img src="./media/simIAnteil.png" alt="Simulator: Abstand zur Wand auf einer Geraden nach schrägem Start; PD erreicht 430 mm und bleibt dort, PID schwingt mehrmals über" width="420">
</p>

PD reicht für die Lenkung. Ein I-Anteil lohnt sich eher beim Tempo: Der Motor integriert nicht, dort bleibt ohne I eine Abweichung. ➡ [Weitere Ideen](#weitere-ideen)

### Innenkurve und Gegenwand

In der Innenkurve reicht der Regler allein nicht: Er sieht die Wand vorne nicht. Deshalb kommt ein zweiter Anteil dazu, der wächst, je näher die Wand vorne ist:

```c
case ST_CURVE_IN:                                       // Wand voraus: von der Wand weg
    s = side * pd(wall - WALL_TARGET);
    if (front < FRONT_TURN)
        s -= side * (KF_X100 * ((FRONT_TURN - front) / 10) / 10);   // in cm: 28 * 110
    break;
```

Gerechnet wird in cm, damit das Produkt klein bleibt. Bei 600 mm vorne sind das 28 · 50 / 10 = 140 % – nach der Begrenzung voller Einschlag. So lenkt das Auto früh und zuerst sanft ein. Das ist eine **Vorsteuerung**: Sie wartet nicht, bis ein Fehler da ist.

Kommt die Gegenwand näher als `OPP_MIN`, drückt `KO_X100` das Auto zur gefolgten Wand zurück. Das passiert in engen Stellen und kurz nach einer Außenkurve.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Gas geben

### Gas nach Platz vorne

<p align="center">
  <img src="./media/simGas.png" alt="Simulator: Geschwindigkeit über eine Runde, mit festem Gas 14,8 s, mit Gas nach Platz vorne 12,4 s" width="420">
</p>

Ist vorne viel frei, fährt das Auto schnell. Vor einer Kurve wird es langsamer, bevor es lenken muss. Im Simulator spart das allein über zwei Sekunden pro Runde.

Gesucht ist eine Gerade: bei `FRONT_SLOW` das Gas `THR_MIN`, bei `FRONT_FAST` das Gas `THR_MAX`. Mit den Werten für das Fahrzeug und 800 mm vorne:

| Rechnung | Ergebnis |
|---|---|
| Anteil: (800 − 400) / (1200 − 400) | 0 – Ganzzahl schneidet ab |
| (35 − 15) · (800 − 400) / (1200 − 400) | 20 · 400 / 800 = 10 |
| `THR_MIN` + 10 | 25 |

Erst multiplizieren, dann teilen. Und das Produkt prüfen: Mit den Werten für den Simulator sind es (85 − 35) · 800 = 40000 – mehr als `int` am MSP430 fasst. Der Wandfolger im Simulator rechnet das in `control_throttle()` in mm; am PC geht das, am Fahrzeug nach dem Abstimmen vielleicht nicht mehr. Das Beispiel rechnet den Platz vorne in cm, dann sind es höchstens 50 · 80 = 4000:

```c
t = THR_MIN + (THR_MAX - THR_MIN) *
              (clamp(front - FRONT_SLOW, 0, FRONT_FAST - FRONT_SLOW) / 10) /
              ((FRONT_FAST - FRONT_SLOW) / 10);
```

`clamp()` sorgt dafür, dass außerhalb von `FRONT_SLOW` bis `FRONT_FAST` nicht weitergerechnet wird – sonst kommt bei 200 mm vorne ein Gas unter `THR_MIN` heraus.

### Gas in der Kurve

Zwei Dinge kommen im Beispiel dazu:

- **Lenkabzug.** Je stärker gelenkt wird, desto weniger Gas: `STEER_SLOW_X100` = 10 heißt bei vollem Einschlag 10 % weniger. Ein schnelles Auto mit vollem Einschlag schiebt über die Vorderräder geradeaus.
- **`THR_OUT` in der Außenkurve.** Das Servo braucht Zeit bis zum vollen Einschlag. Ist das Auto zu schnell, ist es schon an der Öffnung vorbei, bevor es eingelenkt hat.

Das Auto hat keine Bremse. Weniger Gas heißt nur, dass es weniger beschleunigt oder ausrollt. Das muss früh genug passieren – deshalb `FRONT_FAST` größer, wenn `THR_MAX` steigt.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Telemetrie lesen

<p align="center">
  <img src="./media/simSensorbild.png" alt="Simulator: Verlauf über eine Runde; oben der Zustand als Farbband, darunter Abstand vorne mit FRONT_TURN, Abstand zur Wand mit SIDE_LOST und WALL_TARGET, unten Lenkung und Gas" width="420">
</p>

So sieht eine Runde aus, aufgezeichnet im Simulator. Lesen Sie das Bild von oben nach unten, an einer Kurve:

1. Der Abstand vorne fällt unter `FRONT_TURN` – der Zustand wird INNENKURVE, die Lenkung geht von der Wand weg, das Gas sinkt.
2. Der Abstand zur Wand steigt über `SIDE_LOST` – AUSSENKURVE, Lenkung voll zur Wand, Gas auf `THR_OUT`.
3. Die Wand ist wieder unter `SIDE_FOUND` – GERADE, der Regler hält den Abstand um `WALL_TARGET`, das Gas steigt.

Genau diese Werte können Sie mit der erweiterten Telemetrie an den PC schicken. ➡ [Mitlesen, was das Auto tut](README.md#mitlesen-was-das-auto-tut). Zwei Dinge sind am Fahrzeug anders:

- **Nur jeder sechste Schritt.** Der Algorithmus rechnet alle 17 ms, gesendet wird alle 100 ms. Ein Zustand, der kürzer als 100 ms dauert, kann in der Aufzeichnung fehlen. Zum Abstimmen reicht das.
- **Abstände ungefiltert.** Die Telemetrie zeigt die Messwerte, der Algorithmus rechnet mit den gefilterten. Wollen Sie das gefilterte Signal sehen, schicken Sie es statt `uBatMv` mit – zum Beispiel über ein weiteres Feld in `AlTelemetry`.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Abstimmen

### Reihenfolge

Die Stellschrauben hängen voneinander ab. Abgestimmt wird von innen nach außen:

| Schritt | Stellschraube | woran Sie es sehen |
|---|---|---|
| 1 | `THR_MIN`, `THR_OUT`, `THR_REVERSE` | Auto fährt gerade noch an |
| 2 | `WALL_TARGET` | Wert des Seitensensors im gewünschten Abstand, am PC abgelesen |
| 3 | `KP_X100`, dann `KD_X10` | Auto fährt ruhig an der Wand entlang |
| 4 | `FRONT_TURN`, `SIDE_LOST`, `KF_X100` | Zustand wechselt an jeder Kurve zur richtigen Zeit |
| 5 | `THR_MAX`, `FRONT_FAST`, `DRIVE_SPEED_DEFAULT` | Rundenzeit |

Für Schritt 3 hat sich bewährt: `KD_X10` auf 0, `KP_X100` erhöhen, bis das Auto um den Sollabstand pendelt, dann halbieren. Danach `KD_X10` erhöhen, bis das Pendeln verschwindet. Wird die Lenkung zappelig, wieder etwas zurück.

Nach Schritt 5 kommen Sie oft zu Schritt 3 und 4 zurück: Schneller heißt, der Regler muss ruhiger und die Kurve früher erkannt werden. Schreiben Sie sich nach jeder guten Runde die Werte auf.

**Ein Wert pro Versuch.** Ändern Sie zwei Werte auf einmal und es wird besser oder schlechter, wissen Sie nicht, welcher es war.

**Akku.** Mit sinkender Spannung wird das Auto bei gleichem Gas langsamer. Stimmen Sie mit vollem Akku ab und prüfen Sie am Ende mit halbvollem.

### Fehlerbilder

| Was passiert | wahrscheinlich | Stellschraube |
|---|---|---|
| Auto pendelt auf der Geraden um den Sollabstand | P zu groß, D zu klein | `KP_X100` kleiner, `KD_X10` größer |
| Lenkung zappelt, Servo brummt | D zu groß oder Sensor rauscht | `KD_X10` kleiner, `FILT_X10` kleiner |
| Auto driftet langsam zur Wand oder weg | `WALL_TARGET` passt nicht zum Sensor | neu ablesen |
| lenkt in die falsche Richtung | Seiten vertauscht oder Vorzeichen der Lenkung | `alInputFromSensors()` prüfen, Lenkrichtung aus Einheit 4 |
| fährt in Innenkurven an die Wand | zu spät erkannt oder zu schnell | `FRONT_TURN` größer, `KF_X100` größer, `FRONT_FAST` größer |
| Zustand springt zwischen GERADE und AUSSENKURVE | Hysterese zu klein | `SIDE_LOST` und `SIDE_FOUND` weiter auseinander |
| findet nach der Außenkurve nicht zurück | zu schnell oder Wand erst spät wieder da | `THR_OUT` kleiner, `SIDE_FOUND` größer |
| bleibt in der Außenkurve hängen, obwohl die Wand da ist | Seitensensor sieht nichts und behält den alten Wert | ➡ [Was der Algorithmus sieht](#was-der-algorithmus-sieht) |
| fährt immer wieder rückwärts | `s.speed` liefert 0 | Drehzahl aus Einheit 4, ➡ [Festfahren](#festfahren-und-befreien) |
| folgt der falschen Wand | Start schräg oder nahe an der Außenwand | gerade und mittig starten, oder `FOLLOW_SIDE` fest |
| fährt nach START nicht an | `THR_MIN` zu klein oder `driveSpeed` 0 | Schritt 1, `CMD_SPEED` |

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Im Simulator ausprobieren

Das Beispiel läuft auch in CrazyCarSim – nützlich, um eine Idee auszuprobieren, bevor sie aufs Fahrzeug kommt. Die Werte im Simulator gelten aber nicht für das Fahrzeug.

1. Den Ordner `+algorithm/c_files/` in CrazyCarSim sichern.
2. Nach `+algorithm/c_files/` kopieren: `tools/crazyCarSim/algo.c` (ersetzt die vorhandene), dazu `alAlgorithm.c/.h`, `alFilter.c/.h` und `alParams.h`. `alDrive.c` **nicht** – es braucht die Treiber des Fahrzeugs. Die alten `control.c`, `filter.c` und `params.h` stören nicht, sie werden nur nicht mehr aufgerufen.
3. In der kopierten `alParams.h` die Zeile `// #define SIMULATOR` einkommentieren. Damit gelten Takt und Gas für den Simulator.
4. `startSim` aufrufen, wie gewohnt.

Was der Adapter ausgleicht und was Sie wissen müssen:

| | Fahrzeug | Simulator |
|---|---|---|
| Lenkung + | rechts | links – der Adapter dreht das Vorzeichen |
| Takt | 17 ms | 40 ms (25 Hz) – `ALGO_PERIOD_MS` |
| Geschwindigkeit | `s.speed` in mm/s | Ticks, 1 Tick = 5 mm je Zyklus – der Adapter rechnet um |
| Gas, ab dem das Auto fährt | am Fahrzeug messen | etwa 28 % – `THR_MIN` = 35 |
| `int` | 16 Bit | 32 Bit – ein Überlauf fällt im Simulator **nicht** auf |

Läuft eine Idee im Simulator, prüfen Sie jeden neuen Rechenschritt auf 16 Bit, bevor er aufs Fahrzeug kommt.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)

---

## Weitere Ideen

Wenn die Runden laufen, gibt es viel Raum für eigene Ideen. Einige Richtungen:

- **Geschwindigkeit regeln statt steuern.** Bisher gibt der Algorithmus Gas vor, nicht Geschwindigkeit. Mit `in.speed` lässt sich das Gas so nachführen, dass eine Sollgeschwindigkeit erreicht wird: ein PI-Regler, Sollwert aus dem Platz vorne. Den I-Anteil dabei begrenzen und bei STOPP zurücksetzen.
- **Akkuspannung ausgleichen.** Gas mal Nennspannung durch aktuelle Spannung, in Zehntelvolt gerechnet: `t = t * 74 / (in.uBatMv / 100)` – dann fährt das Auto mit vollem und halbvollem Akku gleich. `uBatMv` dafür mit in `AlInput` aufnehmen.
- **Mindestdauer je Zustand.** Zurück auf GERADE erst nach zum Beispiel 100 ms in der Kurve. `stateMs` zählt schon mit.
- **Strecke lernen.** Die Kurven einer Runde kommen immer in derselben Reihenfolge. Wer mitzählt, kann ab der zweiten Runde vor bekannten Kurven früher bremsen und auf bekannten Geraden mehr Gas geben.
- **Weitere Sensoren.** Die IR-Sensoren aus Einheit 7 zusätzlich gegen Ausreißer der ToF-Sensoren, etwa an schrägen Banden. Ein Gyroskop für den Kurvenwinkel: 90° oder 180°.
- **Zwei Wände auf der Geraden.** Sind beide Wände nah, die Mitte halten; sonst der Wand folgen. Das braucht einen weiteren Zustand.

↩ Zurück zu den [Tipps im Überblick](README.md#tipps-im-überblick)
