/*
 * alAlgorithm.h
 *
 *  Einheit 8 - Platzhalter fuer den Fahralgorithmus (Einheit 9).
 *  Kennt FreeRTOS nicht.
 */

#ifndef AL_ALALGORITHM_H_
#define AL_ALALGORITHM_H_

#include "driverSensors.h"          // SensorData

#define DRIVE_KP              30    // Hundertstel: 0,30 Lenkschritte je mm; lenkt es falsch herum: -30
#define DRIVE_ERROR_MAX       300   // mm, groessere Abweichung wird begrenzt
#define DRIVE_SPEED_DEFAULT   20    // Gas nach dem Start, Bereich 0 .. 100
#define DRIVE_SPEED_MAX       40    // mehr erlaubt CMD_SPEED nicht
#define DRIVE_STOP_DIST       300   // mm vor einem Hindernis anhalten

void driveControl(SensorData s, signed char speed);     // ein Schritt, nach jeder Messung
void driveReset(void);                                  // bei START und STOPP

#endif /* AL_ALALGORITHM_H_ */
