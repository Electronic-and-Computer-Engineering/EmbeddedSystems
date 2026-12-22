/*
 * alAlgorithm.c
 *
 *  Einheit 9 - Beispiel-Fahralgorithmus "Wandfolger". Kein Muss:
 *  uebernehmen, anpassen oder durch einen eigenen ersetzen.
 *
 *  Das Fahrzeug folgt einer Wand in festem Abstand. Ein Zustandsautomat
 *  erkennt Innen- und Aussenkurven, ein PD-Regler lenkt.
 *  Ablauf je Messung: begrenzen und filtern -> Zustand -> Lenkung -> Gas.
 *  Laeuft im driveTask (Einheit 8). Nur Ganzzahl-Rechnung, ruft selbst
 *  keine Treiber- oder FreeRTOS-Funktionen auf.
 */

#include "alAlgorithm.h"
#include "alFilter.h"

// ##### Zustand des Algorithmus - alles, was alAlgorithmReset() zuruecksetzt #####
static unsigned char state   = ST_START;
static signed char   side    = 0;       // +1 rechter Wand folgen, -1 linker
static int   detectSum = 0;             // Start: Summe (rechts - links), hoechstens 24 * 800
static int   stateMs   = 0;             // Zeit im aktuellen Zustand
static int   errPrev   = 0;             // Regelfehler des letzten Schritts (D-Anteil)
static int   stuckMs   = 0;
static signed char thrLast = 0;


/* ---- Hilfsfunktionen ---------------------------------------------------- */

static int clamp(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int absInt(int v)
{
    return (v < 0) ? -v : v;
}

static void setState(unsigned char s)
{
    state   = s;
    stateMs = 0;
}

// PD-Regler: Fehler in mm, Ergebnis in Prozent Lenkung
static int pd(int err)
{
    int p, d;

    err = clamp(err, -ERR_MAX, ERR_MAX);                // begrenzen haelt die Produkte klein
    p   = KP_X100 * err / 100;                          // 25 * 300 = 7500
    d   = KD_X10 * (err - errPrev) / 10;                // Aenderung je Takt, 5 * 600 = 3000
    errPrev = err;
    return p + d;
}


/* ---- 1. Zustand erkennen ------------------------------------------------- */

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


/* ---- 2. Lenken ----------------------------------------------------------- */
// side = +1: der rechten Wand folgen. Zur Wand lenken heisst dann +, weg heisst -.

static int steer(int wall, int opp, int front)
{
    int s = 0;

    switch (state)
    {
    case ST_STRAIGHT:                                       // Abstand halten
        s = side * pd(wall - WALL_TARGET);
        break;

    case ST_CURVE_IN:                                       // Wand voraus: von der Wand weg
        s = side * pd(wall - WALL_TARGET);
        if (front < FRONT_TURN)
            s -= side * (KF_X100 * ((FRONT_TURN - front) / 10) / 10);   // in cm: 28 * 110
        break;

    case ST_CURVE_OUT:                                      // Wand weg: voll zur Wand
        s = (front < FRONT_EMERG) ? -side * 100 : side * 100;
        errPrev = ERR_MAX;
        break;

    default:
        break;
    }

    if (opp < OPP_MIN)                                      // Gegenwand zu nah: wegdruecken
        s += side * (KO_X100 * (OPP_MIN - opp) / 100);              // 35 * 320 = 11200

    return clamp(s, -100, 100);
}


/* ---- 3. Gas -------------------------------------------------------------- */

static int throttle(int front, int s, signed char thrMax)
{
    int t;

    // Platz vorne: zwischen FRONT_SLOW und FRONT_FAST von THR_MIN auf THR_MAX
    // in cm gerechnet, damit das Produkt in int passt: 50 * 80 = 4000
    t = THR_MIN + (THR_MAX - THR_MIN) *
                  (clamp(front - FRONT_SLOW, 0, FRONT_FAST - FRONT_SLOW) / 10) /
                  ((FRONT_FAST - FRONT_SLOW) / 10);

    // je mehr Lenkung, desto weniger Gas
    t -= STEER_SLOW_X100 * absInt(s) / 100;
    t = clamp(t, THR_MIN, THR_MAX);

    // Aussenkurve: langsam, damit das Servo rechtzeitig einlenkt
    if (state == ST_CURVE_OUT && t > THR_OUT) t = THR_OUT;

    if (t > thrMax) t = thrMax;                             // Grenze vom PC (Einheit 8)
    return t;
}


/* ---- Ein Schritt: nach jeder Messung ------------------------------------ */

DriveCmd alAlgorithmStep(AlInput in, signed char thrMax)
{
    DriveCmd cmd;
    int front, left, right, wall, opp;

    // 0. begrenzen und filtern
    if (in.front > FRONT_MAX) in.front = FRONT_MAX;
    if (in.left  > SIDE_MAX)  in.left  = SIDE_MAX;
    if (in.right > SIDE_MAX)  in.right = SIDE_MAX;
    front = alFilterLowpass(FILT_FRONT, (int)in.front);
    left  = alFilterLowpass(FILT_LEFT,  (int)in.left);
    right = alFilterLowpass(FILT_RIGHT, (int)in.right);

    if (stateMs < 30000) stateMs += ALGO_PERIOD_MS;        // int hat am MSP430 nur 16 Bit
    cmd.steer = 0;
    cmd.throttle = 0;

    switch (state)
    {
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

    case ST_REVERSE:                                        // rueckwaerts, Nase zur freieren Seite
        cmd.steer    = (left > right) ? 100 : -100;
        cmd.throttle = THR_REVERSE;
        if (stateMs >= REVERSE_MS)
        {
            errPrev = 0;
            setState(ST_STRAIGHT);
        }
        break;

    default:                                                // fahren
        // festgefahren? stehen trotz Gas
        if (thrLast > 0 && in.speed < STUCK_SPEED) stuckMs += ALGO_PERIOD_MS;
        else                                       stuckMs = 0;
        if (stuckMs >= STUCK_MS)
        {
            stuckMs = 0;
            setState(ST_REVERSE);
            break;
        }

        wall = (side > 0) ? right : left;                   // Sensor zur gefolgten Wand
        opp  = (side > 0) ? left  : right;                  // Sensor zur Gegenwand
        detectState(wall, front);
        cmd.steer    = (signed char)steer(wall, opp, front);
        cmd.throttle = (signed char)throttle(front, cmd.steer, thrMax);
        break;
    }

    thrLast = cmd.throttle;
    return cmd;
}

void alAlgorithmReset(void)
{
    state = ST_START;
    side = 0;
    detectSum = 0;
    stateMs = errPrev = stuckMs = 0;
    thrLast = 0;
    alFilterReset();
}

unsigned char alAlgorithmGetState(void)
{
    return state;
}

signed char alAlgorithmGetSide(void)
{
    return side;
}
