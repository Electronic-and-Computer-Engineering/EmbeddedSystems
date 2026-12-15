% messungen/vorlage.m
%
% Messdaten EINES Sharp-IR-Sensors - von Hand eingetragen.
% Schneller: crazyCarSensoren.m mit MODUS = "kalibrieren" schreibt
% diese Datei selbst.
%
% Von Hand: Datei kopieren, umbenennen
% (z. B. IR1_hinten.m) und den Namen in polynomial_ES.m bei MESSUNG
% eintragen.
%
% Messen:
%   - Sensor in seiner endgueltigen Einbaulage am Fahrzeug
%   - Hindernis (helle, matte Flaeche) in festen Abstaenden davor
%   - je Abstand den Wert sensor_Data.ADCFiltered[kanal] im Debugger
%     ablesen, Continuous Refresh, einige Sekunden mitteln
%   - nur Abstaende im Messbereich laut Datenblatt:
%       GP2Y0A02: 200 ... 1500 mm,  GP2Y0A21: 100 ... 800 mm

sensorName = 'IR1, hinten, GP2Y0A21';    % frei, erscheint im Plot und im Kommentar
lutName    = 'lutIR1Hinten';             % Name des C-Arrays

distanz_mm = [100 150 200 250 300 400 500 600 700 800];  % Abstand in mm
rohwert    = [  0   0   0   0   0   0   0   0   0   0];  % TODO: gemessene Rohwerte
