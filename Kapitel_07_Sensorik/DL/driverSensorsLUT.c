/*
 * driverSensorsLUT.c
 *
 * Vorgegeben. Kennlinien der Sharp-IR-Sensoren als Lookup-Table:
 * Index = ADC-Rohwert >> LUT_SHIFT, Inhalt = Abstand in mm.
 *
 * Herkunft: Referenzmessung am Crazy Car, Polynom-Fit mit
 * tools/polynomial_ES.m. Die Tabellen gelten nur fuer den jeweiligen
 * Sensortyp UND fuer die Einbaulage, in der gemessen wurde.
 *
 * Wenn Sie einen Sensor umbauen (seitlich, nach hinten, neue Halterung,
 * anderer Ausschnitt in der Karosserie), messen Sie die Kennlinie neu,
 * erzeugen Sie mit dem Skript eine eigene Tabelle und tragen Sie sie
 * unten in irLut[] ein.
 *
 * lutGP2Y0A02 ist mit tools/polynomial_ES.m aus der Referenzmessung
 * erzeugt und auf den Messbereich 200 .. 1500 mm begrenzt: 1500 heisst
 * "1,5 m oder weiter", 200 heisst "20 cm oder naeher".
 *
 * lutGP2Y0A21 stammt aus einer aelteren Messung und ist auf den
 * Messbereich laut Datenblatt 100 .. 800 mm begrenzt: 800 heisst
 * "80 cm oder weiter", 100 heisst "10 cm oder naeher".
 */

#include "driverSensorsLUT.h"

/* Langstrecke, GP2Y0A02 (20..150 cm) - aus messungen/GP2Y0A02_referenz.m */
const unsigned short lutGP2Y0A02[LUT_SIZE] = {
    1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500,
    1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500,
    1500, 1500, 1500, 1500, 1449, 1417, 1385, 1354, 1324, 1294, 1265, 1237,
    1209, 1182, 1155, 1129, 1104, 1079, 1055, 1031, 1008, 986, 964, 942,
    921, 901, 881, 861, 842, 824, 806, 789, 772, 755, 739, 723,
    708, 693, 679, 665, 652, 639, 626, 614, 602, 590, 579, 568,
    558, 547, 538, 528, 519, 510, 502, 493, 486, 478, 471, 463,
    457, 450, 444, 438, 432, 426, 421, 416, 411, 406, 401, 397,
    393, 389, 385, 381, 378, 374, 371, 368, 364, 362, 359, 356,
    353, 351, 348, 346, 343, 341, 339, 336, 334, 332, 330, 328,
    325, 323, 321, 319, 316, 314, 312, 309, 307, 304, 302, 299,
    296, 294, 291, 288, 284, 281, 278, 274, 270, 266, 262, 258,
    254, 249, 245, 240, 234, 229, 223, 218, 212, 205, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200,
    200, 200, 200, 200
};

/* Kurzstrecke, GP2Y0A21 (10..80 cm) */
const unsigned short lutGP2Y0A21[LUT_SIZE] = {
    800, 800, 800, 800, 800, 800, 800, 800, 800, 800, 800, 800,
    800, 800, 800, 800, 800, 800, 800, 800, 800, 800, 800, 800,
    800, 800, 800, 800, 793, 772, 752, 732, 712, 693, 675, 657,
    639, 622, 606, 590, 574, 559, 544, 530, 516, 502, 489, 476,
    464, 452, 440, 429, 418, 407, 397, 387, 377, 367, 358, 349,
    341, 332, 324, 316, 309, 301, 294, 287, 281, 274, 268, 262,
    256, 251, 245, 240, 235, 230, 225, 221, 216, 212, 208, 204,
    200, 196, 192, 189, 185, 182, 179, 176, 173, 170, 167, 165,
    162, 160, 157, 155, 153, 150, 148, 146, 144, 142, 140, 138,
    136, 135, 133, 131, 130, 128, 126, 125, 123, 122, 120, 119,
    118, 116, 115, 113, 112, 111, 109, 108, 107, 106, 104, 103,
    102, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100
};

/*
 * Zuordnung Kanal -> Kennlinie.
 * Passen Sie diese drei Zeilen an, wenn Sie einen Sensor umbauen,
 * und notieren Sie, wo er am Fahrzeug sitzt.
 */
const unsigned short *const irLut[IR_CHANNELS] = {
    lutGP2Y0A21,    // IR1 (A0) - Position: ...
    lutGP2Y0A21,    // IR2 (A1) - Position: ...
    lutGP2Y0A02     // IR3 (A2) - Position: ...
};