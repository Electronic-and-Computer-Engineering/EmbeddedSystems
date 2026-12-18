/*
 * alAlgorithm.c
 *
 *  Einheit 8 - Platzhalter fuer den Fahralgorithmus (Einheit 9).
 *  Lenkt mittig zwischen den Waenden, faehrt mit konstantem Gas.
 *  Kennt FreeRTOS nicht: driveControl() wird aus driveTask aufgerufen,
 *  driveReset() aus alDriveStart() und alDriveStop().
 */

#include "alAlgorithm.h"
#include "driverAktorik.h"

void driveControl(SensorData s, signed char speed)
{
    int error, steer;

    // ##### Lenkung: Abstand links und rechts gleich halten #####
    error = (int)s.tofRight - (int)s.tofLeft;           // > 0: naeher an der linken Wand

    if (error >  DRIVE_ERROR_MAX) error =  DRIVE_ERROR_MAX;
    if (error < -DRIVE_ERROR_MAX) error = -DRIVE_ERROR_MAX;

    steer = (error * DRIVE_KP) / 100;                   // nur P-Anteil
    if (steer >  100) steer =  100;
    if (steer < -100) steer = -100;

    driverSetSteering((signed char)steer);              // + = rechts (Einheit 4)

    // ##### Gas: konstant, vor einem Hindernis anhalten #####
    if (s.tofMid < DRIVE_STOP_DIST) driverSetThrottle(0);
    else                            driverSetThrottle(speed);
}

void driveReset(void)
{
    // In Einheit 9: Zustand des Algorithmus zuruecksetzen
    // (Zustandsautomat, Reglerspeicher, Zaehler).
    // Der P-Regler hier hat keinen Zustand.
}
