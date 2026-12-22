/*
 * alFilter.h
 *
 *  Einheit 9 - Filter fuer die Abstandssensoren, nur Ganzzahl-Rechnung.
 *  Jeder Sensor hat einen eigenen Kanal mit eigenem Speicher.
 */

#ifndef AL_ALFILTER_H_
#define AL_ALFILTER_H_

#define FILT_FRONT   0
#define FILT_LEFT    1
#define FILT_RIGHT   2
#define FILT_COUNT   3

int  alFilterMedian3(unsigned char ch, int meas);   // Median der letzten drei Werte
int  alFilterLowpass(unsigned char ch, int meas);   // Tiefpass 1. Ordnung, FILT_X100
void alFilterReset(void);                           // alle Speicher auf "unbelegt"

#endif /* AL_ALFILTER_H_ */
