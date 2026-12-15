% crazyCarSensoren.m  -  Gegenstelle zu Einheit 7
%
% Liest die Telemetrieframes aus Einheit 6 und
%   MODUS = "anzeigen":    schreibt die Sensorwerte mit und zeichnet sie
%   MODUS = "kalibrieren": nimmt fuer EINEN IR-Sensor die Rohwerte bei
%                          festen Abstaenden auf und schreibt daraus eine
%                          Messdatei fuer polynomial_ES.m
%
% Frame vom Auto:   'C' 'S'  v0_hi v0_lo  v1_hi v1_lo ...  'E' 'C'
%
% Was in den Werten steht, legt tele[] im Auto fest:
%   anzeigen:     tele[] = sens.ir1, sens.ir2, sens.ir3, sens.uBatMv
%   kalibrieren:  tele[] = driverSensorsGetRaw(ADC_CH_IR1 .. IR3), ...
%                 (Rohwerte, nicht Millimeter!)

PORT      = "COM7";        % <- anpassen. Geraetemanager -> MSP Application UART
BAUD      = 57600;         % 57600 ueber USB, 9600 ueber Bluetooth
NUM_VALS  = 4;             % muss zu COM_TX_VAL_COUNT passen
NAMEN     = ["IR1" "IR2" "IR3" "VBAT"];   % Bedeutung der Werte im Frame

MODUS     = "anzeigen";    % "anzeigen" oder "kalibrieren"

% --- nur fuer MODUS = "anzeigen" ----------------------------------------
DURATION  = 30;            % Sekunden mitschreiben

% --- nur fuer MODUS = "kalibrieren" -------------------------------------
KANAL      = 1;                            % welcher Wert im Frame (1 .. NUM_VALS)
SENSOR     = "IR1, hinten, GP2Y0A21";      % erscheint im Plot und in der LUT
DATEI      = "IR1_hinten";                 % -> messungen/IR1_hinten.m
LUT_NAME   = "lutIR1Hinten";               % Name des C-Arrays
DISTANZ_MM = [100 150 200 250 300 400 500 600 700 800];   % im Messbereich!
MITTELN    = 20;                           % Frames je Abstand

if numel(NAMEN) ~= NUM_VALS
    error("NAMEN muss genau NUM_VALS Eintraege haben.");
end

s = serialport(PORT, BAUD);
s.Timeout = 2;             % nicht ewig auf Bytes warten
flush(s);

switch MODUS

    % =====================================================================
    case "anzeigen"
        t0   = tic;
        data = [];
        fprintf("Lese %d s von %s ...\n", DURATION, PORT);

        while toc(t0) < DURATION
            vals = leseFrame(s, NUM_VALS);
            if isempty(vals), continue; end
            data(end+1, :) = [toc(t0), vals];          %#ok<SAGROW>
            fprintf("%6.2f s   %s\n", data(end,1), mat2str(vals));
        end
        clear s;

        if isempty(data)
            warning("Kein gueltiger Frame empfangen. Port, Baudrate und NUM_VALS pruefen.");
            return;
        end

        figure;
        plot(data(:,1), data(:,2:end), '.-');
        xlabel('Zeit (s)'); ylabel('Wert');
        legend(NAMEN);
        grid on; grid minor;
        title('Sensoren Crazy Car');

    % =====================================================================
    case "kalibrieren"
        rohwert  = zeros(size(DISTANZ_MM));
        fprintf("Kalibrierung %s, Wert %d (%s) im Frame\n\n", SENSOR, KANAL, NAMEN(KANAL));

        for k = 1:numel(DISTANZ_MM)
            input(sprintf("Hindernis auf %d mm stellen, dann Enter ... ", DISTANZ_MM(k)), "s");
            flush(s);                                  % alte Frames verwerfen

            werte = zeros(1, MITTELN);
            n  = 0;
            t0 = tic;
            while n < MITTELN
                vals = leseFrame(s, NUM_VALS);
                if isempty(vals)
                    if toc(t0) > 5
                        clear s;
                        error("5 s lang kein Frame. Laeuft driverComSend() im Auto?");
                    end
                    continue;
                end
                n = n + 1;
                werte(n) = vals(KANAL);
                t0 = tic;
            end

            rohwert(k) = round(mean(werte));
            fprintf("   %4d mm: Rohwert %4d  (Streuung %d)\n", ...
                    DISTANZ_MM(k), rohwert(k), max(werte) - min(werte));
        end
        clear s;

        % --- Messdatei fuer polynomial_ES.m schreiben ----------------------
        ziel = fullfile(fileparts(mfilename('fullpath')), "messungen", DATEI + ".m");
        fid  = fopen(ziel, 'w');
        fprintf(fid, "%% messungen/%s.m\r\n%%\r\n", DATEI);
        fprintf(fid, "%% Aufgenommen mit crazyCarSensoren.m am %s,\r\n", ...
                char(datetime("now", "Format", "dd.MM.yyyy HH:mm")));
        fprintf(fid, "%% je Abstand Mittelwert aus %d Frames.\r\n\r\n", MITTELN);
        fprintf(fid, "sensorName = '%s';\r\n", SENSOR);
        fprintf(fid, "lutName    = '%s';\r\n\r\n", LUT_NAME);
        fprintf(fid, "distanz_mm = %s;\r\n", mat2str(DISTANZ_MM));
        fprintf(fid, "rohwert    = %s;\r\n", mat2str(rohwert));
        fclose(fid);

        figure;
        plot(rohwert, DISTANZ_MM, 'o-', 'LineWidth', 1.5);
        xlim([0 4095]);
        xlabel('ADC-Rohwert'); ylabel('Abstand (mm)');
        grid on; grid minor;
        title(SENSOR);

        fprintf("\nGespeichert: %s\n", ziel);
        fprintf("Weiter mit polynomial_ES.m, MESSUNG = '%s'\n", DATEI);

    otherwise
        clear s;
        error("MODUS muss ""anzeigen"" oder ""kalibrieren"" sein.");
end


% =========================================================================
% Einen Frame lesen. Liefert die Werte als Zeile oder [], wenn der Frame
% unvollstaendig ist oder nicht mit 'E' 'C' endet.
% =========================================================================
function vals = leseFrame(s, NUM_VALS)
    vals = [];

    % --- auf 'C','S' synchronisieren -------------------------------------
    b = uint8(read(s, 1, "uint8"));
    if isempty(b) || b ~= uint8('C'), return; end
    b = uint8(read(s, 1, "uint8"));
    if isempty(b) || b ~= uint8('S'), return; end

    % --- Nutzdaten und Frameende ----------------------------------------
    payload = uint8(read(s, 2*NUM_VALS, "uint8"));
    tail    = uint8(read(s, 2, "uint8"));
    if numel(payload) ~= 2*NUM_VALS || ~isequal(tail, uint8(['E' 'C']))
        return;
    end

    % --- zwei Bytes je Wert, hoeherwertiges zuerst -----------------------
    vals = double(payload(1:2:end)) * 256 + double(payload(2:2:end));
end
