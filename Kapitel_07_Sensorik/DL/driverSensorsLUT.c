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
 * Die Werte am Rand der Tabellen liegen ausserhalb des Messbereichs laut
 * Datenblatt (GP2Y0A02: 20..150 cm, GP2Y0A21: 10..80 cm). Sie stammen aus
 * der Extrapolation des Polynoms und sind keine Messwerte.
 */

#include "driverSensorsLUT.h"

/* Langstrecke, GP2Y0A02 (20..150 cm) */
const unsigned short lutGP2Y0A02[LUT_SIZE] = {
    3500, 3500, 3500, 3500, 3500, 3500, 3500, 3500, 3500, 3500, 3500, 3500,
    3500, 3500, 3500, 3500, 3500, 3500, 3314, 3104, 2911, 2735, 2574, 2426,
    2291, 2168, 2055, 1952, 1858, 1772, 1693, 1620, 1554, 1493, 1437, 1385,
    1337, 1293, 1253, 1215, 1180, 1147, 1116, 1087, 1060, 1035, 1010, 987,
    966, 945, 925, 905, 887, 869, 852, 835, 819, 803, 788, 773,
    759, 745, 731, 717, 704, 691, 679, 666, 654, 643, 631, 620,
    609, 598, 588, 578, 568, 558, 549, 540, 531, 522, 514, 506,
    498, 490, 482, 475, 468, 461, 454, 447, 441, 435, 429, 423,
    417, 411, 406, 401, 395, 390, 385, 380, 375, 371, 366, 362,
    357, 353, 348, 344, 340, 336, 332, 328, 324, 320, 316, 312,
    309, 305, 301, 298, 294, 291, 287, 284, 280, 277, 274, 271,
    267, 264, 261, 258, 255, 252, 249, 246, 244, 241, 238, 236,
    233, 230, 228, 226, 223, 221, 218, 216, 214, 212, 209, 207,
    205, 203, 201, 199, 197, 195, 193, 191, 189, 187, 185, 183,
    181, 179, 178, 176, 174, 172, 170, 168, 166, 164, 162, 160,
    158, 156, 154, 152, 150, 148, 146, 144, 142, 140, 138, 136,
    134, 132, 130, 128, 126, 125, 123, 121, 119, 117, 116, 114,
    113, 111, 110, 108, 107, 105, 104, 103, 101, 100, 99, 98,
    96, 95, 94, 93, 92, 90, 89, 88, 86, 85, 83, 81,
    79, 77, 75, 73, 70, 67, 64, 61, 58, 54, 51, 47,
    43, 39, 34, 30, 26, 21, 17, 13, 9, 5, 2, 0,
    0, 0, 0, 0
};

/* Kurzstrecke, GP2Y0A21 (10..80 cm) */
const unsigned short lutGP2Y0A21[LUT_SIZE] = {
    1654, 1613, 1572, 1533, 1494, 1456, 1419, 1383, 1348, 1313, 1279, 1246,
    1214, 1183, 1152, 1122, 1093, 1064, 1037, 1009, 983, 957, 932, 907,
    883, 860, 837, 815, 793, 772, 752, 732, 712, 693, 675, 657,
    639, 622, 606, 590, 574, 559, 544, 530, 516, 502, 489, 476,
    464, 452, 440, 429, 418, 407, 397, 387, 377, 367, 358, 349,
    341, 332, 324, 316, 309, 301, 294, 287, 281, 274, 268, 262,
    256, 251, 245, 240, 235, 230, 225, 221, 216, 212, 208, 204,
    200, 196, 192, 189, 185, 182, 179, 176, 173, 170, 167, 165,
    162, 160, 157, 155, 153, 150, 148, 146, 144, 142, 140, 138,
    136, 135, 133, 131, 130, 128, 126, 125, 123, 122, 120, 119,
    118, 116, 115, 113, 112, 111, 109, 108, 107, 106, 104, 103,
    102, 100, 99, 98, 97, 95, 94, 93, 92, 90, 89, 88,
    87, 85, 84, 83, 82, 80, 79, 78, 76, 75, 74, 72,
    71, 70, 68, 67, 66, 64, 63, 62, 60, 59, 58, 56,
    55, 53, 52, 51, 49, 48, 47, 45, 44, 42, 41, 40,
    38, 37, 36, 34, 33, 32, 30, 29, 28, 26, 25, 24,
    22, 21, 20, 19, 18, 16, 15, 14, 13, 12, 11, 10,
    9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0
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
