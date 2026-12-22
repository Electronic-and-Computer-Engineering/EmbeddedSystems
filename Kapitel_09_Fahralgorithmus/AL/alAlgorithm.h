/*
 * alAlgorithm.h
 *
 *  Einheit 9 - Fahralgorithmus.
 *  alAlgorithmStep() laeuft am Fahrzeug im driveTask (Einheit 8, ueber
 *  driveControl() in alDrive.c). Es ruft selbst keine Treiber- oder
 *  FreeRTOS-Funktionen auf - deshalb laeuft dieselbe Datei auch in CrazyCarSim.
 */

#ifndef AL_ALALGORITHM_H_
#define AL_ALALGORITHM_H_

#include "alParams.h"

// ##### Eingang: Abstaende in mm, Geschwindigkeit in mm/s #####
typedef struct
{
    unsigned int front;
    unsigned int left;              // Sensor schraeg links
    unsigned int right;             // Sensor schraeg rechts
    unsigned int speed;
} AlInput;

// ##### Ausgang: -100 .. 100, Lenkung + = rechts (wie Einheit 4) #####
typedef struct
{
    signed char steer;
    signed char throttle;
} DriveCmd;

// ##### Zustaende #####
#define ST_START        0           // Start: langsam geradeaus, Seite erkennen
#define ST_STRAIGHT     1           // Wand folgen
#define ST_CURVE_IN     2           // Innenkurve: Wand voraus, von der Wand weg lenken
#define ST_CURVE_OUT    3           // Aussenkurve: Wand weg, zur Wand lenken
#define ST_REVERSE      4           // festgefahren: rueckwaerts

DriveCmd      alAlgorithmStep(AlInput in, signed char thrMax);
void          alAlgorithmReset(void);
unsigned char alAlgorithmGetState(void);
signed char   alAlgorithmGetSide(void);       // +1 rechte Wand, -1 linke, 0 noch offen

// ##### nur am Fahrzeug: Aufrufe aus driveTask und alDriveStart/Stop (Einheit 8) #####
#ifndef SIMULATOR
#include "driverSensors.h"

#define DRIVE_SPEED_DEFAULT   30    // Gasgrenze nach dem Start (thrMax)
#define DRIVE_SPEED_MAX       60    // mehr erlaubt CMD_SPEED nicht

// ##### Telemetrie: letzter Schritt, geschrieben von driveControl() #####
typedef struct
{
    unsigned char state;
    signed char   steer;
    signed char   throttle;
} AlTelemetry;

extern volatile AlTelemetry alTelemetry;

void driveControl(SensorData s, signed char speed);
void driveReset(void);
#endif

#endif /* AL_ALALGORITHM_H_ */
