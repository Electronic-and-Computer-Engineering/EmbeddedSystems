% polynomial_ES.m
%
% Erzeugt die Lookup-Table fuer EINEN Sharp-IR-Sensor.
%
%   1. Messdatei fuer den Sensor in messungen/ anlegen: mit
%      crazyCarSensoren.m (MODUS = "kalibrieren") oder von Hand
%      nach messungen/vorlage.m
%   2. Unten bei MESSUNG den Dateinamen eintragen (ohne .m)
%   3. Skript ausfuehren, Plot pruefen
%   4. Das ausgegebene Array (Command Window oder <lutName>.txt)
%      in driverSensorsLUT.c einfuegen und in irLut[] dem Kanal zuweisen
%
% Mehrere Sensoren: je Sensor eine eigene Messdatei anlegen und das
% Skript fuer jede Datei einmal ausfuehren.

clc; clear; close all;

% ------------------------------------------------------------------
% Welcher Sensor?
% ------------------------------------------------------------------
MESSUNG = 'GP2Y0A02_referenz';          % Datei messungen/<MESSUNG>.m

% ------------------------------------------------------------------
% Passend zu driverSensorsLUT.h - nicht aendern
% ------------------------------------------------------------------
LUT_SIZE   = 256;                        % Eintraege je Tabelle
LUT_SHIFT  = 4;                          % Index = Rohwert >> 4
ADC_MAX    = 4095;                       % 12 Bit
POLY_ORDER = 3;                          % 3 oder 4 - siehe Abweichung in der Ausgabe

% ------------------------------------------------------------------
% Messdaten laden: sensorName, lutName, distanz_mm, rohwert
% ------------------------------------------------------------------
skriptOrdner = fileparts(mfilename('fullpath'));
run(fullfile(skriptOrdner, 'messungen', [MESSUNG '.m']));

if numel(distanz_mm) ~= numel(rohwert)
    error('distanz_mm und rohwert muessen gleich viele Werte haben.');
end
if any(rohwert < 0 | rohwert > ADC_MAX)
    error('Rohwerte muessen zwischen 0 und %d liegen.', ADC_MAX);
end

% ------------------------------------------------------------------
% Polynom an die Messpunkte anpassen: Abstand ueber Tabellenindex
% ------------------------------------------------------------------
index = floor(rohwert / 2^LUT_SHIFT);    % so rechnet driverSensorsIrToMm()
[p, ~, mu] = polyfit(index, distanz_mm, POLY_ORDER);

x   = 0:LUT_SIZE-1;                      % jeder moegliche Tabellenindex
lut = round(polyval(p, x, [], mu));

% Ausserhalb der Messpunkte nicht extrapolieren
lut(x < min(index)) = max(distanz_mm);   % kleiner Rohwert = weiter weg
lut(x > max(index)) = min(distanz_mm);   % grosser Rohwert = naeher dran
lut = min(max(lut, min(distanz_mm)), max(distanz_mm));

if any(diff(lut) > 0)
    warning('Tabelle faellt nicht durchgehend - Ordnung senken oder Messpunkte pruefen.');
end

abweichung = round(polyval(p, index, [], mu)) - distanz_mm;
fprintf('%s: Polynom %d. Ordnung, groesste Abweichung an den Messpunkten %d mm\n', ...
        sensorName, POLY_ORDER, max(abs(abweichung)));
fprintf('Mehr als einige Zentimeter? Ordnung erhoehen oder Messpunkte pruefen.\n\n');

% ------------------------------------------------------------------
% Plot: Messpunkte und Tabelle ueber dem Rohwert
% ------------------------------------------------------------------
figure('Name', sensorName);
plot(rohwert, distanz_mm, 'o', 'LineWidth', 1.5); hold on;
stairs(x * 2^LUT_SHIFT, lut, 'LineWidth', 1);
grid on;
xlim([0 ADC_MAX]);
xlabel('ADC-Rohwert');
ylabel('Abstand (mm)');
title(sensorName);
legend('Messpunkte', 'Lookup-Table', 'Location', 'northeast');

% ------------------------------------------------------------------
% Ausgabe als C-Array, 16 Werte je Zeile
% ------------------------------------------------------------------
zeilen = cell(1, LUT_SIZE/16);
for z = 1:LUT_SIZE/16
    teil = lut((z-1)*16 + (1:16));
    zeilen{z} = ['    ' strjoin(arrayfun(@num2str, teil, 'UniformOutput', false), ', ')];
end
code = sprintf('/* %s */\nconst unsigned short %s[LUT_SIZE] = {\n%s\n};\n', ...
               sensorName, lutName, strjoin(zeilen, sprintf(',\n')));

fprintf('%s', code);

fid = fopen(fullfile(skriptOrdner, [lutName '.txt']), 'w');
fprintf(fid, '%s', code);
fclose(fid);
fprintf('\nGespeichert in %s.txt\n', lutName);
