% messungen/GP2Y0A02_referenz.m
%
% Referenzmessung eines GP2Y0A02 (Langstrecke) am Crazy Car,
% nur Punkte im Messbereich 200 ... 1500 mm.

sensorName = 'GP2Y0A02, Referenzmessung';
lutName    = 'lutGP2Y0A02';

distanz_mm = [20 25 30 35 40 45 50 55 60 65 70 75 80 85 90 95 100 110 120 130 140 150] * 10;
rohwert    = [2521 2197 1918 1735 1562 1402 1315 1207 1117 1062 979 922 867, ...
              812 786 720 693 635 579 541 495 463];
