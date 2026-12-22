/*
 * alParams.h
 *
 *  Einheit 9 - alle Stellschrauben des Fahralgorithmus an einer Stelle.
 *  Abstaende in mm, Zeiten in ms, Lenkung und Gas in Prozent (-100 .. 100).
 *  Faktoren mit _X100 sind Hundertstel: KP_X100 = 25 heisst 0,25,
 *  _X10 sind Zehntel. Alles bleibt int: kein float, kein long.
 *
 *  Die Werte fuer das Fahrzeug sind Startwerte - abstimmen auf der Strecke.
 *  Mit SIMULATOR uebersetzt (CrazyCarSim) gelten die Werte im #ifdef-Zweig.
 */

#ifndef AL_ALPARAMS_H_
#define AL_ALPARAMS_H_

// Nur fuer CrazyCarSim einkommentieren - am Fahrzeug bleibt die Zeile Kommentar:
// #define SIMULATOR

// ##### Takt und Sensorbereich #####
#ifdef SIMULATOR
#define ALGO_PERIOD_MS      40      // CrazyCarSim rechnet mit 25 Hz
#define KD_X10               2      // D-Anteil: Prozent Lenkung je mm Aenderung pro Takt
#else
#define ALGO_PERIOD_MS      17      // FETCH_PERIOD_MS aus Einheit 7
#define KD_X10               5      // gleich stark wie im Simulator: 2 * 40 / 17
#endif
#define FRONT_MAX         1500      // weiter sieht der Frontsensor nicht (wird begrenzt)
#define SIDE_MAX           800      // weiter sehen die Seitensensoren nicht

// ##### Filter #####
#define FILT_X10             8      // Tiefpass: 10 = ungefiltert, kleiner = glatter, aber traeger

// ##### Start: welcher Wand folgen? #####
#define FOLLOW_SIDE          0      // 0 = am Start erkennen, +1 = rechte Wand, -1 = linke Wand
#define DETECT_MS          400      // so lange am Start geradeaus messen

// ##### Zustandsautomat #####
#define SIDE_LOST          760      // gefolgte Wand gilt als weg ab ...
#define SIDE_FOUND         650      // ... und als wieder da erst unter (Hysterese)
#define FRONT_TURN        1100      // Wand voraus naeher als das: Innenkurve
#define FRONT_CLEAR       1250      // Innenkurve vorbei erst ueber (Hysterese)
#define FRONT_EMERG        325      // so nah vorne: in der Aussenkurve trotzdem ausweichen

// ##### Lenkung #####
#define WALL_TARGET        430      // Sollwert des Sensors zur gefolgten Wand
#define KP_X100             25      // P-Anteil: Prozent Lenkung je mm Abweichung
                                    // KD_X10 haengt vom Takt ab, steht deshalb oben
#define ERR_MAX            300      // Regelfehler begrenzen (mm)
#define KF_X100             28      // Innenkurve: Prozent Lenkung je mm, die die Wand voraus zu nah ist
#define OPP_MIN            320      // Gegenwand naeher als das: wegdruecken
#define KO_X100             35      // so stark

// ##### Gas #####
#ifdef SIMULATOR
#define THR_MIN             35      // langsamste Fahrt (darunter steht der Motor)
#define THR_MAX             85      // schnellste Fahrt auf der Geraden
#define THR_OUT             38      // Aussenkurve hoechstens
#define THR_REVERSE        -45      // rueckwaerts befreien
#else
#define THR_MIN             15      // Startwerte fuer das Fahrzeug - abstimmen!
#define THR_MAX             35
#define THR_OUT             18
#define THR_REVERSE        -20
#endif
#define FRONT_SLOW         400      // Platz vorne fuer THR_MIN ...
#define FRONT_FAST        1200      // ... und fuer THR_MAX
#define STEER_SLOW_X100     10      // Gasabzug je Prozent Lenkung

// ##### Festfahren und Befreien #####
#define STUCK_SPEED         50      // mm/s - langsamer gilt als stehend
#define STUCK_MS           800      // so lange stehen trotz Gas -> rueckwaerts
#define REVERSE_MS         700      // so lange rueckwaerts

#endif /* AL_ALPARAMS_H_ */
