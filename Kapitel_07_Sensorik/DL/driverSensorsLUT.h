/*
 * driverSensorsLUT.h
 *
 * Vorgegeben. Kennlinien der Sharp-IR-Sensoren, siehe driverSensorsLUT.c.
 */

#ifndef DL_DRIVERSENSORSLUT_H_
#define DL_DRIVERSENSORSLUT_H_

#define LUT_SIZE        256     // Eintraege je Tabelle
#define LUT_SHIFT       4       // 4096 Rohwerte / 256 Eintraege = 16 = 2^4
#define IR_CHANNELS     3       // IR1..IR3 auf A0..A2

extern const unsigned short lutGP2Y0A02[LUT_SIZE];     // Langstrecke
extern const unsigned short lutGP2Y0A21[LUT_SIZE];     // Kurzstrecke

// je Kanal ein Zeiger auf die passende Tabelle, Index = ADC_CH_IRx
extern const unsigned short *const irLut[IR_CHANNELS];

#endif /* DL_DRIVERSENSORSLUT_H_ */
