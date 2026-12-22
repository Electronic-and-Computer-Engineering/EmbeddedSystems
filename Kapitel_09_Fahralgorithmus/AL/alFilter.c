/*
 * alFilter.c
 *
 *  Einheit 9 - Filter fuer die Abstandssensoren, nur Ganzzahl-Rechnung.
 *  Laeuft unveraendert am MSP430 (int = 16 Bit) und in CrazyCarSim.
 */

#include "alFilter.h"
#include "alParams.h"

static int  medBuf[FILT_COUNT][3];      // letzte drei Messwerte je Kanal
static unsigned char medFill[FILT_COUNT];
static int  lpState[FILT_COUNT];        // Zustand des Tiefpasses je Kanal
static unsigned char lpValid[FILT_COUNT];

int alFilterMedian3(unsigned char ch, int meas)
{
    int a, b, c;

    medBuf[ch][2] = medBuf[ch][1];
    medBuf[ch][1] = medBuf[ch][0];
    medBuf[ch][0] = meas;
    if (medFill[ch] < 3) {                          // Anfang: noch keine drei Werte
        medFill[ch]++;
        return meas;
    }

    a = medBuf[ch][0]; b = medBuf[ch][1]; c = medBuf[ch][2];
    if ((a >= b && a <= c) || (a <= b && a >= c)) return a;
    if ((b >= a && b <= c) || (b <= a && b >= c)) return b;
    return c;
}

int alFilterLowpass(unsigned char ch, int meas)
{
    long diff;

    if (!lpValid[ch]) {                             // erster Wert: direkt uebernehmen
        lpValid[ch] = 1;
        lpState[ch] = meas;
        return meas;
    }

    diff = (long)meas - lpState[ch];                // bis +-1500
    lpState[ch] += (int)(diff * FILT_X100 / 100);   // Produkt bis 150000: braucht long
    return lpState[ch];
}

void alFilterReset(void)
{
    unsigned char ch;

    for (ch = 0; ch < FILT_COUNT; ch++) {
        medFill[ch] = 0;
        lpValid[ch] = 0;
    }
}
