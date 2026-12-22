/*
 * alDrive.c
 *
 *  Einheit 9 - Bruecke zwischen Fahrzeug und Fahralgorithmus.
 *  driveControl() wird von driveTask nach jeder Messung aufgerufen,
 *  driveReset() von alDriveStart() und alDriveStop() (Einheit 8).
 */

#include "alAlgorithm.h"
#include "driverAktorik.h"

volatile AlTelemetry alTelemetry;           // fuer sendDataTask

// Welche Sensoren sieht der Algorithmus? Siehe README, Aufgabe 1.
static AlInput alInputFromSensors(SensorData s)
{
    AlInput in;

    in.front = s.tofMid;                    // nach vorn
    in.left  = s.tofLeft;                   // schraeg nach vorn links
    in.right = s.tofRight;                  // schraeg nach vorn rechts
    in.speed = s.speed;                     // mm/s
    return in;
}

void driveControl(SensorData s, signed char speed)
{
    AlInput  in  = alInputFromSensors(s);
    DriveCmd cmd = alAlgorithmStep(in, speed);

    driverSetSteering(cmd.steer);
    driverSetThrottle(cmd.throttle);

    alTelemetry.state    = alAlgorithmGetState();
    alTelemetry.steer    = cmd.steer;
    alTelemetry.throttle = cmd.throttle;
}

void driveReset(void)
{
    alAlgorithmReset();
}
