/*
 * algo.c - Adapter fuer CrazyCarSim, ersetzt +algorithm/c_files/algo.c
 *
 * Einheit 9 (optional): denselben Fahralgorithmus im Simulator ausprobieren.
 * Dazu nach +algorithm/c_files/ kopieren: diese Datei sowie alAlgorithm.c/.h,
 * alFilter.c/.h und alParams.h - in alParams.h "#define SIMULATOR" einkommentieren.
 * alDrive.c NICHT kopieren: sie braucht die Treiber des Fahrzeugs.
 */
#include "algo.h"
#include "alAlgorithm.h"

#ifndef SIMULATOR
#error "In alParams.h die Zeile #define SIMULATOR einkommentieren"
#endif

static unsigned char started = 0;

void cc_algorithm(int *perc_steer, int *perc_throttle, unsigned int front_sensor,
                  unsigned int left_sensor, unsigned int right_sensor, int ticks,
                  unsigned int simFrequ)
{
    AlInput  in;
    DriveCmd cmd;

    if (!started)                           // nach RESET im Simulator: von vorn
    {
        alAlgorithmReset();
        started = 1;
    }

    in.front = front_sensor;
    in.left  = left_sensor;                 // Simulator: 45 Grad schraeg, wie am Fahrzeug
    in.right = right_sensor;
    in.speed = (ticks > 0) ? (unsigned int)(ticks * 5 * (int)simFrequ) : 0u;   // 1 Tick = 5 mm je Zyklus

    cmd = alAlgorithmStep(in, 100);

    *perc_steer    = -cmd.steer;            // Simulator: + = links, Fahrzeug (Einheit 4): + = rechts
    *perc_throttle =  cmd.throttle;
}
